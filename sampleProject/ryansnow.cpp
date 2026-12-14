#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <CylinderMeshRenderable.hpp>
#include <GeometricTransformation.hpp>
#include <HierarchicalRenderable.hpp>
#include <QuadMeshRenderable.hpp>
#include <Utils.hpp>
#include <dynamics/ConstantForceField.hpp>
#include <dynamics/DynamicSystem.hpp>
#include <dynamics/DynamicSystemRenderable.hpp>
#include <dynamics/EulerExplicitSolver.hpp>
#include <dynamics/Particle.hpp>
#include <dynamics/SpringForceField.hpp>
#include <dynamics/SpringListRenderable.hpp>
#include <lighting/Light.hpp>
#include <lighting/Material.hpp>
#include <texturing/TexturedLightedMeshRenderable.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include <cmath>
#include <cstdlib>
#include <list>
#include <string>

namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float tentacleAnimationDuration = 4.0f;
constexpr unsigned int tentacleCount = 8u;
constexpr unsigned int tentacleJointCount = 5u;
constexpr float tentacleSegmentLength = 0.55f;

class ParticlePositionRenderable : public HierarchicalRenderable
{
public:
    ParticlePositionRenderable(
        const ShaderProgramPtr& shader,
        const ParticlePtr& particle)
        : HierarchicalRenderable(shader), m_particle(particle)
    {}

protected:
    void do_draw() override
    {}

    void do_animate(float) override
    {
        setGlobalTransform(getTranslationMatrix(m_particle->getPosition()));
    }

private:
    ParticlePtr m_particle;
};

void addTentacles(
    const HierarchicalRenderablePtr& ryan,
    const ShaderProgramPtr& shader)
{
    const float segmentScaleZ = tentacleSegmentLength / 5.0f;
    const float attachRadius = 0.72f;
    const glm::vec3 baseCenter(0.0f, -0.25f, 0.12f);
    const glm::quat qDown = glm::angleAxis(pi * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));

    for (unsigned int i = 0u; i < tentacleCount; ++i) {
        const float theta = pi * (0.25f + 2.0f * float(i) / float(tentacleCount));
        const glm::vec3 attachPos(
            baseCenter.x + attachRadius * std::cos(theta),
            baseCenter.y,
            baseCenter.z + attachRadius * std::sin(theta));
        const glm::quat orientation =
            glm::angleAxis(pi * 0.5f - theta, glm::vec3(0.0f, 1.0f, 0.0f)) * qDown;

        HierarchicalRenderablePtr parent = ryan;
        for (unsigned int j = 0u; j < tentacleJointCount; ++j) {
            CylinderMeshRenderablePtr segment =
                std::make_shared<CylinderMeshRenderable>(shader, false, 20u, true);
            const float radius = 0.13f - 0.018f * float(j);
            segment->setLocalTransform(
                getScaleMatrix(radius, radius, segmentScaleZ));

            const glm::vec3 jointPos = j == 0u
                ? attachPos
                : glm::vec3(0.0f, 0.0f, tentacleSegmentLength);
            const glm::quat baseRotation = j == 0u ? orientation : glm::quat();
            const float lag = 0.55f * float(j) + 0.35f * float(i);

            for (unsigned int frame = 0u; frame <= 8u; ++frame) {
                const float time =
                    tentacleAnimationDuration * float(frame) / 8.0f;
                const float wave = 2.0f * pi * float(frame) / 8.0f - lag;
                const glm::quat rotation = baseRotation
                    * glm::angleAxis(
                        (j == 0u ? -0.25f : 0.05f)
                            + (j == 0u ? 0.22f : 0.28f) * std::sin(wave),
                        glm::vec3(1.0f, 0.0f, 0.0f))
                    * glm::angleAxis(
                        0.08f * std::cos(wave),
                        glm::vec3(0.0f, 1.0f, 0.0f));
                segment->addGlobalTransformKeyframe(
                    GeometricTransformation(jointPos, rotation, glm::vec3(1.0f)),
                    time);
            }

            HierarchicalRenderable::addChild(parent, segment);
            parent = segment;
        }
    }
}

