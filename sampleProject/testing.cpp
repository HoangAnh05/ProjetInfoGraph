#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <CylinderMeshRenderable.hpp>
#include <MeshRenderable.hpp>
#include <FrameRenderable.hpp>
#include <HierarchicalRenderable.hpp>
#include <SphereMeshRenderable.hpp>
#include <lighting/Light.hpp>
#include <lighting/Material.hpp>
#include <texturing/TexturedMeshRenderable.hpp>
#include <texturing/TexturedLightedMeshRenderable.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace {
constexpr bool cylinderIndexed = false;
constexpr unsigned int cylinderSlices = 20u;
constexpr bool cylinderVertexNormals = true;

constexpr float loopDuration = 4.0f;
constexpr unsigned int numKeyframes = 8u;
constexpr unsigned int jellyfishTentacles = 10u;
constexpr unsigned int tentacleJoints = 5u;
constexpr float tentacleSegmentLength = 0.7f;

void addFloatingAnimation(
    const KeyframedHierarchicalRenderablePtr& body,
    const glm::vec3& bodyPosition,
    float baseYaw = 0.0f)
{
    // Bob and tilt over a four-second loop.
    for (unsigned int k = 0u; k <= numKeyframes; ++k) {
        float t = loopDuration * float(k) / float(numKeyframes);
        float phase = 2.0f * float(M_PI) * float(k) / float(numKeyframes);
        glm::vec3 position = bodyPosition + glm::vec3(0.0f, 0.4f * std::sin(phase), 0.15f * std::cos(phase));
        glm::quat tilt = glm::angleAxis(0.08f * std::sin(phase), glm::vec3(0.0f, 0.0f, 1.0f))
                          * glm::angleAxis(0.06f * std::cos(phase), glm::vec3(1.0f, 0.0f, 0.0f));
        glm::quat rotation = glm::angleAxis(baseYaw, glm::vec3(0.0f, 1.0f, 0.0f)) * tilt;
        body->addGlobalTransformKeyframe(GeometricTransformation(position, rotation, glm::vec3(1.0f)), t);
    }
}

void addFloatingTravelAnimation(
    const KeyframedHierarchicalRenderablePtr& body,
    const glm::vec3& startPosition,
    const glm::vec3& destination,
    float travelDuration)
{
    constexpr unsigned int travelKeyframes = 10u;
    for (unsigned int k = 0u; k <= travelKeyframes; ++k) {
        const float progress = float(k) / float(travelKeyframes);
        const float t = travelDuration * progress;
        const float phase = 2.0f * float(M_PI) * t / loopDuration;
        const glm::vec3 position = glm::mix(startPosition, destination, progress)
            + glm::vec3(0.0f, 0.4f * std::sin(phase), 0.15f * std::cos(phase));
        const glm::quat tilt = glm::angleAxis(0.08f * std::sin(phase), glm::vec3(0.0f, 0.0f, 1.0f))
            * glm::angleAxis(0.06f * std::cos(phase), glm::vec3(1.0f, 0.0f, 0.0f));
        body->addGlobalTransformKeyframe(
            GeometricTransformation(position, tilt, glm::vec3(1.0f)), t);
    }
}
} // namespace

