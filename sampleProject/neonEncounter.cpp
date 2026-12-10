#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <GeometricTransformation.hpp>
#include <Plane.hpp>
#include <QuadMeshRenderable.hpp>
#include <Utils.hpp>
#include <gl_helper.hpp>
#include <lighting/Light.hpp>
#include <lighting/Material.hpp>
#include <lighting/PointLightRenderable.hpp>
#include <texturing/TexturedLightedMeshRenderable.hpp>
#include <dynamics/ConstantForceField.hpp>
#include <dynamics/DynamicSystemRenderable.hpp>
#include <dynamics/EulerExplicitSolver.hpp>
#include <dynamics/ParticleRenderable.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
constexpr float animationDuration = 4.0f;
constexpr float pi = 3.14159265358979323846f;
constexpr float floorHeight = 1.0f;

void addCharacterMotion(
    const KeyframedHierarchicalRenderablePtr& character,
    const glm::vec3& basePosition,
    float baseYaw,
    bool hovering)
{
    const unsigned int frameCount = 8u;
    for (unsigned int k = 0u; k <= frameCount; ++k) {
        const float phase = 2.0f * pi * float(k) / float(frameCount);
        const float time = animationDuration * float(k) / float(frameCount);
        const glm::vec3 position = basePosition +
            glm::vec3(0.0f, (hovering ? 0.12f : 0.025f) * std::sin(phase), 0.0f);
        const glm::quat rotation =
            glm::angleAxis(baseYaw + 0.035f * std::sin(phase), glm::vec3(0.0f, 1.0f, 0.0f));
        character->addGlobalTransformKeyframe(
            GeometricTransformation(position, rotation, glm::vec3(1.0f)), time);
    }
}

void addPointLight(
    Viewer& viewer,
    const ShaderProgramPtr& flatShader,
    const glm::vec3& position,
    const glm::vec3& color)
{
    PointLightPtr light = std::make_shared<PointLight>(
        position, glm::vec3(0.12f), color, color, 1.0f, 0.04f, 0.01f);
    viewer.addPointLight(light);

    PointLightRenderablePtr marker = std::make_shared<PointLightRenderable>(flatShader, light);
    marker->setLocalTransform(getScaleMatrix(0.09f));
    viewer.addRenderable(marker);
}

void addRainStreaks(Viewer& viewer, const ShaderProgramPtr& flatShader)
{
    const unsigned int streakCount = 16u;
    for (unsigned int i = 0u; i < streakCount; ++i) {
        const float x = -4.8f + 0.64f * float(i);
        const float startY = 5.2f + 0.55f * float(i % 5u);
        const float z = 1.7f + 0.1f * float(i % 4u);
        const float period = 1.4f + 0.12f * float(i % 4u);
        const glm::vec4 color = (i % 3u == 0u)
            ? glm::vec4(0.35f, 0.72f, 1.0f, 1.0f)
            : glm::vec4(0.62f, 0.78f, 0.95f, 1.0f);

        QuadMeshRenderablePtr streak = std::make_shared<QuadMeshRenderable>(
            flatShader,
            glm::vec3(-0.012f, -0.18f, 0.0f),
            glm::vec3(-0.012f, 0.18f, 0.0f),
            glm::vec3(0.012f, 0.18f, 0.0f),
            glm::vec3(0.012f, -0.18f, 0.0f),
            color);
        const glm::quat tilt = glm::angleAxis(-0.08f, glm::vec3(0.0f, 0.0f, 1.0f));

        for (unsigned int k = 0u; k <= 2u; ++k) {
            const float progress = 0.5f * float(k);
            const glm::vec3 position(x, startY - 4.5f * progress, z);
            streak->addGlobalTransformKeyframe(
                GeometricTransformation(position, tilt, glm::vec3(1.0f)),
                period * progress);
        }
        viewer.addRenderable(streak);
    }
}

void addRainParticles(Viewer& viewer, const ShaderProgramPtr& flatShader)
{
    DynamicSystemPtr rain = std::make_shared<DynamicSystem>();
    rain->setSolver(std::make_shared<EulerExplicitSolver>());
    rain->setDt(0.01f);
    rain->setCollisionsDetection(true);
    rain->setRestitution(0.92f);
    rain->addPlaneObstacle(std::make_shared<Plane>(
        glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, floorHeight, 0.0f)));

    DynamicSystemRenderablePtr rainRenderable = std::make_shared<DynamicSystemRenderable>(rain);
    std::vector<ParticlePtr> particles;
    for (unsigned int i = 0u; i < 8u; ++i) {
        const glm::vec3 position(
            -3.8f + 1.05f * float(i),
            2.2f + 0.65f * float(i % 4u),
            1.0f + 0.2f * float(i % 3u));
        ParticlePtr drop = std::make_shared<Particle>(
            position, glm::vec3(0.0f, -1.2f, 0.0f), 1.0f, 0.018f);
        particles.push_back(drop);
        rain->addParticle(drop);
        HierarchicalRenderable::addChild(
            rainRenderable,
            std::make_shared<ParticleRenderable>(flatShader, drop, 6u, 12u));
    }

    rain->addForceField(std::make_shared<ConstantForceField>(
        particles, glm::vec3(0.0f, -2.0f, 0.0f)));
    viewer.addRenderable(rainRenderable);
}

