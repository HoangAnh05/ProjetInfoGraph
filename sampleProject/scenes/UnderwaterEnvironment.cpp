#include "UnderwaterEnvironment.hpp"

#include <MeshRenderable.hpp>
#include <Viewer.hpp>
#include <gl_helper.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>

namespace {
constexpr float tau = 6.28318530718f;
constexpr float bridgeDeckY = -1.65f;
constexpr float entryZ = -3.58f;
constexpr float intakeZ = 14.58f;
constexpr float landingLampY = 3.07f;
constexpr float landingLampOffset = 2.67f;
const glm::vec3 silt(0.28f, 0.27f, 0.25f);
const glm::vec3 sediment(0.22f, 0.25f, 0.24f);
const glm::vec3 shale(0.255f, 0.27f, 0.275f);
const glm::vec3 concrete(0.31f, 0.32f, 0.31f);
const glm::vec3 iron(0.172f, 0.185f, 0.193f);
const glm::vec3 rust(0.252f, 0.197f, 0.163f);
const glm::vec3 panel(0.205f, 0.218f, 0.221f);
const glm::vec3 lamp(0.91f, 0.81f, 0.66f);

float lattice(int x, int z)
{
    std::uint32_t h = std::uint32_t(x) * 0x8da6b343u ^ std::uint32_t(z) * 0xd8163841u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    return float(h & 0x00ffffffu) * (2.0f / float(0x00ffffffu)) - 1.0f;
}

float noise(const glm::vec2& p)
{
    const glm::ivec2 cell(glm::floor(p));
    const glm::vec2 t = glm::smoothstep(glm::vec2(0), glm::vec2(1), glm::fract(p));
    return glm::mix(glm::mix(lattice(cell.x, cell.y), lattice(cell.x + 1, cell.y), t.x),
                    glm::mix(lattice(cell.x, cell.y + 1), lattice(cell.x + 1, cell.y + 1), t.x), t.y);
}

float seabedHeight(float x, float z)
{
    const glm::vec2 p(x, z);
    const float folds = 1.0f - std::abs(noise(p * 0.092f + glm::vec2(5, 11)));
    const float bank = glm::smoothstep(4.0f, 11.0f, std::abs(x))
        * (1.0f - glm::smoothstep(11.0f, 22.0f, std::abs(x)));
    const float basin = -9.0f + 2.9f * noise(p * 0.046f) + 1.6f * folds * folds
        + 0.95f * noise(p * 0.29f) + 0.38f * noise(p * 0.68f) + 1.8f * bank;
    const float foundation = -6.83f + 0.15f * noise(p * 0.52f);
    const float outsideFootprint = glm::max(glm::smoothstep(2.4f, 8.0f, std::abs(x)),
        glm::smoothstep(9.8f, 17.0f, std::abs(z - 5.5f)));
    return glm::mix(foundation, basin, outsideFootprint);
}

class Seabed : public MeshRenderable
{
public:
    explicit Seabed(const ShaderProgramPtr& shader) : MeshRenderable(shader, true), m_random(71)
    {
        buildTerrain();
        scatterRocks();
        buildIntakeDistrict();
        buildRuins();
        update_all_buffers();
    }

private:
    struct Site
    {
        glm::vec3 origin;
        float angle;

        glm::vec3 world(const glm::vec3& p) const
        {
            const float c = std::cos(angle), s = std::sin(angle);
            return origin + glm::vec3(c * p.x + s * p.z, p.y, c * p.z - s * p.x);
        }
    };

    float random(float lower, float upper)
    {
        return glm::mix(lower, upper, std::generate_canonical<float, 24>(m_random));
    }

    unsigned int vertex(const glm::vec3& position, const glm::vec3& normal,
                        const glm::vec3& color, float roughness)
    {
        const auto index = static_cast<unsigned int>(m_positions.size());
        m_positions.push_back(position);
        m_normals.push_back(normal);
        m_colors.emplace_back(color, roughness);
        return index;
    }

    void triangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                  const glm::vec3& color, float roughness)
    {
        const glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
        m_indices.push_back(vertex(a, normal, color, roughness));
        m_indices.push_back(vertex(b, normal, color, roughness));
        m_indices.push_back(vertex(c, normal, color, roughness));
    }

