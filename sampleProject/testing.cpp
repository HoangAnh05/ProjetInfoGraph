#include <Viewer.hpp>
#include "scenes/UnderwaterEnvironment.hpp"
#include <ShaderProgram.hpp>
#include <MeshRenderable.hpp>
#include <HierarchicalRenderable.hpp>
#include <lighting/Light.hpp>
#include <lighting/Material.hpp>
#include <texturing/TexturedLightedMeshRenderable.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <gl_helper.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {
constexpr float tau = 2.0f * float(M_PI);
constexpr float floatPeriod = 4.0f;
constexpr float sceneDuration = 31.0f;
constexpr float travelDuration = 9.0f;
constexpr float strokeCount = 3.0f;
constexpr float powerStrokeEnd = 0.40f;
const glm::vec3 ryanStart(-1.0f, -1.0f, 0.0f);
const glm::vec3 ryanDestination(0.0f, -1.0f, 10.0f);
const glm::vec3 joyGlowCenter(-0.36f, 3.30f, 0.24f);
const glm::vec3 joyGlow(1.0f, 0.14f, 0.53f);
const glm::vec4 underwaterColor(0.05f, 0.05f, 0.05f, 1.0f);
constexpr float characterSaturation = 0.19f;

float joyGlowStrength(float time)
{
    return glm::smoothstep(0.55f * travelDuration, 0.93f * travelDuration, std::fmod(time, sceneDuration));
}

void addFloatingAnimation(
    const KeyframedHierarchicalRenderablePtr& body,
    const glm::vec3& bodyPosition,
    float baseYaw = 0.0f)
{
    constexpr unsigned int keyframes = 8u;
    for (unsigned int k = 0u; k <= keyframes; ++k) {
        const float fraction = float(k) / float(keyframes);
        const float t = floatPeriod * fraction;
        const float phase = tau * fraction;
        glm::vec3 position = bodyPosition + glm::vec3(0.0f, 0.4f * std::sin(phase), 0.15f * std::cos(phase));
        glm::quat tilt = glm::angleAxis(0.08f * std::sin(phase), glm::vec3(0.0f, 0.0f, 1.0f))
                          * glm::angleAxis(0.06f * std::cos(phase), glm::vec3(1.0f, 0.0f, 0.0f));
        glm::quat rotation = glm::angleAxis(baseYaw, glm::vec3(0.0f, 1.0f, 0.0f)) * tilt;
        body->addGlobalTransformKeyframe(GeometricTransformation(position, rotation, glm::vec3(2.0f)), t);
    }
}

float strokeCycles(float time)
{
    return time * strokeCount / travelDuration;
}

float smoothstepIntegral(float x)
{
    return x * x * x * (1.0f - 0.5f * x);
}

float distanceWithinStroke(float phase)
{
    // Integrate the speed gained during the power stroke and lost to drag during the glide.
    const float push = glm::clamp(phase / powerStrokeEnd, 0.0f, 1.0f);
    const float glide = glm::clamp((phase - powerStrokeEnd) / (1.0f - powerStrokeEnd), 0.0f, 1.0f);
    return 2.0f * (powerStrokeEnd * smoothstepIntegral(push)
        + (1.0f - powerStrokeEnd) * (glide - smoothstepIntegral(glide)));
}

class RyanRenderable : public TexturedLightedMeshRenderable
{
public:
    using TexturedLightedMeshRenderable::TexturedLightedMeshRenderable;

private:
    void do_draw() override
    {
        glcheck(glUniform1f(m_shaderProgram->getUniformLocation("colorSaturation"), characterSaturation));
        TexturedLightedMeshRenderable::do_draw();
    }