void initializeScene(Viewer& viewer)
{
    viewer.getCamera().setViewMatrix(glm::lookAt(
        glm::vec3(-0.35f, 3.6f, -13.0f),
        glm::vec3(-0.35f, 3.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)));

    ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment.glsl");
    viewer.addShaderProgram(flatShader);

    ShaderProgramPtr textureShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureFragment.glsl");
    viewer.addShaderProgram(textureShader);

    QuadMeshRenderablePtr floor = std::make_shared<QuadMeshRenderable>(
        flatShader,
        glm::vec3(-6.0f, 0.0f, -8.0f),
        glm::vec3(-6.0f, 0.0f, 3.0f),
        glm::vec3(6.0f, 0.0f, 3.0f),
        glm::vec3(6.0f, 0.0f, -8.0f),
        glm::vec4(0.025f, 0.035f, 0.09f, 1.0f));
    floor->setGlobalTransform(getTranslationMatrix(0.0f, floorHeight, 0.0f));
    viewer.addRenderable(floor);

    QuadMeshRenderablePtr backdrop = std::make_shared<QuadMeshRenderable>(
        flatShader,
        glm::vec3(-6.0f, 0.0f, 0.0f),
        glm::vec3(-6.0f, 7.0f, 0.0f),
        glm::vec3(6.0f, 7.0f, 0.0f),
        glm::vec3(6.0f, 0.0f, 0.0f),
        glm::vec4(0.035f, 0.025f, 0.08f, 1.0f));
    backdrop->setGlobalTransform(getTranslationMatrix(0.0f, floorHeight, 2.8f));

    QuadMeshRenderablePtr cyanPanel = std::make_shared<QuadMeshRenderable>(
        flatShader,
        glm::vec3(-5.0f, 0.2f, 0.02f),
        glm::vec3(-5.0f, 6.4f, 0.02f),
        glm::vec3(-4.9f, 6.4f, 0.02f),
        glm::vec3(-4.9f, 0.2f, 0.02f),
        glm::vec4(0.08f, 0.65f, 1.0f, 1.0f));
    QuadMeshRenderablePtr pinkPanel = std::make_shared<QuadMeshRenderable>(
        flatShader,
        glm::vec3(4.9f, 0.2f, 0.02f),
        glm::vec3(4.9f, 6.4f, 0.02f),
        glm::vec3(5.0f, 6.4f, 0.02f),
        glm::vec3(5.0f, 0.2f, 0.02f),
        glm::vec4(1.0f, 0.08f, 0.42f, 1.0f));
    HierarchicalRenderable::addChild(backdrop, cyanPanel);
    HierarchicalRenderable::addChild(backdrop, pinkPanel);
    viewer.addRenderable(backdrop);

    const std::string bobMeshPath = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.obj";
    const std::string bobTexturePath = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.jpg";
    MaterialPtr bobMaterial = Material::Pearl();
    bobMaterial->setAmbient(glm::vec3(1.5f));
    TexturedLightedMeshRenderablePtr bob = std::make_shared<TexturedLightedMeshRenderable>(
        textureShader, bobMeshPath, bobMaterial, bobTexturePath);
    const glm::vec3 bobPosition(1.8f, 0.0f, 0.1f);
    addCharacterMotion(bob, bobPosition, 0.18f, true);
    viewer.addRenderable(bob);

    const std::string ryanMeshPath = SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/ryan.obj";
    const std::string ryanTexturePath =
        SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/Scaniverse_2026_11_30_112047.jpg";
    MaterialPtr ryanMaterial = Material::Pearl();
    ryanMaterial->setAmbient(glm::vec3(1.5f));
    TexturedLightedMeshRenderablePtr ryan = std::make_shared<TexturedLightedMeshRenderable>(
        textureShader, ryanMeshPath, ryanMaterial, ryanTexturePath);
    const glm::vec3 ryanMeshCenter(-0.025321f, 0.542149f, -0.081907f);
    const glm::vec3 ryanBodyCenter(0.0f, 3.21f, 0.24f);
    ryan->setLocalTransform(
        getTranslationMatrix(ryanBodyCenter) *
        getScaleMatrix(13.8f) *
        getTranslationMatrix(-ryanMeshCenter));
    addCharacterMotion(ryan, glm::vec3(-2.2f, 0.0f, 0.15f), -0.18f, false);
    viewer.addRenderable(ryan);

    addPointLight(viewer, flatShader, glm::vec3(-2.5f, 5.3f, -0.4f),
                  glm::vec3(0.18f, 0.55f, 1.0f));
    addPointLight(viewer, flatShader, glm::vec3(2.2f, 5.0f, 0.3f),
                  glm::vec3(1.0f, 0.12f, 0.48f));
    addPointLight(viewer, flatShader, glm::vec3(-0.2f, 4.8f, -3.5f),
                  glm::vec3(0.55f, 0.68f, 1.0f));

    addRainStreaks(viewer, flatShader);
    addRainParticles(viewer, flatShader);

    viewer.startAnimation();
}
}

int main()
{
    Viewer viewer(1280, 720, glm::vec4(0.012f, 0.018f, 0.045f, 1.0f));
    initializeScene(viewer);

    while (viewer.isRunning()) {
        viewer.handleEvent();
        viewer.animate();
        viewer.draw();
        viewer.display();
    }

    return EXIT_SUCCESS;
}
