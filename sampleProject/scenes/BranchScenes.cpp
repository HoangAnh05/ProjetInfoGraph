#include "BranchScenes.hpp"
#include "SwimmingTentacles.hpp"
#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <GeometricTransformation.hpp>
#include <HierarchicalRenderable.hpp>
#include <QuadMeshRenderable.hpp>
#include <Utils.hpp>
#include <lighting/Light.hpp>
#include <lighting/Material.hpp>
#include <lighting/LightedMeshRenderable.hpp>
#include <texturing/TexturedLightedMeshRenderable.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include <cmath>
#include <string>

namespace {
constexpr float animationDuration = 4.0f;
constexpr float floorHeight = -1.65f;
constexpr float approachStartTime = 1.0f;
constexpr float approachEndTime = 16.0f;
constexpr float approachKeyframeEnd = 19.0f;

constexpr float ryanScale = 0.3f;
constexpr float joyScale = 2.0f;
constexpr float bridgeZ = 10.0f;
struct ApproachPath
{
    glm::vec3 start;
    glm::vec3 end;
    float hoverAmplitude;
};

const ApproachPath ryanPath = {{-1.22f, -0.77f, 4.3f}, {0.72f, -0.77f, 10.45f}, 0.035f};
const ApproachPath joyPath = {{10.55f, -4.95f, 13.0f}, {6.25f, -4.70f, 10.72f}, 0.12f};
const glm::vec3 ryanBodyCenter(0.0f, 3.21f, 0.24f);

void addSeatedMotion(
    const KeyframedHierarchicalRenderablePtr& character, const glm::vec3& position, float scale, float yaw)
{
    // Both characters face the TV. The pose moves gently while they watch.
    for (unsigned int frame = 0u; frame <= 8u; ++frame) {
        const float fraction = float(frame) / 8.0f;
        const float phase = tau * fraction;
        const glm::quat rotation = glm::angleAxis(yaw + 0.035f * std::sin(phase), glm::vec3(0, 1, 0))
            * glm::angleAxis(-0.09f + 0.035f * std::cos(phase), glm::vec3(1, 0, 0));
        character->addGlobalTransformKeyframe(GeometricTransformation(
            position + glm::vec3(0.0f, 0.018f * std::sin(phase), 0.0f),
            rotation, glm::vec3(scale)), animationDuration * fraction);
    }
}

float approachProgress(float time)
{
    return glm::smoothstep(approachStartTime, approachEndTime, time);
}

glm::vec3 getCharacterPosition(const ApproachPath& path, float time)
{
    const float hover = path.hoverAmplitude * std::sin(tau * time / animationDuration);
    return glm::mix(path.start, path.end, approachProgress(time)) + glm::vec3(0.0f, hover, 0.0f);
}

void addApproachMotion(
    const KeyframedHierarchicalRenderablePtr& character,
    const ApproachPath& path,
    const ApproachPath& partnerPath,
    float scale)
{
    const unsigned int frameCount = static_cast<unsigned int>(approachKeyframeEnd * 2.0f);
    for (unsigned int frame = 0u; frame <= frameCount; ++frame) {
        const float time = 0.5f * float(frame);
        const glm::vec3 position = getCharacterPosition(path, time);
        const glm::vec3 toPartner = getCharacterPosition(partnerPath, time) - position;
        const glm::quat rotation = glm::angleAxis(std::atan2(toPartner.x, toPartner.z),
                                                 glm::vec3(0.0f, 1.0f, 0.0f));
        character->addGlobalTransformKeyframe(
            GeometricTransformation(position, rotation, glm::vec3(scale)), time);
    }
}

SpotLightPtr createCharacterSpotlight(
    const ApproachPath& path,
    const glm::vec3& bodyOffset,
    const glm::vec3& color)
{
    const glm::vec3 lightOffset = bodyOffset + glm::vec3(0.0f, 2.0f, -2.0f);
    const glm::vec3 initialPosition = path.start + lightOffset;
    const glm::vec3 initialTarget = path.start + bodyOffset;
    SpotLightPtr spotlight = std::make_shared<SpotLight>(
        initialPosition,
        glm::normalize(initialTarget - initialPosition),
        glm::vec3(0.02f),
        color,
        color,
        1.0f,
        0.08f,
        0.02f,
        std::cos(glm::radians(18.0f)),
        std::cos(glm::radians(32.0f)));

    const unsigned int frameCount = static_cast<unsigned int>(approachKeyframeEnd * 2.0f);
    for (unsigned int frame = 0u; frame <= frameCount; ++frame) {
        const float time = 0.5f * float(frame);
        const glm::vec3 characterPosition = getCharacterPosition(path, time);
        const glm::vec3 lightPosition = characterPosition + lightOffset;
        const glm::vec3 target = characterPosition + bodyOffset;
        spotlight->addGlobalTransformKeyframe(
            lookAtModel(lightPosition, target, Light::base_forward), time);
    }

    return spotlight;
}

struct EncounterCharacters
{
    TexturedLightedMeshRenderablePtr ryan;
    TexturedLightedMeshRenderablePtr joy;
};

EncounterCharacters addEncounterCharacters(Viewer& viewer, TentaclePose pose)
{
    const auto tentacleShader = addTentacleShader(viewer);

    ShaderProgramPtr textureShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureFragment.glsl");
    viewer.addShaderProgram(textureShader);

    const std::string bobMeshPath = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.obj";
    const std::string bobTexturePath = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.jpg";
    MaterialPtr bobMaterial = Material::Pearl();
    bobMaterial->setAmbient(glm::vec3(1.5f));
    TexturedLightedMeshRenderablePtr bob = std::make_shared<TexturedLightedMeshRenderable>(
        textureShader, bobMeshPath, bobMaterial, bobTexturePath);
    const std::string ryanMeshPath = SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/ryan.obj";
    const std::string ryanTexturePath =
        SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/Scaniverse_2026_11_30_112047.jpg";
    MaterialPtr ryanMaterial = Material::Pearl();
    ryanMaterial->setAmbient(glm::vec3(1.5f));
    TexturedLightedMeshRenderablePtr ryan = std::make_shared<TexturedLightedMeshRenderable>(
        textureShader, ryanMeshPath, ryanMaterial, ryanTexturePath);
    const glm::vec3 ryanMeshCenter(-0.025321f, 0.542149f, -0.081907f);
    ryan->setLocalTransform(
        getTranslationMatrix(ryanBodyCenter) *
        getScaleMatrix(10.0f) *
        getTranslationMatrix(-ryanMeshCenter));

    attachSwimmingTentacles(bob, tentacleShader, false, pose);
    attachSwimmingTentacles(ryan, tentacleShader, true, pose);
    viewer.addRenderable(bob);
    viewer.addRenderable(ryan);
    return {ryan, bob};
}

void addEncounterLights(Viewer& viewer)
{
    // Keep the branch's blue and pink character lighting in the new coordinates.
    const auto addLight = [&viewer](const glm::vec3& position, const glm::vec3& color) {
        viewer.addPointLight(std::make_shared<PointLight>(
            position, color * 0.025f, color, color, 1.0f, 0.14f, 0.09f));
    };
    addLight(ryanPath.end + glm::vec3(-1.0f, 2.5f, -0.6f), glm::vec3(0.18f, 0.55f, 1.0f));
    addLight(joyPath.end + glm::vec3(0.0f, 6.4f, -0.25f), glm::vec3(1.0f, 0.12f, 0.48f));
    addLight(glm::vec3(2.4f, 1.6f, bridgeZ - 3.5f), glm::vec3(0.55f, 0.68f, 1.0f));
}
} // namespace