void addTentacles(
    const HierarchicalRenderablePtr& parentBody,
    const ShaderProgramPtr& shader,
    const glm::vec3& baseCenter,
    float loopDuration,
    unsigned int numKeyframes,
    unsigned int numTentacles = 4u,
    unsigned int numJoints = tentacleJoints,
    float segmentLength = tentacleSegmentLength,
    float attachRadius = 0.55f,
    bool indexed = false,
    unsigned int slices = 20u,
    bool vertexNormals = true)
{
    const float segmentScaleZ = segmentLength / 5.0f; // unit cylinder has height 5 along +Z
    const glm::quat qDown = glm::angleAxis(float(M_PI) * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));

    for (unsigned int i = 0u; i < numTentacles; ++i) {
        float theta = float(M_PI) * (0.25f + 2.0f * float(i) / float(numTentacles));
        glm::vec3 attachPos(
            baseCenter.x + attachRadius * std::cos(theta),
            baseCenter.y,
            baseCenter.z + attachRadius * std::sin(theta)
        );
        glm::quat qOrient = glm::angleAxis(float(M_PI) * 0.5f - theta, glm::vec3(0.0f, 1.0f, 0.0f)) * qDown;

        HierarchicalRenderablePtr parent = parentBody;
        for (unsigned int j = 0u; j < numJoints; ++j) {
            CylinderMeshRenderablePtr joint = std::make_shared<CylinderMeshRenderable>(shader, indexed, slices, vertexNormals);
            float radius = 0.15f - 0.025f * float(j);
            joint->setLocalTransform(getScaleMatrix(radius, radius, segmentScaleZ));

            glm::vec3 jointPos = (j == 0u) ? attachPos : glm::vec3(0.0f, 0.0f, segmentLength);
            glm::quat baseRot = (j == 0u) ? qOrient : glm::quat();

            // Traveling wave along the joints for a floating jellyfish motion
            float jointLag = 0.55f * float(j) + 0.35f * float(i);
            float outwardBias = (j == 0u) ? -0.25f : 0.05f;
            float amplitude = (j == 0u) ? 0.22f : 0.28f;

            for (unsigned int k = 0u; k <= numKeyframes; ++k) {
                float t = loopDuration * float(k) / float(numKeyframes);
                float wave = 2.0f * float(M_PI) * float(k) / float(numKeyframes) - jointLag;
                float swingX = outwardBias + amplitude * std::sin(wave);
                float swayY = 0.08f * std::cos(wave);
                glm::quat qAnim = baseRot
                                * glm::angleAxis(swingX, glm::vec3(1.0f, 0.0f, 0.0f))
                                * glm::angleAxis(swayY, glm::vec3(0.0f, 1.0f, 0.0f));
                joint->addGlobalTransformKeyframe(GeometricTransformation(jointPos, qAnim, glm::vec3(1.0f)), t);
            }

            HierarchicalRenderable::addChild(parent, joint);
            parent = joint;
        }
    }
}