    void quad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
              const glm::vec3& color, float roughness)
    {
        const glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
        const auto i = vertex(a, normal, color, roughness);
        vertex(b, normal, color, roughness);
        vertex(c, normal, color, roughness);
        vertex(d, normal, color, roughness);
        m_indices.insert(m_indices.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
    }

    void rockFace(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c,
                  const glm::vec3& center, const glm::vec3& scale, const glm::vec3& color)
    {
        const glm::vec3 faceNormal = glm::normalize(glm::cross(b - a, c - a));
        for (const glm::vec3& point : {a, b, c}) {
            const glm::vec3 rounded = glm::normalize((point - center) / scale + glm::vec3(0, 0.18f, 0));
            const glm::vec3 normal = glm::normalize(glm::mix(faceNormal, rounded, 0.37f));
            m_indices.push_back(vertex(point, normal, color, 0.79f));
        }
    }

    void buildTerrain()
    {
        std::vector<float> grid;
        // Denser samples around the catwalk, with a larger spacing beyond the near basin.
        for (int i = -29; i <= 29; ++i)
            grid.push_back(0.82f * i);
        for (float distance = 25.0f; distance <= 150.0f; distance += glm::max(1.4f, distance * 0.071f)) {
            grid.push_back(distance);
            grid.push_back(-distance);
        }
        grid.push_back(-158.0f);
        grid.push_back(158.0f);
        std::sort(grid.begin(), grid.end());
        for (float z : grid) {
            for (float x : grid) {
                const glm::vec2 p(x, z);
                const glm::vec3 normal = glm::normalize(glm::vec3(
                    seabedHeight(x - 0.23f, z) - seabedHeight(x + 0.23f, z), 0.46f,
                    seabedHeight(x, z - 0.23f) - seabedHeight(x, z + 0.23f)));
                const float patch = 0.5f + 0.5f * noise(p * 0.15f + glm::vec2(9, 3));
                const glm::vec3 color = glm::mix(silt, sediment, patch)
                    * (0.91f + 0.16f * noise(p * 0.63f));
                vertex(glm::vec3(x, seabedHeight(x, z), z), normal, color, 1.0f);
            }
        }
        const unsigned int row = static_cast<unsigned int>(grid.size());
        for (unsigned int z = 0; z + 1 < row; ++z) {
            for (unsigned int x = 0; x + 1 < row; ++x) {
                const unsigned int i = z * row + x;
                if ((x + z) % 2 == 0)
                    m_indices.insert(m_indices.end(), {i, i + row, i + 1, i + 1, i + row, i + row + 1});
                else
                    m_indices.insert(m_indices.end(), {i, i + row, i + row + 1, i, i + row + 1, i + 1});
            }
        }
    }

    void boulder(float x, float z, const glm::vec3& scale)
    {
        constexpr unsigned int sides = 7;
        std::array<glm::vec3, sides> lower, shoulder, crest;
        const glm::vec3 center(x, seabedHeight(x, z) - 0.09f * scale.y, z);
        const float turn = random(0, tau);
        const glm::vec2 lean(random(-0.25f, 0.23f), random(-0.20f, 0.22f));
        for (unsigned int i = 0; i < sides; ++i) {
            const float a = turn + tau * (float(i) + random(-0.17f, 0.17f)) / sides;
            const glm::vec2 r(std::cos(a), std::sin(a));
            const glm::vec2 foot = r * random(0.68f, 1.13f);
            const glm::vec2 edge = r * random(0.77f, 1.12f) + 0.38f * lean;
            const glm::vec2 plateau = r * random(0.30f, 0.67f) + lean;
            lower[i] = center + scale * glm::vec3(foot.x, -0.25f, foot.y);
            shoulder[i] = center + scale * glm::vec3(edge.x, random(0.28f, 0.57f), edge.y);
            crest[i] = center + scale * glm::vec3(plateau.x, random(0.65f, 1.03f), plateau.y);
        }
        const glm::vec3 peak = center + scale * glm::vec3(lean.x, random(0.82f, 1.05f), lean.y);
        const glm::vec3 color = glm::mix(shale, glm::vec3(0.38f, 0.31f, 0.23f), random(0, 0.44f));
        for (unsigned int i = 0; i < sides; ++i) {
            const unsigned int next = (i + 1) % sides;
            const glm::vec3 tint = color * random(0.88f, 1.08f);
            rockFace(lower[i], shoulder[i], shoulder[next], center, scale, tint * 0.84f);
            rockFace(lower[i], shoulder[next], lower[next], center, scale, tint * 0.82f);
            rockFace(shoulder[i], crest[i], shoulder[next], center, scale, tint);
            rockFace(shoulder[next], crest[i], crest[next], center, scale, tint * 0.96f);
            rockFace(crest[i], peak, crest[next], center, scale, tint * 1.06f);
        }
    }

    void grass(float x, float z)
    {
        const glm::vec3 base(x, seabedHeight(x, z) - 0.05f, z);
        for (int i = 0; i < 5; ++i) {
            const float height = random(0.47f, 1.46f);
            const glm::vec3 offset(random(-0.23f, 0.24f), 0.0f, random(-0.21f, 0.21f));
            const glm::vec3 root = base + offset;
            const glm::vec3 width(random(-0.11f, 0.11f), 0.008f, random(0.035f, 0.086f));
            const glm::vec3 bend(0.10f + offset.x, height * 0.54f, 0.16f + offset.z);
            const glm::vec3 tip = bend + glm::vec3(0.19f, height * 0.46f, 0.26f);
            const auto color = glm::vec3(0.22f, 0.25f, 0.20f) * random(0.66f, 1.16f);
            quad(root - width, root + width, root + bend + width * 0.62f,
                 root + bend - width * 0.62f, color * 0.87f, 0.91f);
            triangle(root + bend - width * 0.62f, root + bend + width * 0.62f,
                     root + tip, color, 0.91f);
        }
    }

    void scatterRocks()
    {
        for (int i = 0; i < 330; ++i) {
            const float x = random(-57.0f, 57.0f), z = random(-52.0f, 66.0f);
            if (std::abs(x) < 3.2f && z > -4.8f && z < 16.0f)
                continue;
            const float radius = random(0.18f, 1.23f) * random(0.73f, 1.90f);
            boulder(x, z, radius * glm::vec3(random(0.92f, 1.57f),
                                             random(0.43f, 1.11f), random(0.71f, 1.36f)));
        }
        for (int side : {-1, 1}) {
            // Talus at the base of two long, broken rock shelves.
            for (int i = 0; i < 24; ++i) {
                const float x = float(side) * random(8.2f, 17.4f);
                const float z = -14.0f + float(i) * 1.81f + random(-1.3f, 1.3f);
                const float scale = random(1.12f, 2.60f);
                boulder(x, z, scale * glm::vec3(1.56f, random(0.53f, 1.10f), 1.07f));
                for (int j = 0; j < 3; ++j) {
                    const float small = random(0.20f, 0.65f);
                    boulder(x + random(-2.6f, 2.6f), z + random(-2.4f, 2.4f),
                            small * glm::vec3(1.3f, 0.62f, 1.0f));
                }
                grass(x - side * random(2.0f, 3.7f), z + random(-1.3f, 1.3f));
            }
        }
        for (int i = 0; i < 26; ++i) {
            const float angle = tau * float(i) / 26.0f + random(-0.086f, 0.086f);
            const float distance = random(29, 49);
            boulder(std::cos(angle) * distance, 5.5f + std::sin(angle) * distance,
                    glm::vec3(random(3.0f, 5.5f), random(1.6f, 4.65f), random(2.8f, 4.9f)));
        }
    }

    void beam(const Site& site, const glm::vec3& from, const glm::vec3& to,
              float width, float depth, const glm::vec3& color, float roughness = 0.67f)
    {
        const glm::vec3 a = site.world(from), b = site.world(to);
        const glm::vec3 axis = glm::normalize(b - a);
        const glm::vec3 reference = std::abs(axis.y) > 0.91f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
        const glm::vec3 u = glm::normalize(glm::cross(reference, axis)) * (0.5f * width);
        const glm::vec3 v = glm::normalize(glm::cross(axis, u)) * (0.5f * depth);
        const std::array<glm::vec3, 4> corners = {-u - v, u - v, u + v, -u + v};
        quad(a + corners[3], a + corners[2], a + corners[1], a + corners[0], color, roughness);
        quad(b + corners[0], b + corners[1], b + corners[2], b + corners[3], color, roughness);
        for (unsigned int i = 0; i < 4; ++i) {
            const unsigned int j = (i + 1) % 4;
            quad(a + corners[i], a + corners[j], b + corners[j], b + corners[i], color, roughness);
        }
    }

    void pipe(const Site& site, const glm::vec3& from, const glm::vec3& to,
              float radius, const glm::vec3& color, bool open = false)
    {
        const glm::vec3 a = site.world(from), b = site.world(to);
        const glm::vec3 axis = glm::normalize(b - a);
        const glm::vec3 reference = std::abs(axis.y) > 0.91f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
        const glm::vec3 u = glm::normalize(glm::cross(reference, axis)) * radius;
        const glm::vec3 v = glm::cross(axis, u);
        constexpr unsigned int sides = 12;
        for (unsigned int i = 0; i < sides; ++i) {
            const float t0 = tau * float(i) / sides, t1 = tau * float(i + 1) / sides;
            const glm::vec3 p = u * std::cos(t0) + v * std::sin(t0);
            const glm::vec3 q = u * std::cos(t1) + v * std::sin(t1);
            quad(a + p, a + q, b + q, b + p, color, 0.63f);
            if (open) {
                quad(b + p, b + q, b + q * 0.76f, b + p * 0.76f, color * 1.14f, 0.71f);
                quad(b + p * 0.76f, b + q * 0.76f, a + q * 0.76f, a + p * 0.76f, color * 0.37f, 0.87f);
            }
        }
    }

    void block(const Site& site, const glm::vec3& center, const glm::vec3& size,
               const glm::vec3& color, float roughness = 0.89f)
    {
        const glm::vec3 halfHeight(0.0f, 0.5f * size.y, 0.0f);
        beam(site, center - halfHeight, center + halfHeight, size.x, size.z, color, roughness);
    }

    void landing(const Site& site)
    {
        const float y = bridgeDeckY;
        // The sills overlap the bridge end caps, and the rails start at the OBJ's rail centers.
        block(site, {0, y - 0.38f, 1.74f}, {5.14f, 0.73f, 3.89f}, panel);
        block(site, {0, y - 0.093f, 0}, {4.73f, 0.21f, 0.36f}, iron, 0.65f);
        block(site, {0, -6.0f, 1.96f}, {5.92f, 4.65f, 3.55f}, concrete * 0.70f);
        block(site, {0, -3.34f, 1.42f}, {5.37f, 1.49f, 2.62f}, concrete);
        for (float x : {-2.24f, 2.24f}) {
            pipe(site, {x, -0.59f, -0.24f}, {x, -0.59f, 3.35f}, 0.096f, iron);
            pipe(site, {x, -1.13f, -0.31f}, {x, -1.13f, 3.35f}, 0.049f, iron);
            for (float z : {0.50f, 1.96f, 3.22f}) {
                block(site, {x, -1.13f, z}, {0.15f, 1.05f, 0.16f}, iron, 0.70f);
                block(site, {x, y + 0.024f, z}, {0.30f, 0.08f, 0.29f}, panel);
                block(site, {x, -0.59f, z}, {0.23f, 0.17f, 0.22f}, iron);
            }
        }
        for (float x : {-2.39f, 2.39f}) {
            pipe(site, {x, -2.53f, -0.15f}, {x, -2.53f, 1.95f}, 0.097f, rust);
            pipe(site, {x, -2.53f, 1.93f}, {x, -3.23f, 2.58f}, 0.134f, iron);
            pipe(site, {x, -3.23f, 2.56f}, {x * 1.54f, -3.23f, 4.2f}, 0.134f, iron);
            pipe(site, {x, -2.53f, 0.30f}, {x, -2.53f, 0.51f}, 0.143f, panel);
        }
    }

    void pressurePortal(const Site& site, bool intake)
    {
        const float roof = intake ? 10.6f : 7.3f;
        block(site, {0, -5.68f, 6.3f}, {9.8f, 7.80f, 6.5f}, concrete * 0.69f);
        block(site, {0, bridgeDeckY - 0.20f, 6.65f}, {5.05f, 0.38f, 6.43f}, panel);
        for (float side : {-1.0f, 1.0f}) {
            const float x = side * 3.59f;
            block(site, {x, -0.05f, 6.74f}, {2.32f, 4.45f, 6.25f}, concrete);
            block(site, {x, (roof + 2.0f) * 0.5f, 6.74f}, {2.12f, roof - 2.0f, 6.12f}, panel);
            block(site, {side * 2.64f, 0.93f, 3.54f}, {0.68f, 5.19f, 0.66f}, iron);
            block(site, {side * 3.82f, -1.37f, 3.47f}, {1.92f, 0.50f, 0.65f}, concrete * 1.13f);
            block(site, {side * 3.72f, 2.15f, 3.50f}, {1.62f, 0.53f, 0.76f}, panel);
            block(site, {side * 2.48f, 1.08f, 3.187f}, {0.07f, 1.84f, 0.035f}, lamp * 0.46f, -1.0f);
            for (float z : {4.23f, 5.68f, 7.13f, 8.58f}) {
                block(site, {side * 4.79f, 2.11f, z}, {0.40f, 7.34f, 0.24f}, concrete * 0.86f);
                block(site, {side * 2.31f, 0.52f, z}, {0.20f, 4.2f, 0.19f}, panel);
            }
        }

        block(site, {0, 3.62f, 3.63f}, {7.05f, 0.69f, 1.70f}, iron);
        block(site, {0, 3.91f, 6.50f}, {8.05f, 0.71f, 6.62f}, concrete);
        block(site, {0, 3.29f, landingLampOffset + 0.10f}, {2.71f, 0.27f, 0.49f}, iron);
        block(site, {0, landingLampY + 0.10f, landingLampOffset}, {2.02f, 0.15f, 0.20f}, lamp, -1.0f);
        for (float x : {-0.77f, 0.0f, 0.77f}) {
            block(site, {x, 3.14f, landingLampOffset - 0.03f}, {0.052f, 0.08f, 0.30f}, iron);
        }

        // The doorway opens onto a recessed maintenance corridor with a ribbed bulkhead.
        block(site, {0, 0.86f, 9.84f}, {4.91f, 5.03f, 0.46f}, iron * 0.60f);
        block(site, {0, 0.71f, 9.48f}, {2.87f, 4.60f, 0.46f}, panel);
        for (int rung = 0; rung < 9; ++rung) {
            block(site, {0, -0.95f + 0.405f * rung, 9.21f}, {2.77f, 0.065f, 0.081f}, iron * 1.41f);
        }
        block(site, {0, 2.99f, 9.14f}, {1.68f, 0.09f, 0.09f}, lamp * 0.52f, -1.0f);

        block(site, {0, (roof + 4.2f) * 0.5f, 6.95f}, {8.43f, roof - 4.2f, 5.68f}, concrete * 0.84f);
        block(site, {0, roof + 0.16f, 7.04f}, {9.44f, 0.41f, 6.61f}, panel);
        block(site, {0, roof - 1.28f, 4.08f}, {6.93f, 0.68f, 0.32f}, iron * 0.67f);
        for (float x : {-2.48f, -1.23f, 0.0f, 1.23f, 2.48f}) {
            block(site, {x, roof - 1.28f, 3.899f}, {0.94f, 0.086f, 0.038f}, lamp * 0.37f, -1.0f);
        }
        for (float z : {4.92f, 6.23f, 7.54f, 8.85f}) {
            block(site, {4.34f, roof - 1.28f, z}, {0.17f, 0.61f, 1.14f}, iron * 0.77f);
            block(site, {4.44f, roof - 1.28f, z}, {0.045f, 0.082f, 0.89f}, lamp * 0.31f, -1.0f);
            block(site, {-4.34f, roof - 1.28f, z}, {0.17f, 0.61f, 1.14f}, iron * 0.77f);
            block(site, {-4.44f, roof - 1.28f, z}, {0.045f, 0.082f, 0.89f}, lamp * 0.31f, -1.0f);
        }

        const float upper = roof + (intake ? 5.3f : 2.9f);
        block(site, {-1.79f, (roof + upper) * 0.5f, 7.46f}, {3.53f, upper - roof, 3.58f}, panel);
        block(site, {-1.79f, upper + 0.13f, 7.46f}, {3.75f, 0.31f, 3.93f}, iron);
        for (float x : {0.12f, 1.24f, 2.39f}) {
            pipe(site, {x, roof + 0.19f, 8.08f}, {x, roof + 1.88f, 8.08f}, 0.34f, iron, true);
        }
    }

    void buildIntakeDistrict()
    {
        const Site entry = {{0, 0, entryZ}, tau * 0.5f};
        const Site intake = {{0, 0, intakeZ}, 0.0f};
        landing(entry);
        landing(intake);
        pressurePortal(entry, false);
        pressurePortal(intake, true);

        // The feed mains follow the crossing and turn into the foundations of both buildings.
        const Site axis = {{0, 0, 0}, 0.0f};
        for (float y : {-4.3f, -5.44f}) {
            pipe(axis, {-4.15f, y, -6.75f}, {-4.15f, y, 17.76f}, 0.43f, iron);
            pipe(axis, {-4.15f, y, -6.77f}, {-2.93f, y, -8.1f}, 0.43f, iron);
            pipe(axis, {-4.15f, y, 17.74f}, {-2.93f, y, 19.1f}, 0.43f, iron);
            for (float z : {-4.2f, 0.08f, 5.3f, 10.6f, 15.36f}) {
                pipe(axis, {-4.15f, y, z - 0.115f}, {-4.15f, y, z + 0.115f}, 0.56f, rust);
            }
        }
        for (float z : {-2.89f, 5.45f, 13.86f}) {
            const float floor = seabedHeight(-4.15f, z) - 0.50f;
            beam(axis, {-4.15f, floor, z}, {-4.15f, -5.88f, z}, 0.76f, 0.74f, concrete);
            beam(axis, {-4.34f, -5.88f, z}, {-1.78f, -5.88f, z}, 0.26f, 0.39f, iron);
            beam(axis, {-4.27f, -5.88f, z}, {-1.94f, -3.42f, z}, 0.17f, 0.19f, panel);
        }

        // The insulated cable run connects the upper service floors across the trench.
        for (float x : {-3.67f, -3.42f, -3.17f}) {
            glm::vec3 last(x, 6.4f, -7.45f);
            for (int section = 1; section <= 15; ++section) {
                const float t = float(section) / 15.0f;
                const glm::vec3 next(x - 0.28f * std::sin(tau * 0.5f * t),
                    glm::mix(6.4f, 8.15f, t) - 7.6f * t * (1.0f - t), glm::mix(-7.45f, 18.45f, t));
                pipe(axis, last, next, 0.055f, iron * 0.69f);
                last = next;
            }
        }
    }

    void freightBlock(const Site& site, float width, float depth, float height)
    {
        const float plinth = 2.8f;
        block(site, {0, 0.5f, 0}, {width * 1.15f, 5.82f, depth * 1.14f}, concrete * 0.74f);
        block(site, {0, (height + plinth) * 0.5f, 0}, {width, height - plinth, depth}, panel);
        block(site, {-width * 0.18f, height + 1.48f, depth * 0.1f},
              {width * 0.62f, 3.64f, depth * 0.62f}, iron);
        block(site, {0, height - 0.24f, 0}, {width * 1.09f, 0.38f, depth * 1.09f}, panel);
        for (float x : {-0.42f, -0.15f, 0.14f, 0.42f}) {
            block(site, {width * x, height * 0.49f, -0.52f * depth},
                  {width * 0.067f, height * 0.79f, 0.47f}, concrete * 0.78f);
        }
        block(site, {0.005f, height - 2.64f, -0.511f * depth}, {0.83f * width, 0.57f, 0.28f}, iron * 0.68f);
        for (float x : {-0.348f, -0.22f, -0.092f, 0.036f, 0.164f, 0.292f}) {
            block(site, {width * x, height - 2.64f, -0.511f * depth - 0.16f},
                  {width * 0.093f, 0.083f, 0.040f}, lamp * 0.24f, -1.0f);
        }
    }

    Site place(float x, float z, float angle)
    {
        return {{x, seabedHeight(x, z) - 0.44f, z}, angle};
    }

    void headframe(const Site& site, float width, float height, float depth)
    {
        const float w = width * 0.5f, d = depth * 0.5f;
        for (int side : {-1, 1}) {
            const float x = side * w;
            for (int end : {-1, 1}) {
                const float z = end * d;
                beam(site, {x, -2.0f, z}, {x, 1.45f, z}, 2.35f, 2.36f, concrete, 0.91f);
                beam(site, {x, 1.0f, z}, {x * 0.72f, height, z}, 0.55f, 0.57f, iron);
                beam(site, {x, 1.22f, z}, {x * 0.72f, height * 0.61f, -z}, 0.23f, 0.27f, rust);
            }
            beam(site, {x * 0.75f, height, -d}, {x * 0.75f, height, d}, 0.66f, 0.65f, iron);
        }
        for (int end : {-1, 1}) {
            const float z = end * d;
            beam(site, {-w, height * 0.50f, z}, {w * 0.74f, height * 0.96f, z}, 0.18f, 0.21f, iron);
            beam(site, {-w * 0.80f, height, z}, {w * 0.80f, height, z}, 0.53f, 0.69f, iron);
            beam(site, {-w * 0.87f, height * 0.53f, z}, {w * 0.87f, height * 0.53f, z}, 0.39f, 0.34f, rust);
        }
        beam(site, {0, height, 0}, {0, height + 1.18f, 0}, width * 0.63f, depth * 1.26f, iron);
        pipe(site, {0.35f, height, 0.05f}, {0.35f, height * 0.37f, 0.05f}, 0.078f, rust);
        beam(site, {0.35f, height * 0.35f, 0.05f}, {0.35f, height * 0.44f, 0.05f}, 1.2f, 0.87f, iron);
    }

    void sluice(const Site& site, float width, float height)
    {
        const float half = width * 0.5f;
        for (int side : {-1, 1}) {
            const float x = side * half;
            beam(site, {x, -1.6f, 0}, {x, height, 0}, 2.46f, 2.17f, concrete, 0.91f);
            beam(site, {x, -1.3f, 3.2f}, {x, height * 0.62f, 0.4f}, 1.62f, 1.90f, concrete * 0.83f, 0.91f);
            beam(site, {x, height, 0}, {x, height + 0.46f, 0}, 2.95f, 2.58f, concrete * 0.90f, 0.92f);
        }
        beam(site, {-half - 0.12f, height * 0.78f, 0}, {half + 0.12f, height * 0.78f, 0},
             2.34f, 1.52f, concrete, 0.91f);
        beam(site, {-half - 0.53f, height * 0.92f, 0}, {half + 0.53f, height * 0.92f, 0},
             2.66f, 0.42f, iron);
        for (int i = -5; i <= 5; ++i) {
            const float x = float(i) * (half - 0.90f) / 5.0f;
            const float end = i % 4 == 0 ? 2.3f : -0.8f;
            beam(site, {x, end, -0.27f}, {x, height * 0.77f, -0.18f}, 0.19f, 0.29f, iron);
        }
        beam(site, {-half, 3.35f, -0.14f}, {half, 3.35f, -0.14f}, 0.34f, 0.34f, rust);
    }

    void pumpWorks(const Site& site)
    {
        for (int i : {-1, 1}) {
            const float x = float(i) * 2.95f;
            const float top = i < 0 ? 10.4f : 13.1f;
            beam(site, {x, -1.8f, 0}, {x, 1.7f, 0}, 4.4f, 4.6f, concrete, 0.91f);
            pipe(site, {x, 1.2f, 0}, {x, top, 0}, 1.72f, iron, true);
            for (float y : {1.65f, 4.5f, 7.5f, top - 0.54f})
                pipe(site, {x, y - 0.14f, 0}, {x, y + 0.14f, 0}, 1.85f, rust);
            pipe(site, {x, 2.6f, 1.3f}, {x, 2.6f, 5.5f}, 0.91f, iron, true);
            pipe(site, {x, 2.6f, 4.97f}, {x, 2.6f, 5.19f}, 1.04f, rust);
            for (float z : {-1.72f, 1.72f})
                beam(site, {x + 1.08f, 1.7f, z}, {x + 1.08f, top * 0.71f, z},
                     0.18f, 0.18f, rust);
        }
        beam(site, {-5.6f, 6.0f, 0.94f}, {5.4f, 6.0f, 0.94f}, 1.08f, 0.44f, iron);
        beam(site, {-5.6f, 6.92f, 1.40f}, {5.4f, 6.92f, 1.40f}, 0.095f, 0.095f, rust);
        for (int i = -5; i <= 5; ++i)
            beam(site, {float(i), 6.0f, 1.40f}, {float(i), 6.93f, 1.40f}, 0.09f, 0.09f, iron);
    }

    void mooring(const Site& site, float height, float lean)
    {
        beam(site, {0, -0.8f, 0}, {0, 0.8f, 0}, 3.4f, 2.75f, concrete, 0.95f);
        beam(site, {0, 0.45f, 0}, {0, 1.36f, 0}, 0.55f, 0.50f, iron);
        glm::vec3 last(0, 1.25f, 0);
        for (int segment = 1; segment <= 14; ++segment) {
            const float t = float(segment) / 14.0f;
            const glm::vec3 next(lean * t * t, glm::mix(1.25f, height, t), std::sin(t * tau * 0.42f));
            pipe(site, last, next, 0.076f, iron);
            last = next;
        }
        const glm::vec3 buoy = last + glm::vec3(0, 0.61f, 0);
        pipe(site, last, buoy + glm::vec3(0, 0.72f, 0), 0.64f, rust);
        pipe(site, buoy - glm::vec3(0, 0.18f, 0), buoy + glm::vec3(0, 0.18f, 0), 0.69f, iron);
        beam(site, buoy + glm::vec3(0, 0.61f, 0), buoy + glm::vec3(0.24f, 0.97f, 0.07f),
             0.22f, 0.19f, iron);
    }

    void buildRuins()
    {
        // Landmarks at different bearings, with smaller piles receding beyond them.
        freightBlock(place(-28.5f, 32.5f, -0.67f), 9.5f, 8.8f, 19.8f);
        freightBlock(place(-42.8f, 18.4f, -1.15f), 11.0f, 9.2f, 24.9f);
        freightBlock(place(-40.3f, 38.8f, -0.65f), 10.1f, 10.0f, 16.3f);
        freightBlock(place(-35.6f, -6.8f, -1.6f), 9.1f, 8.5f, 15.1f);
        freightBlock(place(25.0f, -34.2f, 2.81f), 11.8f, 9.9f, 20.1f);
        freightBlock(place(37.1f, 21.6f, 0.81f), 11.3f, 8.4f, 16.3f);
        pumpWorks(place(-9.0f, 30.0f, 0.35f));
        headframe(place(23.0f, 25.0f, -0.47f), 8.8f, 16.15f, 5.2f);
        sluice(place(-25.0f, 14.0f, 0.74f), 9.5f, 11.2f);
        headframe(place(-24.0f, -14.0f, 0.49f), 7.6f, 13.2f, 4.7f);
        pumpWorks(place(0.0f, -27.0f, 2.40f));
        sluice(place(29.0f, -10.0f, -0.68f), 10.8f, 9.7f);
        mooring(place(13.2f, 17.9f, -0.7f), 19.0f, 2.9f);
        mooring(place(-15.8f, -5.7f, 1.9f), 21.3f, 3.8f);
        mooring(place(10.3f, -14.3f, 0.5f), 17.5f, -2.7f);

        const Site outfall = place(11.9f, 19.8f, 2.53f);
        beam(outfall, {0, -0.58f, -1.2f}, {0, 1.23f, -1.2f}, 5.2f, 3.6f, concrete, 0.91f);
        pipe(outfall, {0, 1.55f, -2.9f}, {0, 1.64f, 3.05f}, 1.92f, iron, true);
        pipe(outfall, {0, 1.63f, 2.77f}, {0, 1.64f, 3.04f}, 2.04f, rust, true);
        for (int i = 0; i < 14; ++i) {
            const float angle = tau * float(i) / 14.0f;
            const float radius = random(49.0f, 73.0f);
            const Site site = place(radius * std::cos(angle), 5.5f + radius * std::sin(angle), angle);
            for (int column = 0; column < 4; ++column) {
                const float x = 3.9f * float(column - 2);
                const float height = random(6.7f, 12.1f);
                beam(site, {x, -2.5f, 0}, {x, height, 0}, 1.0f, 1.6f, concrete, 0.92f);
                if (column < 3)
                    beam(site, {x, 5.2f, 0}, {x + 4.02f, 5.2f, 0}, 1.03f, 0.55f, iron);
            }
        }
        for (int i = 0; i < 6; ++i) {
            const float z = -11.2f + float(i) * 7.1f;
            const Site base = place(-9.2f + std::sin(z * 0.26f) * 2.15f, z, 0.48f + float(i) * 0.34f);
            pipe(base, {0, 0.22f, -1.43f}, {0, 0.73f, 1.83f}, 0.81f, iron, true);
            pipe(base, {0, 0.69f, 1.53f}, {0, 0.72f, 1.71f}, 0.93f, rust);
            beam(base, {1.9f, -0.38f, -2.3f}, {2.7f, 0.59f, 1.34f},
                 0.51f, 0.44f, rust);
        }
    }

    std::mt19937 m_random;
};

