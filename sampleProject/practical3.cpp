#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <FrameRenderable.hpp>
#include <HierarchicalRenderable.hpp>
#include <CylinderMeshRenderable.hpp>
#include <MeshRenderable.hpp>
#include <SphereMeshRenderable.hpp>

void initialize_scene( Viewer& viewer )
{
	ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/flatVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment.glsl");

	viewer.addShaderProgram(flatShader);
	
	//Frame
	FrameRenderablePtr frame = std::make_shared<FrameRenderable>(flatShader);
	viewer.addRenderable(frame);

	// TODO: Add an hierarchical structure of 3D objects.
	// create programs ( you can use the same program for both the child and parent )
	ShaderProgramPtr parentProg = std::make_shared < ShaderProgram >("../../sfmlGraphicsPipeline/shaders/flatVertex2.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment2.glsl"); 
	ShaderProgramPtr childProg = std::make_shared < ShaderProgram >("../../sfmlGraphicsPipeline/shaders/flatVertex2.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment2.glsl") ;
	viewer.addShaderProgram ( parentProg ) ;
	viewer.addShaderProgram ( childProg ) ;

	// Create renderables
	bool indexed = false; // indexed version already implemented
    unsigned int slices = 20u; // number of slices
    bool vertex_normals = true; // use vertex normals ? else triangle normals
	std::shared_ptr<CylinderMeshRenderable> root   = std::make_shared<CylinderMeshRenderable>(parentProg, indexed, slices, vertex_normals);
	std::shared_ptr<CylinderMeshRenderable> child1 = std::make_shared<CylinderMeshRenderable>(childProg, indexed, slices, vertex_normals);
	std::shared_ptr<CylinderMeshRenderable> child2 = std::make_shared<CylinderMeshRenderable>(childProg, indexed, slices, vertex_normals);
	std::shared_ptr<CylinderMeshRenderable> child3 = std::make_shared<CylinderMeshRenderable>(childProg, indexed, slices, vertex_normals);
	std::shared_ptr<CylinderMeshRenderable> child4 = std::make_shared<CylinderMeshRenderable>(childProg, indexed, slices, vertex_normals);
	std::shared_ptr<CylinderMeshRenderable> child5 = std::make_shared<CylinderMeshRenderable>(childProg, indexed, slices, vertex_normals);
	std::shared_ptr<CylinderMeshRenderable> child6 = std::make_shared<CylinderMeshRenderable>(childProg, indexed, slices, vertex_normals);

	// For each element of the hierarchy,
	// Set local transform and global transform

	//root
	glm::mat4 rootGlobalTransform = glm::mat4(1.0f);
	root->setGlobalTransform(rootGlobalTransform);

	glm::mat4 rootLocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.5f, 0.5f, 1.0f));
	root->setLocalTransform(rootLocalTransform);

	//child1
	glm::mat4 child1GlobalTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f))
	                                * glm::rotate(glm::mat4(1.0f), glm::radians(35.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	child1->setGlobalTransform(child1GlobalTransform);

	glm::mat4 child1LocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.35f, 0.35f, 0.7f));
	child1->setLocalTransform(child1LocalTransform);

	//child2
	glm::mat4 child2GlobalTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f))
	                                * glm::rotate(glm::mat4(1.0f), glm::radians(-35.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	child2->setGlobalTransform(child2GlobalTransform);

	glm::mat4 child2LocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.35f, 0.35f, 0.7f));
	child2->setLocalTransform(child2LocalTransform);

	//child3 (child of child1)
	glm::mat4 child3GlobalTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 3.5f))
	                                * glm::rotate(glm::mat4(1.0f), glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	child3->setGlobalTransform(child3GlobalTransform);

	glm::mat4 child3LocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.2f, 0.2f, 0.5f));
	child3->setLocalTransform(child3LocalTransform);

	//child4 (child of child1)
	glm::mat4 child4GlobalTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 3.5f))
	                                * glm::rotate(glm::mat4(1.0f), glm::radians(-30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	child4->setGlobalTransform(child4GlobalTransform);

	glm::mat4 child4LocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.2f, 0.2f, 0.5f));
	child4->setLocalTransform(child4LocalTransform);

	//child5 (child of child2)
	glm::mat4 child5GlobalTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 3.5f))
	                                * glm::rotate(glm::mat4(1.0f), glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	child5->setGlobalTransform(child5GlobalTransform);

	glm::mat4 child5LocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.2f, 0.2f, 0.5f));
	child5->setLocalTransform(child5LocalTransform);

	//child6 (child of child2)
	glm::mat4 child6GlobalTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 3.5f))
	                                * glm::rotate(glm::mat4(1.0f), glm::radians(-30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	child6->setGlobalTransform(child6GlobalTransform);

	glm::mat4 child6LocalTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.2f, 0.2f, 0.5f));
	child6->setLocalTransform(child6LocalTransform);

	// Define parent / children relationships
	HierarchicalRenderable::addChild(root, child1);
	HierarchicalRenderable::addChild(root, child2);
	HierarchicalRenderable::addChild(child1, child3);
	HierarchicalRenderable::addChild(child1, child4);
	HierarchicalRenderable::addChild(child2, child5);
	HierarchicalRenderable::addChild(child2, child6);
	// Add the root of the hierarchy to the viewer
	viewer.addRenderable(root);
}

int main() 
{
	Viewer viewer(1280,720);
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