void initializeScene(Viewer& viewer)
{
    viewer.getCamera().setViewMatrix(glm::lookAt(
        glm::vec3(0.0f, 4.2f, -15.0f),
        glm::vec3(0.0f, 4.2f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)));

    ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment.glsl");
    viewer.addShaderProgram(flatShader);

    ShaderProgramPtr tentacleShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/bobPinkVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment2.glsl");
    viewer.addShaderProgram(tentacleShader);

    ShaderProgramPtr textureShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureFragment.glsl");
    viewer.addShaderProgram(textureShader);

    ShaderProgramPtr lightShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/phongVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/phongFragment.glsl");
    viewer.addShaderProgram(lightShader);

    viewer.addDirectionalLight(std::make_shared<DirectionalLight>(
        glm::normalize(glm::vec3(-0.25f, -0.8f, -1.0f)),
        glm::vec3(0.18f),
        glm::vec3(0.75f, 0.82f, 1.0f),
        glm::vec3(0.35f, 0.42f, 0.55f)));

    QuadMeshRenderablePtr backdrop = std::make_shared<QuadMeshRenderable>(
        flatShader,
        glm::vec3(-6.0f, 0.0f, 0.0f),
        glm::vec3(-6.0f, 9.0f, 0.0f),
        glm::vec3(6.0f, 9.0f, 0.0f),
        glm::vec3(6.0f, 0.0f, 0.0f),
        glm::vec4(0.045f, 0.075f, 0.14f, 1.0f));
    backdrop->setGlobalTransform(getTranslationMatrix(0.0f, 0.0f, 2.5f));
    viewer.addRenderable(backdrop);

    QuadMeshRenderablePtr floor = std::make_shared<QuadMeshRenderable>(
        flatShader,
        glm::vec3(-6.0f, 0.0f, -4.0f),
        glm::vec3(-6.0f, 0.0f, 4.0f),
        glm::vec3(6.0f, 0.0f, 4.0f),
        glm::vec3(6.0f, 0.0f, -4.0f),
        glm::vec4(0.68f, 0.78f, 0.9f, 1.0f));
    floor->setGlobalTransform(getTranslationMatrix(0.0f, 0.3f, 0.0f));
    viewer.addRenderable(floor);

    DynamicSystemPtr system = std::make_shared<DynamicSystem>();
    system->setSolver(std::make_shared<EulerExplicitSolver>());
    system->setDt(0.005f);
    system->setCollisionsDetection(false);

    const glm::vec3 anchorPosition(0.0f, -0.8f, 0.0f);
    ParticlePtr anchor = std::make_shared<Particle>(
        anchorPosition, glm::vec3(0.0f), 1.0f, 0.08f);
    anchor->setFixed(true);
    ParticlePtr ryanParticle = std::make_shared<Particle>(
        glm::vec3(0.0f, 6.7f, 0.0f),
        glm::vec3(0.0f, -0.5f, 0.0f),
        1.0f,
        0.12f);
    system->addParticle(anchor);
    system->addParticle(ryanParticle);

    std::list<SpringForceFieldPtr> tetherSprings;
    SpringForceFieldPtr tether = std::make_shared<SpringForceField>(
        anchor, ryanParticle, 28.0f, 3.6f, 7.0f);
    tetherSprings.push_back(tether);
    system->addForceField(tether);
    system->addForceField(std::make_shared<ConstantForceField>(
        system->getParticles(), DynamicSystem::gravity));

    DynamicSystemRenderablePtr systemRenderable =
        std::make_shared<DynamicSystemRenderable>(system);
    SpringListRenderablePtr tetherLine =
        std::make_shared<SpringListRenderable>(flatShader, tetherSprings);
    HierarchicalRenderable::addChild(systemRenderable, tetherLine);
    viewer.addRenderable(systemRenderable);

    std::shared_ptr<ParticlePositionRenderable> ryanRoot =
        std::make_shared<ParticlePositionRenderable>(flatShader, ryanParticle);

    const std::string ryanMeshPath =
        SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/ryan.obj";
    const std::string ryanTexturePath =
        SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/Scaniverse_2026_11_30_112047.jpg";
    MaterialPtr ryanMaterial = Material::Pearl();
    ryanMaterial->setAmbient(glm::vec3(1.2f));
    TexturedLightedMeshRenderablePtr ryan =
        std::make_shared<TexturedLightedMeshRenderable>(
            textureShader, ryanMeshPath, ryanMaterial, ryanTexturePath);
    const glm::vec3 meshCenter(-0.025321f, 0.542149f, -0.081907f);
    ryan->setLocalTransform(
        getScaleMatrix(13.8f) * getTranslationMatrix(-meshCenter));
    addTentacles(ryan, tentacleShader);
    HierarchicalRenderable::addChild(ryanRoot, ryan);
    viewer.addRenderable(ryanRoot);

    const float anchorRadius = 0.16f;
    CylinderMeshRenderablePtr anchorMarker =
        std::make_shared<CylinderMeshRenderable>(flatShader, false, 24u, true);
    anchorMarker->setLocalTransform(getScaleMatrix(anchorRadius, anchorRadius, 0.12f));
    anchorMarker->setGlobalTransform(
        getTranslationMatrix(anchorPosition) *
        getRotationMatrix(pi * 0.5f, 1.0f, 0.0f, 0.0f));
    viewer.addRenderable(anchorMarker);

    viewer.startAnimation();
}
}

int main()
{
    Viewer viewer(1280, 720, glm::vec4(0.015f, 0.025f, 0.055f, 1.0f));
    initializeScene(viewer);

    while (viewer.isRunning()) {
        viewer.handleEvent();
        viewer.animate();
        viewer.draw();
        viewer.display();
    }

    return EXIT_SUCCESS;
}