HierarchicalRenderablePtr initializeNeonEncounter(Viewer& viewer)
{
    const auto characters = addEncounterCharacters(viewer, TentaclePose::Seated);
    addSeatedMotion(characters.ryan, glm::vec3(-0.61f, -1.42f, 8.37f), ryanScale, 0.12f);
    addSeatedMotion(characters.joy, glm::vec3(0.72f, -2.04f, 8.53f), 0.42f, -0.18f);

    const auto propShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/phongVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/phongFragment.glsl");
    viewer.addShaderProgram(propShader);

    const auto upholstery = std::make_shared<Material>(
        glm::vec3(0.16f, 0.10f, 0.085f), glm::vec3(0.30f, 0.13f, 0.08f),
        glm::vec3(0.21f, 0.14f, 0.11f), 18.0f);
    const auto couch = std::make_shared<LightedMeshRenderable>(
        propShader, std::string(SFML_GRAPHICS_ASSET_DIR "/meshes/bridge_lounge/couch.obj"), upholstery);
    couch->setGlobalTransform(getTranslationMatrix(0.0f, floorHeight, 8.13f));
    viewer.addRenderable(couch);

    const auto casing = std::make_shared<Material>(
        glm::vec3(0.10f, 0.12f, 0.15f), glm::vec3(0.18f, 0.22f, 0.25f),
        glm::vec3(0.28f, 0.32f, 0.38f), 27.0f);
    const auto television = std::make_shared<LightedMeshRenderable>(
        propShader, std::string(SFML_GRAPHICS_ASSET_DIR "/meshes/bridge_lounge/television.obj"), casing);
    constexpr float televisionZ = 10.36f;
    television->setGlobalTransform(getTranslationMatrix(0.0f, floorHeight, televisionZ));
    viewer.addRenderable(television);

    const auto screenShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/televisionVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/televisionFragment.glsl");
    viewer.addShaderProgram(screenShader);
    const auto screen = std::make_shared<QuadMeshRenderable>(
        screenShader, glm::vec3(-0.42f, 1.04f, -0.204f), glm::vec3(-0.42f, 1.56f, -0.204f),
        glm::vec3(0.42f, 1.56f, -0.204f), glm::vec3(0.42f, 1.04f, -0.204f), glm::vec4(1.0f));
    screen->setGlobalTransform(getTranslationMatrix(0.0f, floorHeight, televisionZ));
    viewer.addRenderable(screen);

    const glm::vec3 tvColor(0.28f, 0.63f, 0.90f);
    viewer.addPointLight(std::make_shared<PointLight>(
        glm::vec3(0.0f, floorHeight + 1.31f, televisionZ - 0.28f),
        tvColor * 0.16f, tvColor * 1.3f, tvColor, 1.0f, 0.26f, 0.16f));
    viewer.addPointLight(std::make_shared<PointLight>(
        glm::vec3(-0.8f, 0.36f, 7.07f), glm::vec3(0.025f, 0.014f, 0.023f),
        glm::vec3(0.60f, 0.27f, 0.18f), glm::vec3(0.17f, 0.08f, 0.06f), 1.0f, 0.3f, 0.1f));
    return characters.ryan;
}

