#include <Viewer.hpp>
#include "scenes/UnderwaterEnvironment.hpp"
#include "scenes/BranchScenes.hpp"
#include "scenes/SwimmingTentacles.hpp"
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
#include <iostream>
#include <vector>

namespace {
constexpr float openingDuration = 27.0f;
constexpr float blackScreenDuration = 0.4f;
const glm::vec3 ryanStart(-1.0f, -1.0f, 0.0f);
const glm::vec3 ryanDestination(0.0f, -1.0f, 10.0f);
const glm::vec3 joyGlowCenter(-0.36f, 3.30f, 0.24f);
const glm::vec4 underwaterColor(0.05f, 0.05f, 0.05f, 1.0f);
constexpr float characterSaturation = 0.19f;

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

void updateOpeningCamera(Viewer& viewer, float time)
{
    // Match Ryan's overall progress while smoothing out each individual power stroke.
    const float progress = glm::smoothstep(0.0f, travelDuration, time);
    const glm::vec3 follow = glm::mix(ryanStart, ryanDestination, progress);
    const float reveal = glm::smoothstep(10.0f, 22.0f, time);
    const glm::vec3 eye = glm::mix(follow + glm::vec3(0.72f, 1.65f, -4.1f),
                                  glm::vec3(-3.1f, 2.2f, 5.1f), reveal);
    const glm::vec3 target = glm::mix(follow + glm::vec3(0.38f, 0.93f, 2.3f),
                                     glm::vec3(3.55f, 0.95f, 10.1f), reveal);
    viewer.getCamera().setFov(glm::radians(glm::mix(51.0f, 64.0f, reveal)));
    viewer.getCamera().setViewMatrix(glm::lookAt(eye, target, glm::vec3(0.0f, 1.0f, 0.0f)));
}

class RyanRenderable : public TexturedLightedMeshRenderable
{
public:
    using TexturedLightedMeshRenderable::TexturedLightedMeshRenderable;

private:
    void do_draw() override
    {
        glcheck(glUniform1f(m_shaderProgram->getUniformLocation("colorSaturation"), characterSaturation));
        const GLint emission = m_shaderProgram->getUniformLocation("neonEmission");
        glcheck(glUniform3fv(emission, 1, glm::value_ptr(m_reflectedGlow)));
        TexturedLightedMeshRenderable::do_draw();
        glcheck(glUniform3f(emission, 0.0f, 0.0f, 0.0f));
    }

    void do_animate(float time) override
    {
        const float t = time;
        const float cycles = strokeCycles(glm::min(t, travelDuration));
        const float phase = glm::fract(cycles);
        const float strokeDistance = (std::floor(cycles) + distanceWithinStroke(phase)) / strokeCount;
        const float carry = glm::smoothstep(0.0f, travelDuration, t);
        const float progress = glm::mix(strokeDistance, carry, 0.14f);
        const float effort = glm::smoothstep(0.0f, 0.35f, t)
            * (1.0f - glm::smoothstep(travelDuration - 0.55f, travelDuration, t));
        glm::vec3 position = glm::mix(ryanStart, ryanDestination, progress);
        position.y += 0.19f * effort * std::sin(tau * (phase - 0.14f));
        const float pitch = 0.18f + 0.065f * effort * std::sin(tau * (phase + 0.06f));
        const float yaw = 0.25f * tau * glm::smoothstep(travelDuration, travelDuration + 4.0f, t);
        m_reflectedGlow = 0.24f * joyGlowStrength(time) * joyGlow;
        const glm::quat rotation = glm::angleAxis(yaw, glm::vec3(0.0f, 1.0f, 0.0f))
            * glm::angleAxis(pitch, glm::vec3(1.0f, 0.0f, 0.0f));
        setGlobalTransform(GeometricTransformation(position, rotation, glm::vec3(0.3f)).toMatrix());
    }

    glm::vec3 m_reflectedGlow{0.0f};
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

        const float sceneTime = time;
        const float approach = glm::smoothstep(0.0f, 21.0f, sceneTime);

        glm::mat4 pose = getGlobalTransform();
        pose[3].x = glm::mix(pose[3].x, 7.5f, approach);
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

class StarField : public Renderable
{
public:
    StarField(const ShaderProgramPtr& shader, float revealStart, unsigned int count,
              unsigned int foregroundCount)
        : Renderable(shader), m_revealStart(revealStart), m_count(count),
          m_foregroundCount(foregroundCount)
    {
        priority() = -2;
        glcheck(glGenVertexArrays(1, &m_vao));
    }

    ~StarField() override
    {
        glcheck(glDeleteVertexArrays(1, &m_vao));
    }

private:
    void do_draw() override
    {
        glcheck(glUniform1f(m_shaderProgram->getUniformLocation("revealStart"), m_revealStart));
        glcheck(glUniform1i(m_shaderProgram->getUniformLocation("foregroundCount"), m_foregroundCount));
        glcheck(glEnable(GL_BLEND));
        glcheck(glBlendFunc(GL_ONE, GL_ONE));
        glcheck(glDepthMask(GL_FALSE));
        glcheck(glBindVertexArray(m_vao));
        // Camera-facing quads keep the glow independent of driver point-size limits.
        glcheck(glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, m_count));
        glcheck(glBindVertexArray(0));
        glcheck(glDepthMask(GL_TRUE));
        glcheck(glBlendFunc(GL_ONE, GL_ZERO));
        glcheck(glDisable(GL_BLEND));
    }

