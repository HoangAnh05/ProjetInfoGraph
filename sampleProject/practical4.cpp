#include <ShaderProgram.hpp>
#include <Viewer.hpp>

#include <CylinderMeshRenderable.hpp>
#include <FrameRenderable.hpp>
#include <GeometricTransformation.hpp>
#include <iostream>
#include <iomanip>

void movingTree(Viewer& viewer);
void movingCylinder(Viewer& viewer);

void initialize_scene( Viewer& viewer )
{
    //movingCylinder(viewer);
    movingTree(viewer);
}

int main() 
{
    glm::vec4 background_color(0.7,0.7,0.7,1);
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

void movingCylinder( Viewer& viewer )
{
    //Add shader
    ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(  "../../sfmlGraphicsPipeline/shaders/flatVertex.glsl", 
                                                                    "../../sfmlGraphicsPipeline/shaders/flatFragment.glsl");
    viewer.addShaderProgram( flatShader );

    //Frame
    FrameRenderablePtr frame = std::make_shared<FrameRenderable>(flatShader);
    viewer.addRenderable(frame);

    //Animated cylinder
    auto cylinder = std::make_shared<CylinderMeshRenderable>(flatShader, false);
    cylinder->setGlobalTransform(glm::mat4(1.0));

    cylinder->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0,0,0}, glm::quat(glm::vec3{0, 0, 0}), glm::vec3{1,1,1}), 0.0f);
    cylinder->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{3,0,0}, glm::quat(glm::vec3{0, 0.5f, 0}), glm::vec3{1,1,1}), 4.0f);

    viewer.addRenderable(cylinder);

    viewer.startAnimation();
}

void movingTree( Viewer& viewer )
{
    //Add shader
    ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(  "../../sfmlGraphicsPipeline/shaders/flatVertex.glsl", 
                                                                    "../../sfmlGraphicsPipeline/shaders/flatFragment.glsl");
    viewer.addShaderProgram( flatShader );

    //Frame
    FrameRenderablePtr frame = std::make_shared<FrameRenderable>(flatShader);
    viewer.addRenderable(frame);

    // Tree modeling:
    // The modeling is hierarchical (setLocalTransform, setGlobalTransform)
    // The animation is hierarchical too (addGlobalTransformKeyframe, addLocalTransformKeyframe)

    // Root trunk: attached to the coordinate frame origin (0, 0, 0)
    CylinderMeshRenderablePtr root = std::make_shared<CylinderMeshRenderable>(flatShader, false);
    root->setLocalTransform( GeometricTransformation( glm::vec3{}, glm::quat(), glm::vec3{0.3f, 0.3f, 1.0f} ).toMatrix() );

    // Half spin around the coordinate frame: rotates 180 degrees (pi radians) around the vertical Y-axis
    // Using an intermediate keyframe at pi/2 ensures smooth and unambiguous quaternion interpolation
    root->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0, 0, 0}, glm::angleAxis(0.0f, glm::vec3{0, 1, 0})), 0.0f );
    root->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0, 0, 0}, glm::angleAxis(float(M_PI) * 0.5f, glm::vec3{0, 1, 0})), 2.0f );
    root->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0, 0, 0}, glm::angleAxis(float(M_PI), glm::vec3{0, 1, 0})), 4.0f );

    // 2 child branches attached to root
    CylinderMeshRenderablePtr child1 = std::make_shared<CylinderMeshRenderable>(flatShader, false);
    CylinderMeshRenderablePtr child2 = std::make_shared<CylinderMeshRenderable>(flatShader, false);

    // Child 1 attached at height z = 5.0f on the trunk, tilted outward (+35 degrees)
    child1->setLocalTransform( GeometricTransformation( glm::vec3{}, glm::quat(), glm::vec3{0.2f, 0.2f, 0.7f} ).toMatrix() );
    child1->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0.0f, 0.0f, 5.0f}, glm::angleAxis(glm::radians(30.0f), glm::vec3{1.0f, 0.0f, 0.0f})), 0.0f );
    child1->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0.0f, 0.0f, 5.0f}, glm::angleAxis(glm::radians(100.0f), glm::vec3{1.0f, 0.0f, 0.0f})), 2.0f );
    child1->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0.0f, 0.0f, 5.0f}, glm::angleAxis(glm::radians(30.0f), glm::vec3{1.0f, 0.0f, 0.0f})), 4.0f );

    // Child 2 attached at height z = 5.0f on the trunk, tilted outward (-35 degrees)
    child2->setLocalTransform( GeometricTransformation( glm::vec3{}, glm::quat(), glm::vec3{0.2f, 0.2f, 0.7f} ).toMatrix() );
    child2->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0.0f, 0.0f, 5.0f}, glm::angleAxis(glm::radians(-30.0f), glm::vec3{1.0f, 0.0f, 0.0f})), 0.0f );
    child2->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0.0f, 0.0f, 5.0f}, glm::angleAxis(glm::radians(-100.0f), glm::vec3{1.0f, 0.0f, 0.0f})), 2.0f );
    child2->addGlobalTransformKeyframe( GeometricTransformation(glm::vec3{0.0f, 0.0f, 5.0f}, glm::angleAxis(glm::radians(-30.0f), glm::vec3{1.0f, 0.0f, 0.0f})), 4.0f );

    HierarchicalRenderable::addChild(root, child1);
    HierarchicalRenderable::addChild(root, child2);

    viewer.addRenderable( root );

    viewer.startAnimation();
}