    void do_animate(float time) override
    {
        const float t = std::fmod(time, sceneDuration);
        const float cycles = strokeCycles(glm::min(t, travelDuration));
        const float phase = glm::fract(cycles);
        const float strokeDistance = (std::floor(cycles) + distanceWithinStroke(phase)) / strokeCount;
        const float carry = glm::smoothstep(0.0f, travelDuration, t);
        const float progress = glm::mix(strokeDistance, carry, 0.14f);
        const float effort = glm::smoothstep(0.0f, 0.35f, t)
            * (1.0f - glm::smoothstep(travelDuration - 0.55f, travelDuration, t));
        glm::vec3 position = glm::mix(ryanStart, ryanDestination, progress);
        position.y += 0.19f * effort * std::sin(tau * (phase - 0.14f));
        const float pitch = 0.11f * effort * std::sin(tau * (phase + 0.06f));
        const float yaw = 0.25f * tau * glm::smoothstep(travelDuration, travelDuration + 2.0f, t);
        const glm::quat rotation = glm::angleAxis(yaw, glm::vec3(0.0f, 1.0f, 0.0f))
            * glm::angleAxis(pitch, glm::vec3(1.0f, 0.0f, 0.0f));
        setGlobalTransform(GeometricTransformation(position, rotation, glm::vec3(0.3f)).toMatrix());
    }
};

class SwimmingTentacles : public HierarchicalRenderable
{
public:
    SwimmingTentacles(const ShaderProgramPtr& shader, const glm::vec3& base,
                      float attachRadius, bool swimsForward)
        : HierarchicalRenderable(shader), m_swimsForward(swimsForward)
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
            const float length = (m_swimsForward ? 3.45f : 3.65f) + 0.48f * std::sin(2.4f * i + 0.5f);
            const float radius = 0.078f + 0.012f * std::cos(1.7f * i);
            m_strands.push_back({base + attachRadius * radial, radial, length, radius, false});
        }
        if (m_swimsForward) {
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
        const float phase = tau * (m_swimsForward ? strokeCycles(time) : time / floatPeriod);
        const float wave = phase - 0.77f * index - 5.4f * along;
        const float spread = 0.18f + (0.09f + 0.57f * along) * std::sin(wave);
        const float sway = (0.05f + 0.30f * along) * std::cos(wave + 1.8f * along);
        glm::vec3 tangent = glm::vec3(0.0f, -1.0f, 0.0f) + spread * strand.radial + sway * side;
        if (m_swimsForward) {
            // The stroke moves backwards quickly and recovers slowly. The bend travels towards the tip.
            const float delayed = glm::fract(strokeCycles(time) - 0.017f * (index % 5u) - 0.20f * along);
            const float sweep = glm::smoothstep(0.0f, powerStrokeEnd, delayed)
                - glm::smoothstep(powerStrokeEnd, 1.0f, delayed);
            const float effort = glm::mix(1.0f, 0.25f, glm::smoothstep(travelDuration, 6.5f, time));
            tangent.z += effort * (0.14f - (0.60f + 1.22f * along) * sweep);
        }
        if (strand.gestures) {
            const float waveGesture = std::sin(0.5f * tau * glm::clamp(time, 0.0f, 1.0f));
            const float curl = waveGesture * (0.65f + 1.15f * along);
            tangent = glm::angleAxis(curl, glm::vec3(1.0f, 0.0f, 0.0f)) * tangent;
        }
        return glm::normalize(tangent);
    }

    void do_animate(float time) override
    {
        const float t = std::fmod(time, m_swimsForward ? sceneDuration : floatPeriod);
        m_glowStrength = joyGlowStrength(time);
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
        const glm::vec3 color = m_swimsForward ? glm::vec3(0.019f, 0.033f, 0.066f)
            : glm::mix(glm::vec3(0.012f, 0.020f, 0.043f), joyGlow * 0.62f, m_glowStrength);
        glcheck(glUniformMatrix4fv(m_shaderProgram->getUniformLocation("modelViewMat"), 1, GL_FALSE, glm::value_ptr(modelView)));
        glcheck(glUniform3fv(m_shaderProgram->getUniformLocation("baseColor"), 1, glm::value_ptr(color)));
        glcheck(glUniform1i(m_shaderProgram->getUniformLocation("emissive"), !m_swimsForward));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_SHORT, nullptr));
        glcheck(glBindVertexArray(0));
    }

    bool m_swimsForward;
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

class JoyRenderable : public TexturedLightedMeshRenderable
{
public:
    JoyRenderable(const ShaderProgramPtr& shader, const std::string& mesh, const MaterialPtr& material,
                  const std::string& texture, const PointLightPtr& light)
        : TexturedLightedMeshRenderable(shader, mesh, material, texture), m_light(light)
    {}

