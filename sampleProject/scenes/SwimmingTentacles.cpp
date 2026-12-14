#include "SwimmingTentacles.hpp"
#include <ShaderProgram.hpp>
#include <Viewer.hpp>
#include <gl_helper.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {
class SwimmingTentacles : public HierarchicalRenderable
{
public:
    SwimmingTentacles(const ShaderProgramPtr& shader, const glm::vec3& base,
                      float attachRadius, bool isRyan, TentaclePose pose)
        : HierarchicalRenderable(shader), m_isRyan(isRyan), m_pose(pose)
    {
        for (unsigned int side = 0; side < sides; ++side) {
            const float angle = tau * float(side) / sides;
            m_ring[side] = glm::vec2(std::cos(angle), std::sin(angle));
        }
        for (unsigned int ring = 0; ring < rings; ++ring) {
            const float along = float(ring) / rings;
            m_taper[ring] = std::pow(1.0f - along, 1.12f);
        }

        std::vector<GLushort> indices;
        const unsigned int strandCount = 10u;
        for (unsigned int i = 0; i < strandCount; ++i) {
            const float angle = tau * (0.125f + float(i) / strandCount);
            const glm::vec3 radial(std::cos(angle), 0.0f, std::sin(angle));
            const float length = (m_isRyan ? 3.45f : 3.65f) + 0.48f * std::sin(2.4f * i + 0.5f);
            const float radius = 0.078f + 0.012f * std::cos(1.7f * i);
            m_strands.push_back({base + attachRadius * radial, radial, length, radius, false});
        }
        if (m_isRyan) {
            const glm::vec3 side(1.0f, 0.0f, 0.0f);
            m_strands.push_back({base + attachRadius * side, side, 2.6f, 0.105f, true});
        }
        for (unsigned int i = 0; i < m_strands.size(); ++i) {
            const unsigned int first = i * verticesPerStrand;
            const GLushort tip = first + rings * sides;
            for (unsigned int ring = 0; ring < rings; ++ring) {
                for (unsigned int side = 0; side < sides; ++side) {
                    const GLushort a = first + ring * sides + side;
                    const GLushort b = first + ring * sides + (side + 1) % sides;
                    if (ring + 1 == rings) {
                        indices.insert(indices.end(), {a, b, tip});
                    } else {
                        const GLushort c = a + sides;
                        const GLushort d = b + sides;
                        indices.insert(indices.end(), {a, b, c, b, d, c});
                    }
                }
            }
        }
        m_vertices.resize(m_strands.size() * verticesPerStrand);
        m_indexCount = indices.size();

        glcheck(glGenVertexArrays(1, &m_vao));
        glcheck(glGenBuffers(1, &m_vertexBuffer));
        glcheck(glGenBuffers(1, &m_indexBuffer));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_indexBuffer));
        glcheck(glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLushort), indices.data(), GL_STATIC_DRAW));
        glcheck(glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer));
        glcheck(glEnableVertexAttribArray(0));
        glcheck(glEnableVertexAttribArray(1));
        glcheck(glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position))));
        glcheck(glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal))));
        glcheck(glBindVertexArray(0));
        do_animate(0.0f);
    }

    ~SwimmingTentacles() override
    {
        glcheck(glDeleteBuffers(1, &m_indexBuffer));
        glcheck(glDeleteBuffers(1, &m_vertexBuffer));
        glcheck(glDeleteVertexArrays(1, &m_vao));
    }