class WaterVolume : public Renderable
{
public:
    explicit WaterVolume(const ShaderProgramPtr& shader) : Renderable(shader)
    {
        priority() = -1;
        glcheck(glGenVertexArrays(1, &m_vao));
    }

    ~WaterVolume() override
    {
        glcheck(glDeleteVertexArrays(1, &m_vao));
    }

private:
    void do_draw() override
    {
        // The triangle is at the far plane, so it only shades water behind opaque geometry.
        glcheck(glDepthFunc(GL_LEQUAL));
        glcheck(glDepthMask(GL_FALSE));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glDrawArrays(GL_TRIANGLES, 0, 3));
        glcheck(glBindVertexArray(0));
        glcheck(glDepthMask(GL_TRUE));
        glcheck(glDepthFunc(GL_LESS));
    }

    GLuint m_vao = 0;
};

class PortalLightShafts : public Renderable
{
public:
    explicit PortalLightShafts(const ShaderProgramPtr& shader) : Renderable(shader)
    {
        priority() = -2;
        glcheck(glGenVertexArrays(1, &m_vao));
    }

    ~PortalLightShafts() override
    {
        glcheck(glDeleteVertexArrays(1, &m_vao));
    }

private:
    void do_draw() override
    {
        glcheck(glUniform3f(m_shaderProgram->getUniformLocation("lampLayout"),
                            entryZ - landingLampOffset, intakeZ + landingLampOffset, landingLampY));
        glcheck(glUniform3f(m_shaderProgram->getUniformLocation("lampColor"), lamp.r, lamp.g, lamp.b));
        glcheck(glEnable(GL_BLEND));
        glcheck(glBlendFunc(GL_ONE, GL_ONE));
        glcheck(glDepthMask(GL_FALSE));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, 2));
        glcheck(glBindVertexArray(0));
        glcheck(glDepthMask(GL_TRUE));
        glcheck(glBlendFunc(GL_ONE, GL_ZERO));
        glcheck(glDisable(GL_BLEND));
    }

    GLuint m_vao = 0;
};