    float glowStrength() const { return m_glowStrength; }

private:
    void do_animate(float time) override
    {
        TexturedLightedMeshRenderable::do_animate(time);

        const float sceneTime = std::fmod(time, sceneDuration);
        const float approach = glm::smoothstep(0.0f, 14.0f, sceneTime);

        glm::mat4 pose = getGlobalTransform();
        pose[3].x = glm::mix(pose[3].x, 9.5f, approach);
        setGlobalTransform(pose);

        m_glowStrength = joyGlowStrength(time);
        m_light->setGlobalTransform(getGlobalTransform() * getTranslationMatrix(joyGlowCenter));
        m_light->setAmbient(joyGlow * (0.32f * m_glowStrength));
        m_light->setDiffuse(joyGlow * (2.65f * m_glowStrength));
        m_light->setSpecular(joyGlow * (1.34f * m_glowStrength));
    }

    void do_draw() override
    {
        const GLint location = m_shaderProgram->getUniformLocation("neonEmission");
        const glm::vec3 emission = joyGlow * (0.95f * m_glowStrength);
        glcheck(glUniform1f(m_shaderProgram->getUniformLocation("colorSaturation"), characterSaturation));
        glcheck(glUniform3fv(location, 1, glm::value_ptr(emission)));
        TexturedLightedMeshRenderable::do_draw();
        glcheck(glUniform3f(location, 0.0f, 0.0f, 0.0f));
    }

    PointLightPtr m_light;
    float m_glowStrength = 0.0f;
};

class JoyHalo : public Renderable
{
public:
    JoyHalo(const ShaderProgramPtr& shader, const std::shared_ptr<JoyRenderable>& joy)
        : Renderable(shader), m_joy(joy)
    {
        priority() = -2; // Blend over the water and opaque scenery, before the suspended silt.
        glcheck(glGenVertexArrays(1, &m_vao));
    }

    ~JoyHalo() override
    {
        glcheck(glDeleteVertexArrays(1, &m_vao));
    }

private:
    void do_draw() override
    {
        const glm::vec3 center(m_joy->computeTotalGlobalTransform() * glm::vec4(joyGlowCenter, 1.0f));
        const glm::vec3 halo = joyGlow * (0.84f * m_joy->glowStrength());
        glcheck(glUniform3fv(m_shaderProgram->getUniformLocation("glowCenter"), 1, glm::value_ptr(center)));
        glcheck(glUniform3fv(m_shaderProgram->getUniformLocation("glowColor"), 1, glm::value_ptr(halo)));
        glcheck(glEnable(GL_BLEND));
        glcheck(glBlendFunc(GL_ONE, GL_ONE));
        glcheck(glDepthMask(GL_FALSE));
        glcheck(glBindVertexArray(m_vao));
        glcheck(glDrawArrays(GL_TRIANGLE_STRIP, 0, 4));
        glcheck(glBindVertexArray(0));
        glcheck(glDepthMask(GL_TRUE));
        glcheck(glBlendFunc(GL_ONE, GL_ZERO));
        glcheck(glDisable(GL_BLEND));
    }

    std::shared_ptr<JoyRenderable> m_joy;
    GLuint m_vao = 0;
};

class BridgeRenderable : public TexturedMeshRenderable
{
public:
    BridgeRenderable(const ShaderProgramPtr& shader, const HierarchicalRenderablePtr& ryan)
        : TexturedMeshRenderable(shader,
            SFML_GRAPHICS_ASSET_DIR "/meshes/underwater_bridge/underwater_bridge.obj",
            SFML_GRAPHICS_ASSET_DIR "/meshes/underwater_bridge/underwater_bridge_atlas.png"),
          m_ryan(ryan)
    {
        const sf::Image& atlas = image();
        const sf::Vector2u size = atlas.getSize();
        glcheck(glBindTexture(GL_TEXTURE_2D, m_texId));
        glcheck(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.x, size.y, 0,
                            GL_RGBA, GL_UNSIGNED_BYTE, atlas.getPixelsPtr()));
        glcheck(glGenerateMipmap(GL_TEXTURE_2D));
        glcheck(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR));
        glcheck(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR));
        glcheck(glBindTexture(GL_TEXTURE_2D, 0));
    }

