#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <CylinderMeshRenderable.hpp>
#include <MeshRenderable.hpp>
#include <FrameRenderable.hpp>
#include <texturing/TexturedMeshRenderable.hpp>

void initialize_scene( Viewer& viewer )
{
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
    bool indexed = false; // indexed version already implemented
    unsigned int slices = 20u; // number of slices
    bool vertex_normals = true; // use vertex normals ? else triangle normals
    // See CylinderMeshRenderable.cpp 
    CylinderMeshRenderablePtr cylinder = std::make_shared<CylinderMeshRenderable>(flatShader2, indexed, slices, vertex_normals);

    // Add the cylinder to the viewer
    viewer.addRenderable(cylinder);
    
    // Create suzanne
    const std::string suzanne_path = "../../sfmlGraphicsPipeline/meshes/suzanne.obj";
    MeshRenderablePtr suzanne = std::make_shared<MeshRenderable>(flatShader2, suzanne_path);
    suzanne->setGlobalTransform(getTranslationMatrix(5,0,0));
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
    viewer.startAnimation();

    
    // Create a simple texture shader program
    ShaderProgramPtr simpleTexShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/simpleTextureVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/simpleTextureFragment.glsl");
    viewer.addShaderProgram( simpleTexShader );

    // Create bob
    const std::string bob_path = "../../sfmlGraphicsPipeline/meshes/sexyjoy/head.obj";
    const std::string bob_tex_path = "../../sfmlGraphicsPipeline/meshes/Scaniverse 2026-11-30 111103/Scaniverse_2026_11_30_111103.jpg";
    TexturedMeshRenderablePtr bob = std::make_shared<TexturedMeshRenderable>(simpleTexShader, bob_path, bob_tex_path);
    bob->setGlobalTransform(getTranslationMatrix(5, 0, 0));

    
    // Add bob to the viewer
    viewer.addRenderable(bob);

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