private:
    static constexpr unsigned int sides = 8u;
    static constexpr unsigned int rings = 23u;
    static constexpr unsigned int verticesPerStrand = rings * sides + 1u;

    struct Strand {
        glm::vec3 root;
        glm::vec3 radial;
        float length;
        float radius;
        bool gestures;
    };
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
    };

    glm::vec3 tangentAt(const Strand& strand, float along, float time, unsigned int index) const
    {
        const glm::vec3 side(-strand.radial.z, 0.0f, strand.radial.x);
        const bool swimming = m_isRyan && m_pose == TentaclePose::Opening;
        const float phase = tau * (swimming ? strokeCycles(time) : time / floatPeriod);
        const float wave = phase - 0.77f * index - 5.4f * along;
        const float spread = 0.18f + (0.09f + 0.57f * along) * std::sin(wave);
        const float sway = (0.05f + 0.30f * along) * std::cos(wave + 1.8f * along);
        glm::vec3 tangent = glm::vec3(0.0f, -1.0f, 0.0f) + spread * strand.radial + sway * side;
        if (m_pose == TentaclePose::Seated) {
            // Drape the strands across the cushion and over its front edge.
            const float drape = glm::smoothstep(0.32f, 0.86f, along);
            return glm::normalize(glm::vec3(0.0f, -0.22f - 0.72f * drape, 1.0f - 0.62f * drape)
                                  + 0.36f * (spread * strand.radial + sway * side));
        }
        if (swimming) {
            // The stroke moves backwards quickly and recovers slowly. The bend travels towards the tip.
            const float delayed = glm::fract(strokeCycles(time) - 0.017f * (index % 5u) - 0.20f * along);
            const float sweep = glm::smoothstep(0.0f, powerStrokeEnd, delayed)
                - glm::smoothstep(powerStrokeEnd, 1.0f, delayed);
            const float effort = glm::mix(1.0f, 0.25f, glm::smoothstep(travelDuration, travelDuration + 1.5f, time));
            tangent.z += effort * (0.14f - (0.60f + 1.22f * along) * sweep);
        }
        if (swimming && strand.gestures) {
            const float waveGesture = std::sin(0.5f * tau * glm::clamp(time, 0.0f, 1.0f));
            const float curl = waveGesture * (0.65f + 1.15f * along);
            tangent = glm::angleAxis(curl, glm::vec3(1.0f, 0.0f, 0.0f)) * tangent;
        }
        return glm::normalize(tangent);
    }

    void do_animate(float time) override
    {
        const float t = time;
        m_glowStrength = m_pose == TentaclePose::Opening ? joyGlowStrength(time) : 0.72f;
        for (unsigned int i = 0; i < m_strands.size(); ++i) {
            const Strand& strand = m_strands[i];
            const float segmentLength = strand.length / rings;
            glm::vec3 center = strand.root;
            glm::vec3 tangent = tangentAt(strand, 0.0f, t, i);
            Vertex* vertex = m_vertices.data() + i * verticesPerStrand;
            for (unsigned int ring = 0; ring < rings; ++ring) {
                const glm::vec3 side = glm::normalize(glm::cross(tangent, strand.radial));
                const glm::vec3 radial = glm::cross(side, tangent);
                const float radius = strand.radius * m_taper[ring];
                for (const glm::vec2& point : m_ring) {
                    const glm::vec3 normal = point.x * radial + point.y * side;
                    *vertex++ = {center + radius * normal, normal};
                }
                const glm::vec3 next = tangentAt(strand, float(ring + 1) / rings, t, i);
                // Integrating unit tangents keeps the strand from stretching as it bends.
                center += segmentLength * glm::normalize(tangent + next);
                tangent = next;
            }
            *vertex = {center, tangent};
        }
        glcheck(glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer));
        glcheck(glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(Vertex), m_vertices.data(), GL_STREAM_DRAW));
    }

    void do_draw() override
    {
        const glm::mat4 modelView = m_viewer->getCamera().viewMatrix() * getModelMatrix();
        const glm::vec3 color = m_isRyan ? glm::vec3(0.019f, 0.033f, 0.066f)
            : glm::mix(glm::vec3(0.012f, 0.020f, 0.043f), joyGlow * 0.62f, m_glowStrength);
        glcheck(glUniformMatrix4fv(m_shaderProgram->getUniformLocation("modelViewMat"), 1, GL_FALSE, glm::value_ptr(modelView)));
        glcheck(glUniform3fv(m_shaderProgram->getUniformLocation("baseColor"), 1, glm::value_ptr(color)));
        glcheck(glUniform1i(m_shaderProgram->getUniformLocation("emissive"), !m_isRyan));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_SHORT, nullptr));
        glcheck(glBindVertexArray(0));
    }

    bool m_isRyan;
    TentaclePose m_pose;
    float m_glowStrength = 0.0f;
    std::array<glm::vec2, sides> m_ring;
    std::array<float, rings> m_taper;
    std::vector<Strand> m_strands;
    std::vector<Vertex> m_vertices;
    GLuint m_vao = 0;
    GLuint m_vertexBuffer = 0;
    GLuint m_indexBuffer = 0;
    GLsizei m_indexCount = 0;
};

} // namespace

ShaderProgramPtr addTentacleShader(Viewer& viewer)
{
    const auto shader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/tentacleVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/tentacleFragment.glsl");
    viewer.addShaderProgram(shader);
    return shader;
}

void attachSwimmingTentacles(const HierarchicalRenderablePtr& character, const ShaderProgramPtr& shader,
                             bool isRyan, TentaclePose pose)
{
    // Embed the roots in the scanned necks so all strands emerge from the body.
    const auto base = isRyan ? glm::vec3(0.01f, 2.36f, 0.58f) : glm::vec3(-0.55f, 3.15f, 0.0f);
    HierarchicalRenderable::addChild(character, std::make_shared<SwimmingTentacles>(
        shader, base, isRyan ? 0.44f : 0.34f, isRyan, pose));
}