private:
    void do_draw() override
    {
        const glm::vec4& position = m_ryan->getGlobalTransform()[3];
        glcheck(glUniform2f(m_shaderProgram->getUniformLocation("ryanPosition"), position.x, position.z));
        glcheck(glUniform3f(m_shaderProgram->getUniformLocation("waterColor"),
                            underwaterColor.r, underwaterColor.g, underwaterColor.b));
        TexturedMeshRenderable::do_draw();
    }

    HierarchicalRenderablePtr m_ryan;
};

class JoyArmRenderable : public MeshRenderable
{
public:
    JoyArmRenderable(const ShaderProgramPtr& shader, const glm::vec3& shoulder)
        : MeshRenderable(shader, std::string(SFML_GRAPHICS_ASSET_DIR "/meshes/arm-hand-sculpting/joy_arm.obj")),
          m_shoulder(shoulder)
    {
        const glm::vec3 sculptShoulder(-0.88f, 2.84f, 0.04f);
        // Keep the sculpt's Y axis vertical and turn the bent forearm toward Ryan.
        const glm::quat alignment = glm::angleAxis(-0.25f * tau, glm::vec3(0, 1, 0));
        setLocalTransform(glm::mat4_cast(alignment) * getScaleMatrix(0.29f)
            * getTranslationMatrix(-sculptShoulder));
        do_animate(0.0f);
    }

private:
    struct Pose
    {
        float time;
        float shoulderLift;
        float elbowBend;
    };

    void do_animate(float time) override
    {
        // The sculpt already has a bent elbow. Negative values extend it for the reach.
        static const std::array<Pose, 7> poses = {{
            {0.0f, 0.0f, 0.0f},
            {8.5f, 0.0f, 0.0f},
            {10.0f, 2.26f, 0.38f},
            {16.0f, 2.26f, 0.38f},
            {18.0f, 1.50f, -0.62f},
            {30.0f, 1.50f, -0.47f},
            {sceneDuration, 1.44f, -0.36f},
        }};
        const float t = std::fmod(time, sceneDuration);
        const auto next = std::upper_bound(poses.begin(), poses.end(), t,
            [](float value, const Pose& pose) { return value < pose.time; });
        const Pose& previous = *(next - 1);
        const float blend = glm::smoothstep(previous.time, next->time, t);
        const float lift = glm::mix(previous.shoulderLift, next->shoulderLift, blend);
        m_elbowBend = glm::mix(previous.elbowBend, next->elbowBend, blend);
        m_emission = joyGlow * joyGlowStrength(time);

        const glm::quat rotation = glm::angleAxis(-lift, glm::vec3(1, 0, 0));
        setGlobalTransform(GeometricTransformation(m_shoulder, rotation, glm::vec3(1.0f)).toMatrix());
    }

    void do_draw() override
    {
        glcheck(glUniform2f(m_shaderProgram->getUniformLocation("elbowRotation"),
                            std::cos(m_elbowBend), std::sin(m_elbowBend)));
        glcheck(glUniform3fv(m_shaderProgram->getUniformLocation("armEmission"), 1,
                            glm::value_ptr(m_emission)));
        MeshRenderable::do_draw();
    }

    glm::vec3 m_shoulder;
    glm::vec3 m_emission{0.0f};
    float m_elbowBend = 0.0f;
};

