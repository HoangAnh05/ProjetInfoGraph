#include <Viewer.hpp>
#include <glm/glm.hpp>

#define SCR_WIDTH 1024
#define SCR_HEIGHT 768
# include "./../sfmlGraphicsPipeline/include/ShaderProgram.hpp"
# include "./../sfmlGraphicsPipeline/include/FrameRenderable.hpp"
# include "./../sfmlGraphicsPipeline/include/CubeRenderable.hpp"
# include "./../sfmlGraphicsPipeline/include/IndexedCubeRenderable.hpp"


int main( int argc, char* argv[] )
{
	// Stage 1: Create the window and its OpenGL context
    glm::vec4 background_color = glm::vec4(0.8,0.8,0.8,1.0);
	Viewer viewer(SCR_WIDTH, SCR_HEIGHT, background_color);

	// Stage 2: Load resources like shaders, meshes... and make them part of the virtual scene
	// ...

	std::string vShader = "./../../sfmlGraphicsPipeline/shaders/defaultVertex.glsl";
	// Path to the fragment shader glsl code
	std::string fShader = "./../../sfmlGraphicsPipeline/shaders/defaultFragment.glsl";
	// Compile and link the shaders into a program
	ShaderProgramPtr defaultShader = std::make_shared<ShaderProgram>(vShader, fShader);

	std::string vShader1 = "./../../sfmlGraphicsPipeline/shaders/flatVertex.glsl";
	// Path to the fragment shader glsl code
	std::string fShader1 = "./../../sfmlGraphicsPipeline/shaders/flatFragment.glsl";
	// Compile and link the shaders into a program
	ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(vShader1, fShader1);
	// Add the shader program to the Viewer
	viewer.addShaderProgram(defaultShader);
	viewer.addShaderProgram(flatShader);

	// Shader program instantiation
	// ...
	// When instantiating a renderable ,
	// you must specify the shader program used to draw it .
	FrameRenderablePtr frame = std::make_shared<FrameRenderable>(defaultShader);
	viewer.addRenderable(frame);

	// Instantiate a IndexedCubeRenderable while specifying its shader program
	CubeRenderablePtr cube1 = std::make_shared<CubeRenderable>(flatShader);
	// Move the cube 
	cube1->setModelMatrix(glm::translate(glm::mat4(1.0f), glm::vec3(-1.0f, 0.0f, 0.0f)));
	cube1->setModelMatrix(glm::rotate(cube1->getModelMatrix(), glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f)));
	// Add the renderable to the Viewer
	viewer.addRenderable ( cube1 );

	// Instantiate a IndexedCubeRenderable while specifying its shader program
	IndexedCubeRenderablePtr cube2 = std::make_shared<IndexedCubeRenderable>(flatShader);
	// Add the renderable to the Viewer
	cube2->setModelMatrix(glm::translate(glm::mat4(1.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
	cube2->setModelMatrix(glm::scale(cube2->getModelMatrix(), glm::vec3(3.0f, 0.5f, 0.5f)));
	viewer.addRenderable ( cube2 );

	// Stage 3: Our program loop
	while( viewer.isRunning() )
	{

	    viewer.handleEvent(); 	// user interactivity (keyboard/mouse)
	    viewer.draw();		// rasterization (write in framebuffer)
	    viewer.display();		// refresh window
	}
	
	return EXIT_SUCCESS;
}