void addArmTentacle(
    const HierarchicalRenderablePtr& parentBody,
    const ShaderProgramPtr& shader,
    const glm::vec3& baseCenter
    )
{
    const float theta = 0.0f;
    const float attachRadius = 0.85f;
    const float segmentLength = 1.2f;
    const float upperArmRadius = 0.24f;
    const float forearmRadius = 0.19f;

    const glm::vec3 attachPos(
        baseCenter.x + attachRadius * std::cos(theta),
        baseCenter.y,
        baseCenter.z + attachRadius * std::sin(theta)
    );

    // Points cylinder downward (-Y), with local +X facing forward (-Z) and local +Y facing right (+X)
    const glm::quat qDown = glm::angleAxis(float(M_PI) * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::quat upperArmOrientation =
        glm::angleAxis(float(M_PI) * 0.5f - theta, glm::vec3(0.0f, 1.0f, 0.0f)) * qDown;

    CylinderMeshRenderablePtr upperArm =
        std::make_shared<CylinderMeshRenderable>(shader, cylinderIndexed, cylinderSlices, cylinderVertexNormals);
    upperArm->setLocalTransform(getScaleMatrix(upperArmRadius, upperArmRadius, segmentLength / 5.0f));

    CylinderMeshRenderablePtr forearm =
        std::make_shared<CylinderMeshRenderable>(shader, cylinderIndexed, cylinderSlices, cylinderVertexNormals);
    forearm->setLocalTransform(getScaleMatrix(forearmRadius, forearmRadius, segmentLength / 5.0f));
    
    const unsigned int halfFrames = 4u;
    const unsigned int totalFrames = halfFrames * 2u; // 8 frames total (4 up, 4 down)
    const float totalDuration = 1.0f;                 // 0.5s up, 0.5s down
    const float targetAngle = float(M_PI) * 0.5f;     // 90 degrees

    for (unsigned int k = 0u; k <= totalFrames; ++k) {
        const float t = totalDuration * float(k) / float(totalFrames);

        // Goes 0.0 -> 1.0 during the first 4 frames, then 1.0 -> 0.0 during the next 4 frames
        const float progress = (k <= halfFrames)
            ? float(k) / float(halfFrames)
            : float(totalFrames - k) / float(halfFrames);

        const glm::quat upperArmRotation =
            upperArmOrientation * glm::angleAxis(targetAngle * progress, glm::vec3(-1.0f, 0.0f, 0.0f));

        upperArm->addGlobalTransformKeyframe(
            GeometricTransformation(attachPos, upperArmRotation, glm::vec3(1.0f)), t);

        // Full 360-degree spin over the entire loop (0 -> 2*PI)
        const float spinAngle = 2.0f * float(M_PI) * float(k) / float(totalFrames);

        // Use glm::vec3(1.0f, 0.0f, 0.0f) or (0.0f, 1.0f, 0.0f) for a windmill elbow spin,
        // or glm::vec3(0.0f, 0.0f, 1.0f) to twist the forearm around its own axis
        const glm::quat forearmRotation =
            glm::angleAxis(spinAngle, glm::vec3(1.0f, 0.0f, 0.0f));

        forearm->addGlobalTransformKeyframe(
            GeometricTransformation(glm::vec3(0.0f, 0.0f, segmentLength),
                                    forearmRotation,
                                    glm::vec3(1.0f)),
            t);
    }

    upperArm->addGlobalTransformKeyframe(
        GeometricTransformation(attachPos, upperArmOrientation, glm::vec3(1.0f)), 30.0f);
    forearm->addGlobalTransformKeyframe(
        GeometricTransformation(glm::vec3(0.0f, 0.0f, segmentLength),
                                glm::quat(),
                                glm::vec3(1.0f)),
            30.0f);

    HierarchicalRenderable::addChild(parentBody, upperArm);
    HierarchicalRenderable::addChild(upperArm, forearm);
}

void addBobArm(
    const HierarchicalRenderablePtr& parentBody,
    const ShaderProgramPtr& shader,
    const glm::vec3& baseCenter)
{
    constexpr float armScale = 1.5f;
    const float upperArmLength = 0.8f * armScale;
    const float forearmLength = 0.75f * armScale;
    const glm::vec3 attachPos = baseCenter + glm::vec3(0.55f, 0.0f, 0.0f);
    const glm::quat qDown = glm::angleAxis(float(M_PI) * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));

    CylinderMeshRenderablePtr upperArm =
        std::make_shared<CylinderMeshRenderable>(shader, cylinderIndexed, cylinderSlices, cylinderVertexNormals);
    upperArm->setLocalTransform(getScaleMatrix(0.19f * armScale, 0.19f * armScale, upperArmLength / 5.0f));

    CylinderMeshRenderablePtr forearm =
        std::make_shared<CylinderMeshRenderable>(shader, cylinderIndexed, cylinderSlices, cylinderVertexNormals);
    forearm->setLocalTransform(getScaleMatrix(0.15f * armScale, 0.15f * armScale, forearmLength / 5.0f));

    SphereMeshRenderablePtr hand =
        std::make_shared<SphereMeshRenderable>(shader, cylinderIndexed, cylinderSlices, cylinderSlices, cylinderVertexNormals);
    hand->setLocalTransform(getScaleMatrix(0.2f * armScale, 0.16f * armScale, 0.24f * armScale));

    CylinderMeshRenderablePtr indexFinger =
        std::make_shared<CylinderMeshRenderable>(shader, cylinderIndexed, cylinderSlices, cylinderVertexNormals);
    indexFinger->setLocalTransform(getScaleMatrix(0.06f * armScale, 0.06f * armScale, 0.42f * armScale / 5.0f));

    const auto addPose = [&](float time, float upperLift, float forearmFold) {
        const glm::quat upperRotation =
            qDown * glm::angleAxis(-upperLift, glm::vec3(1.0f, 0.0f, 0.0f));
        const glm::quat forearmRotation =
            glm::angleAxis(forearmFold, glm::vec3(1.0f, 0.0f, 0.0f));

        upperArm->addGlobalTransformKeyframe(
            GeometricTransformation(attachPos, upperRotation, glm::vec3(1.0f)), time);
        forearm->addGlobalTransformKeyframe(
            GeometricTransformation(glm::vec3(0.0f, 0.0f, upperArmLength),
                                    forearmRotation, glm::vec3(1.0f)), time);
        hand->addGlobalTransformKeyframe(
            GeometricTransformation(glm::vec3(0.0f, 0.0f, forearmLength),
                                    glm::quat(), glm::vec3(1.0f)), time);
        indexFinger->addGlobalTransformKeyframe(
            GeometricTransformation(glm::vec3(0.0f, 0.0f, 0.12f * armScale),
                                    glm::quat(), glm::vec3(1.0f)), time);
    };

    const float chinUpperLift = 2.4f;
    const float chinForearmFold =   -float(M_PI) + chinUpperLift; ;
    const float pointingUpperLift = float(M_PI) * 0.5f;

    addPose(0.0f, 0.0f, 0.0f);
    addPose(8.5f, 0.0f, 0.0f);
    addPose(10.0f, chinUpperLift, chinForearmFold);
    addPose(16.0f, chinUpperLift, chinForearmFold);
    addPose(18.0f, pointingUpperLift, 0.0f);
    addPose(30.0f, pointingUpperLift, float(M_PI) * 0.2f);
    addPose(31.0f, pointingUpperLift, float(M_PI) * 0.3f);

    HierarchicalRenderable::addChild(parentBody, upperArm);
    HierarchicalRenderable::addChild(upperArm, forearm);
    HierarchicalRenderable::addChild(forearm, hand);
    HierarchicalRenderable::addChild(hand, indexFinger);
}