void initialize_scene( Viewer& viewer )
{
    viewer.getCamera().setFov(glm::radians(57.0f));
    viewer.getCamera().setViewMatrix(glm::lookAt(
        ryanStart + glm::vec3(1.65f, 2.0f, -6.15f),
        ryanDestination + glm::vec3(1.5f, 2.15f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)));

    addUnderwaterEnvironment(viewer, glm::vec3(underwaterColor));

    ShaderProgramPtr joyArmShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/bobPinkVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment2.glsl");
    viewer.addShaderProgram(joyArmShader);

    ShaderProgramPtr tentacleShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/tentacleVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/tentacleFragment.glsl");
    viewer.addShaderProgram(tentacleShader);

    ShaderProgramPtr texturedLightShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureFragment.glsl");
    viewer.addShaderProgram(texturedLightShader);

    ShaderProgramPtr haloShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/joyHaloVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/joyHaloFragment.glsl");
    viewer.addShaderProgram(haloShader);

    const std::string joyMesh = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.obj";
    const std::string joyTexture = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.jpg";
    // The positive-X rail is at x = 2.24, between Ryan's route and Joy.
    const glm::vec3 joyPosition(15.0f, -5.0f, 10.0f);
    PointLightPtr joyLight = std::make_shared<PointLight>(
        joyPosition + joyGlowCenter, glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f),
        1.0f, 0.10f, 0.045f);
    viewer.addPointLight(joyLight);

    MaterialPtr joyMaterial = Material::Pearl();
    joyMaterial->setAmbient(glm::vec3(1.15f));
    auto joy = std::make_shared<JoyRenderable>(texturedLightShader, joyMesh, joyMaterial, joyTexture, joyLight);
    addFloatingAnimation(joy, joyPosition, -float(M_PI) * 0.5f);
    // Embed the roots in the scanned necks so all strands emerge from the body.
    const glm::vec3 joyTentacleBase(-0.55f, 3.15f, 0.0f);
    HierarchicalRenderable::addChild(joy,
        std::make_shared<SwimmingTentacles>(tentacleShader, joyTentacleBase, 0.34f, false));
    HierarchicalRenderable::addChild(joy,
        std::make_shared<JoyArmRenderable>(joyArmShader, glm::vec3(0.3f, 2.52f, 0.2f)));
    viewer.addRenderable(joy);
    viewer.addRenderable(std::make_shared<JoyHalo>(haloShader, joy));

    const std::string ryanMesh = SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/ryan.obj";
    const std::string ryanTexture = SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/Scaniverse_2026_11_30_112047.jpg";
    MaterialPtr ryanMaterial = Material::Pearl();
    ryanMaterial->setAmbient(glm::vec3(0.5f));
    auto ryan = std::make_shared<RyanRenderable>(texturedLightShader, ryanMesh, ryanMaterial, ryanTexture);

    // Normalize the scan in local space so the animated tentacles stay at scene scale.
    const float ryanScale = 10.0f;
    const glm::vec3 ryanMeshCenter(-0.025321f, 0.542149f, -0.081907f);
    const glm::vec3 ryanBodyCenter(0.0f, 3.21f, 0.24f);
    ryan->setLocalTransform(getTranslationMatrix(ryanBodyCenter) *
                            getScaleMatrix(ryanScale) *
                            getTranslationMatrix(-ryanMeshCenter));
    const glm::vec3 ryanTentacleBase(0.01f, 2.36f, 0.58f);
    HierarchicalRenderable::addChild(ryan,
        std::make_shared<SwimmingTentacles>(tentacleShader, ryanTentacleBase, 0.44f, true));
    viewer.addRenderable(ryan);

    ShaderProgramPtr bridgeShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/underwaterBridgeFragment.glsl");
    viewer.addShaderProgram(bridgeShader);
    viewer.addRenderable(std::make_shared<BridgeRenderable>(bridgeShader, ryan));

    // Overall light before Joy's reveal. The water and solid meshes use this same moonlight.
    viewer.addDirectionalLight(std::make_shared<DirectionalLight>(
        glm::normalize(glm::vec3(0.25f, -0.95f, -0.19f)), glm::vec3(0.003f, 0.007f, 0.020f),
        glm::vec3(0.015f, 0.037f, 0.105f), glm::vec3(0.015f, 0.039f, 0.112f)));
    viewer.startAnimation();
}

} // namespace

int main() 
{
	Viewer viewer(1280,720, underwaterColor);
	initialize_scene(viewer);

	while( viewer.isRunning() )
	{
		viewer.handleEvent();
		viewer.animate();
		viewer.draw();
		viewer.display();
	}	

	return EXIT_SUCCESS;
}
