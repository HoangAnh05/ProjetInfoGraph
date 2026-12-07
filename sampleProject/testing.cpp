#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <CylinderMeshRenderable.hpp>
#include <MeshRenderable.hpp>
#include <FrameRenderable.hpp>
#include <HierarchicalRenderable.hpp>
#include <texturing/TexturedMeshRenderable.hpp>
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

void addFloatingAnimation(const KeyframedHierarchicalRenderablePtr& body, const glm::vec3& bodyPosition)
{
    // Bob and tilt over a four-second loop.
    for (unsigned int k = 0u; k <= numKeyframes; ++k) {
        float t = loopDuration * float(k) / float(numKeyframes);
        float phase = 2.0f * float(M_PI) * float(k) / float(numKeyframes);
        glm::vec3 position = bodyPosition + glm::vec3(0.0f, 0.4f * std::sin(phase), 0.15f * std::cos(phase));
        glm::quat tilt = glm::angleAxis(0.08f * std::sin(phase), glm::vec3(0.0f, 0.0f, 1.0f))
                          * glm::angleAxis(0.06f * std::cos(phase), glm::vec3(1.0f, 0.0f, 0.0f));
        body->addGlobalTransformKeyframe(GeometricTransformation(position, tilt, glm::vec3(1.0f)), t);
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

void initialize_scene( Viewer& viewer )
{
    viewer.getCamera().setViewMatrix(glm::lookAt(
        glm::vec3(0.0f, 0.0f, -7.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f)));

    // Create a shader2 program
	ShaderProgramPtr flatShader2 = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/flatVertex2.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment2.glsl");

    // Add the shader2 program to the viewer
    viewer.addShaderProgram( flatShader2 );

    // Create a shader program
	ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/flatVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment.glsl");

    // Add the shader program to the viewer
    viewer.addShaderProgram( flatShader );

	// Create a cylinder
    // See CylinderMeshRenderable.cpp 
    CylinderMeshRenderablePtr cylinder = std::make_shared<CylinderMeshRenderable>(flatShader2, cylinderIndexed, cylinderSlices, cylinderVertexNormals);

    // Add the cylinder to the viewer
    viewer.addRenderable(cylinder);
    
    // Create suzanne
    const std::string suzanne_path = "../../sfmlGraphicsPipeline/meshes/suzanne.obj";
    MeshRenderablePtr suzanne = std::make_shared<MeshRenderable>(flatShader2, suzanne_path);
    suzanne->setGlobalTransform(getTranslationMatrix(-5, 10, 0));
    addFloatingAnimation(suzanne, glm::vec3(-5.0f, 0.0f, 0.0f));
    addTentacles(suzanne, flatShader2, glm::vec3(0.0f, -0.75f, 0.0f), loopDuration, numKeyframes);
    // Add suzanne to the viewer
    viewer.addRenderable(suzanne);

    // Create cat
    const std::string cat_path = "../../sfmlGraphicsPipeline/meshes/cat.obj";
    MeshRenderablePtr cat = std::make_shared<MeshRenderable>(flatShader2, cat_path);
    //cat->setGlobalTransform(getTranslationMatrix(0.0f,0.0f,5.0f)*getRotationMatrix(glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
    cat->setGlobalTransform(glm::mat4(1.0));

    cat->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0,0,5}, glm::quat(glm::vec3{1.57f, 0, 0}), glm::vec3{1,1,1}), 0.0f);
    cat->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0,0,5}, glm::quat(glm::vec3{1.57f, 0, 6.28f/3.0f}), glm::vec3{1,1,1}), 1.33f);
    cat->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0,0,5}, glm::quat(glm::vec3{1.57f, 0, 6.28f/1.5f}), glm::vec3{1,1,1}), 2.66f);
    cat->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0,0,5}, glm::quat(glm::vec3{1.57f, 0, 6.28f}), glm::vec3{1,1,1}), 4.0f);

    

    // Add cat to the viewer
    viewer.addRenderable(cat);

    
    // Create a simple texture shader program
    ShaderProgramPtr simpleTexShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/simpleTextureVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/simpleTextureFragment.glsl");
    viewer.addShaderProgram( simpleTexShader );

    // Create bob
    const std::string bob_path = "../../sfmlGraphicsPipeline/meshes/sexyjoy/head.obj";
    TexturedMeshRenderablePtr bob = std::make_shared<TexturedMeshRenderable>(simpleTexShader, bob_path);
    const glm::vec3 bobPosition(5.0f, 0.0f, 0.0f);
    bob->setGlobalTransform(getTranslationMatrix(bobPosition));
    addFloatingAnimation(bob, bobPosition);
    addTentacles(bob, flatShader2, glm::vec3(-0.36f, 1.35f, 0.24f), loopDuration, numKeyframes, jellyfishTentacles);

    viewer.addRenderable(bob);

    // Create Ryan using the same texture shader as Bob.
    const std::string ryan_path = "../../sfmlGraphicsPipeline/meshes/ryan/ryan.obj";
    TexturedMeshRenderablePtr ryan = std::make_shared<TexturedMeshRenderable>(simpleTexShader, ryan_path);

    // Normalize Ryan's mesh in local space so the animated tentacles stay at scene scale.
    const float ryanScale = 13.8f;
    const glm::vec3 ryanMeshCenter(-0.025321f, 0.542149f, -0.081907f);
    const glm::vec3 ryanBodyCenter(0.0f, 3.21f, 0.24f);
    ryan->setLocalTransform(getTranslationMatrix(ryanBodyCenter) *
                            getScaleMatrix(ryanScale) *
                            getTranslationMatrix(-ryanMeshCenter));
    const glm::vec3 ryanPosition(-1.0f, 0.0f, 0.0f);
    ryan->setGlobalTransform(getTranslationMatrix(ryanPosition));
    addFloatingAnimation(ryan, ryanPosition);
    addTentacles(ryan, flatShader2, glm::vec3(0.01f, 1.77f, 0.58f), loopDuration, numKeyframes,
                 jellyfishTentacles, tentacleJoints, tentacleSegmentLength, 0.78f);
    viewer.addRenderable(ryan);

    viewer.startAnimation();
}

int main() 
{
    glm::vec4 background_color(0.8,0.8,0.8,1);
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