void initialize_scene( Viewer& viewer )
{
    viewer.getCamera().setViewMatrix(glm::lookAt(
        glm::vec3(0.0f, 0.0f, -7.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f)));

    // Create a shader2 program
	ShaderProgramPtr flatShader2 = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatVertex2.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment2.glsl");

    // Add the shader2 program to the viewer
    viewer.addShaderProgram( flatShader2 );

    // Create a shader program for SexyJoy, the tentacles with be pink
	ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/bobPinkVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/flatFragment2.glsl");

    // Add the shader program to the viewer
    viewer.addShaderProgram( flatShader );


    
    // Create a simple texture shader program
    ShaderProgramPtr simpleTexShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/simpleTextureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/simpleTextureFragment.glsl");
    viewer.addShaderProgram( simpleTexShader );

    ShaderProgramPtr texturedLightShader = std::make_shared<ShaderProgram>(
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureVertex.glsl",
        SFML_GRAPHICS_ASSET_DIR "/shaders/textureFragment.glsl");
    viewer.addShaderProgram(texturedLightShader);

    // Create bob
    const std::string bob_path = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.obj";
    const std::string bob_texture_path = SFML_GRAPHICS_ASSET_DIR "/meshes/sexyjoy/head.jpg";
 
    MaterialPtr bobMaterial = Material::Pearl();
    bobMaterial->setAmbient(glm::vec3(2.0f));
    TexturedLightedMeshRenderablePtr bob = std::make_shared<TexturedLightedMeshRenderable>(
        texturedLightShader, bob_path, bobMaterial, bob_texture_path);
    const glm::vec3 bobPosition(5.0f, 2.0f, 10.0f);
    bob->setGlobalTransform(getTranslationMatrix(bobPosition));
    //change the rotation of bob 
    addFloatingAnimation(bob, bobPosition, -float(M_PI) * 0.5f);


    //Red light for sexyjoy
    const glm::vec3 bobLightColor(1.0f, 0.2f, 0.55f);
    PointLightPtr bobLight = std::make_shared<PointLight>(
        glm::vec3(5.0f, 2.0f, 0.0f), glm::vec3(0.35f), bobLightColor, bobLightColor,
        1.0f, 0.08f, 0.02f);
    addFloatingAnimation(bobLight, bobPosition);
    viewer.addPointLight(bobLight);

    const glm::vec3 bobTentacleBase(-0.36f, 1.35f, 0.24f);
    addTentacles(bob, flatShader, bobTentacleBase, loopDuration, numKeyframes, jellyfishTentacles);
    addBobArm(bob, flatShader, bobTentacleBase);

    viewer.addRenderable(bob);

    // Use a lighting shader so SexyJoy's point light illuminates Ryan.
    const std::string ryan_path = SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/ryan.obj";
    const std::string ryan_texture_path = SFML_GRAPHICS_ASSET_DIR "/meshes/ryan/Scaniverse_2026_11_30_112047.jpg";
    MaterialPtr ryanMaterial = Material::Pearl();
    ryanMaterial->setAmbient(glm::vec3(0.5f));
    TexturedLightedMeshRenderablePtr ryan = std::make_shared<TexturedLightedMeshRenderable>(
        texturedLightShader, ryan_path, ryanMaterial, ryan_texture_path);


    // Normalize Ryan's mesh in local space so the animated tentacles stay at scene scale.
    const float ryanScale = 10.0f;
    const glm::vec3 ryanMeshCenter(-0.025321f, 0.542149f, -0.081907f);
    const glm::vec3 ryanBodyCenter(0.0f, 3.21f, 0.24f);
    ryan->setLocalTransform(getTranslationMatrix(ryanBodyCenter) *
                            getScaleMatrix(ryanScale) *
                            getTranslationMatrix(-ryanMeshCenter));
    const glm::vec3 ryanPosition(-1.0f, 0.0f, 0.0f);
    ryan->setGlobalTransform(getTranslationMatrix(ryanPosition));
    const glm::vec3 ryanDestination(0.0f, 0.0f, 10.0f);
    addFloatingTravelAnimation(ryan, ryanPosition, ryanDestination, 5.0f);
    const glm::quat ryanTurn = glm::angleAxis(float(M_PI) * 0.5f, glm::vec3(0.0f, 1.0f, 0.0f));
    const GeometricTransformation ryanDestinationPose(
        ryanDestination, ryanTurn, glm::vec3(1.0f));
    ryan->addGlobalTransformKeyframe(
        ryanDestinationPose, 7.0f);
    ryan->addGlobalTransformKeyframe(
        ryanDestinationPose, 30.0f);
    ryan->addGlobalTransformKeyframe(
        ryanDestinationPose, 31.0f);
    const glm::vec3 ryanTentacleBase(0.01f, 1.77f, 0.58f);
    addTentacles(ryan, flatShader2, ryanTentacleBase, loopDuration, numKeyframes,
                 jellyfishTentacles, tentacleJoints, tentacleSegmentLength, 0.78f);
    addArmTentacle(ryan, flatShader2, ryanTentacleBase);
    viewer.addRenderable(ryan);


    const glm::vec3 blueLightColor(0.0f, 0.0f, 1.0f);
    PointLightPtr blueLight = std::make_shared<PointLight>(
        glm::vec3(0.0f, 2.0f, 3.0f), glm::vec3(0.35f), blueLightColor, blueLightColor,
        1.0f, 0.08f, 0.02f);
    addFloatingAnimation(blueLight, ryanPosition);
    viewer.addPointLight(blueLight);

    viewer.startAnimation();
}

int main() 
{
    glm::vec4 background_color(0.012f, 0.018f, 0.045f, 1.0f);
	Viewer viewer(1280,720, background_color);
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