    GLuint m_vao = 0;
    float m_revealStart;
    GLsizei m_count;
    GLint m_foregroundCount;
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
        // The sculpt's forearm sits about 39 degrees forward of the upper arm at rest.
        constexpr float straightElbow = -0.68f;
        static const std::array<Pose, 5> poses = {{
            {0.0f, 0.0f, 0.0f},
            {11.0f, 0.0f, 0.0f},
            {16.0f, 1.28f, 0.20f},
            {21.0f, 1.46f, straightElbow},
            {openingDuration, 1.46f, straightElbow},
        }};
        const float t = glm::clamp(time, poses.front().time, poses.back().time);
        const auto next = std::upper_bound(poses.begin(), poses.end() - 1, t,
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

HierarchicalRenderablePtr initializeOpening(Viewer& viewer)
{
    ShaderProgramPtr joyArmShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/bobPinkVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment2.glsl");
    viewer.addShaderProgram(joyArmShader);

    const auto tentacleShader = addTentacleShader(viewer);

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
    attachSwimmingTentacles(joy, tentacleShader, false, TentaclePose::Opening);
    auto joyArm = std::make_shared<JoyArmRenderable>(joyArmShader, glm::vec3(0.3f, 2.52f, 0.2f));
    HierarchicalRenderable::addChild(joy, joyArm);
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
    attachSwimmingTentacles(ryan, tentacleShader, true, TentaclePose::Opening);
    viewer.addRenderable(ryan);

    return ryan;
}

void addUnderwaterSet(Viewer& viewer, const HierarchicalRenderablePtr& ryan,
                      float starRevealStart, unsigned int starCount, unsigned int foregroundStars)
{
    addUnderwaterEnvironment(viewer, glm::vec3(underwaterColor));

    auto starShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/starFieldVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/starFieldFragment.glsl");
    viewer.addShaderProgram(starShader);
    viewer.addRenderable(std::make_shared<StarField>(starShader, starRevealStart, starCount, foregroundStars));

    ShaderProgramPtr bridgeShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/underwaterBridgeFragment.glsl");
    viewer.addShaderProgram(bridgeShader);
    viewer.addRenderable(std::make_shared<BridgeRenderable>(bridgeShader, ryan));

    // Overall light before Joy's reveal. The water and solid meshes use this same moonlight.
    viewer.addDirectionalLight(std::make_shared<DirectionalLight>(
        glm::normalize(glm::vec3(0.25f, -0.95f, -0.19f)), glm::vec3(0.003f, 0.007f, 0.020f),
        glm::vec3(0.015f, 0.037f, 0.105f), glm::vec3(0.015f, 0.039f, 0.112f)));
}

struct Scene
{
    const char* name;
    HierarchicalRenderablePtr (*initialize)(Viewer&);
    float duration;
    float starRevealStart;
    unsigned int starCount;
    unsigned int foregroundStars;
    void (*updateCamera)(Viewer&, float);
};

const std::array<Scene, 3> scenes = {{
    {"Bridge", initializeOpening, openingDuration, 15.0f, 1800u, 0u, updateOpeningCamera},
    {"Neon Encounter", initializeNeonEncounter, 14.0f, -2.0f, 1800u, 0u, updateNeonEncounterCamera},
    {"Shooting", initializeShooting, shootingDuration, -4.0f, 7800u, 640u, updateShootingCamera},
}};

void loadScene(Viewer& viewer, const Scene& scene)
{
    viewer.clearScene();
    viewer.setBackgroundColor(underwaterColor);
    viewer.getCamera().setFov(glm::radians(57.0f));
    addUnderwaterSet(viewer, scene.initialize(viewer), scene.starRevealStart, scene.starCount,
                     scene.foregroundStars);
    viewer.resetAnimation();
    viewer.startAnimation();
    std::cout << "Playing " << scene.name << std::endl;
}
} // namespace

int main()
{
    Viewer viewer(1280, 720, underwaterColor);
    std::size_t sceneIndex = 0;
    loadScene(viewer, scenes[sceneIndex]);
    float lastFrameTime = -1.0f;
    float blackScreenStart = -1.0f;

    while (viewer.isRunning())
    {
        viewer.handleEvent();
        if (!viewer.isRunning()) break;

        float time = viewer.getTime();
        const float duration = scenes[sceneIndex].duration;
        if (sceneIndex + 1 < scenes.size() && time >= duration) {
            if (blackScreenStart < 0.0f) {
                viewer.setBackgroundColor(glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
                blackScreenStart = time;
            }
            if (time < blackScreenStart + blackScreenDuration) {
                glcheck(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
                viewer.display();
                continue;
            }

            loadScene(viewer, scenes[++sceneIndex]);
            lastFrameTime = -1.0f;
            blackScreenStart = -1.0f;
            time = 0.0f;
        } else {
            if (blackScreenStart >= 0.0f) {
                viewer.setBackgroundColor(underwaterColor);
                blackScreenStart = -1.0f;
            }
            time = glm::min(time, duration);
        }

        if (time != lastFrameTime) {
            viewer.animate(time);
            if (const auto updateCamera = scenes[sceneIndex].updateCamera)
                updateCamera(viewer, time);
            lastFrameTime = time;
        }
        viewer.draw(time);
        viewer.display();
    }

    return EXIT_SUCCESS;
}