void updateNeonEncounterCamera(Viewer& viewer, float time)
{
    const float progress = glm::smoothstep(0.0f, 14.0f, time);
    const glm::vec3 eye = glm::mix(glm::vec3(-1.32f, 0.85f, 5.85f),
                                  glm::vec3(-2.04f, 0.52f, 7.15f), progress);
    viewer.getCamera().setViewMatrix(glm::lookAt(
        eye, glm::vec3(0.10f, -0.63f, 9.16f), glm::vec3(0.0f, 1.0f, 0.0f)));
}

// Choreography from origin/Anh's shooting.cpp.
HierarchicalRenderablePtr initializeShooting(Viewer& viewer)
{
    const auto characters = addEncounterCharacters(viewer, TentaclePose::Floating);
    addApproachMotion(characters.ryan, ryanPath, joyPath, ryanScale);
    addApproachMotion(characters.joy, joyPath, ryanPath, joyScale);
    addEncounterLights(viewer);
    viewer.addSpotLight(createCharacterSpotlight(
        ryanPath, ryanScale * glm::vec3(0.0f, ryanBodyCenter.y, 0.0f), glm::vec3(0.0f, 0.25f, 0.7f)));
    viewer.addSpotLight(createCharacterSpotlight(
        joyPath, glm::vec3(0.0f, 3.3f * joyScale, 0.0f), glm::vec3(1.0f, 0.16f, 0.42f)));
    return characters.ryan;
}

void updateShootingCamera(Viewer& viewer, float time)
{
    const float progress = approachProgress(time);
    const glm::vec3 eye = glm::mix(glm::vec3(4.05f, 2.45f, -1.35f),
                                  glm::vec3(2.40f, 2.15f, 2.45f), progress);
    const glm::vec3 target = glm::mix(glm::vec3(2.85f, 0.75f, 8.65f),
                                     glm::vec3(3.35f, 1.10f, 10.62f), progress);
    viewer.getCamera().setViewMatrix(glm::lookAt(eye, target, glm::vec3(0.0f, 1.0f, 0.0f)));
}