class MarineSnow : public Renderable
{
public:
    explicit MarineSnow(const ShaderProgramPtr& shader) : Renderable(shader)
    {
        priority() = -3;
        glcheck(glGenVertexArrays(1, &m_vao));
    }

    ~MarineSnow() override
    {
        glcheck(glDeleteVertexArrays(1, &m_vao));
    }

private:
    void do_draw() override
    {
        glcheck(glEnable(GL_BLEND));
        glcheck(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
        glcheck(glDepthMask(GL_FALSE));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glDrawArrays(GL_POINTS, 0, 1600));
        glcheck(glBindVertexArray(0));
        glcheck(glDepthMask(GL_TRUE));
        glcheck(glBlendFunc(GL_ONE, GL_ZERO));
        glcheck(glDisable(GL_BLEND));
    }

    GLuint m_vao = 0;
};
} // namespace

void addUnderwaterEnvironment(Viewer& viewer)
{
    const auto seabedShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/seabedFragment.glsl");
    viewer.addShaderProgram(seabedShader);
    viewer.addRenderable(std::make_shared<Seabed>(seabedShader));

    for (float z : {entryZ - landingLampOffset, intakeZ + landingLampOffset}) {
        viewer.addPointLight(std::make_shared<PointLight>(
            glm::vec3(0, landingLampY - 0.24f, z), lamp * 0.012f, lamp * 2.20f, lamp * 1.30f,
            1.0f, 0.16f, 0.13f));
    }

    const auto waterShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/waterVolumeVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/waterVolumeFragment.glsl");
    viewer.addShaderProgram(waterShader);
    viewer.addRenderable(std::make_shared<WaterVolume>(waterShader));

    const auto shaftShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/portalShaftVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/portalShaftFragment.glsl");
    viewer.addShaderProgram(shaftShader);
    viewer.addRenderable(std::make_shared<PortalLightShafts>(shaftShader));

    const auto snowShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/marineSnowVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/marineSnowFragment.glsl");
    viewer.addShaderProgram(snowShader);
    viewer.addRenderable(std::make_shared<MarineSnow>(snowShader));
}
