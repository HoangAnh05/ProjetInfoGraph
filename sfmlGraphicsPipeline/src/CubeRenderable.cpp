#include "./../include/CubeRenderable.hpp"
#include "./../include/gl_helper.hpp"
#include "./../include/log.hpp"
#include "./../include/Utils.hpp"
#include <list>
#include <glm/gtc/type_ptr.hpp>
#include <GL/glew.h>

std::list<glm::vec4> colors = {
	glm::vec4(1, 0, 0, 1), // Red
	glm::vec4(0, 1, 0, 1), // Green
	glm::vec4(0, 0, 1, 1), // Blue
	glm::vec4(1, 1, 0, 1), // Yellow
	glm::vec4(1, 0.5, 0, 1), // Orange
	glm::vec4(1, 1, 1, 1)  // White
};

CubeRenderable::CubeRenderable(ShaderProgramPtr shaderProgram)
  : Renderable(shaderProgram), m_vBuffer(0), m_cBuffer(0)
{
	// Build the geometry : make a cube with 6 faces, each face has 2 triangles, each triangle has 3 vertices, so we have 36 vertices in total.
	getUnitCube(m_positions, m_normals, m_tcoords);

for (int i = 0; i < 36; i += 3) {
    glm::vec4 color = *std::next(colors.begin(), i / 3 % 6);

    m_colors.push_back(color);
    m_colors.push_back(color);
    m_colors.push_back(color);
}
	// Set the model matrix to identity
	m_model = glm::mat4(1.0);

	//Create buffers
	glGenBuffers(1, &m_vBuffer); //vertices
	glGenBuffers(1, &m_cBuffer); //colors
	glGenBuffers(1, &m_nBuffer); //normals
	glGenBuffers(1, &m_tBuffer); //texture coordinates


	//Activate buffer and send data to the graphics card
	glBindBuffer(GL_ARRAY_BUFFER, m_vBuffer);
	glBufferData(GL_ARRAY_BUFFER, m_positions.size()*sizeof(glm::vec3), m_positions.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, m_cBuffer);
	glBufferData(GL_ARRAY_BUFFER, m_colors.size()*sizeof(glm::vec4), m_colors.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, m_nBuffer);
	glBufferData(GL_ARRAY_BUFFER, m_normals.size()*sizeof(glm::vec3), m_normals.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, m_tBuffer);
	glBufferData(GL_ARRAY_BUFFER, m_tcoords.size()*sizeof(glm::vec2), m_tcoords.data(), GL_STATIC_DRAW);
}

void CubeRenderable::do_draw()
{
	// Get the identifier ( location ) of the uniform modelMat in the shader program
	int modelLocation = m_shaderProgram->getUniformLocation("modelMat");
	// Send the data corresponding to this identifier on the GPU
	glUniformMatrix4fv( modelLocation , 1, GL_FALSE , glm::value_ptr( m_model ));

	// Get the identifier of the attribute vPosition in the shader program
	int positionLocation = m_shaderProgram->getAttributeLocation("vPosition");
	// Activate the attribute array at this location
	glEnableVertexAttribArray( positionLocation );
	// Bind the position buffer on the GL_ARRAY_BUFFER target
	glBindBuffer( GL_ARRAY_BUFFER , m_vBuffer );
	// Specify the location and the format of the vertex position attribute
	glVertexAttribPointer( positionLocation, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);


	int colorLocation = m_shaderProgram->getAttributeLocation("vColor");
	// Activate the attribute array at this location
	glEnableVertexAttribArray( colorLocation );
	// Bind the color buffer on the GL_ARRAY_BUFFER target
	glBindBuffer( GL_ARRAY_BUFFER , m_cBuffer );
	// Specify the location and the format of the vertex color attribute
	glVertexAttribPointer( colorLocation, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);

	int normalLocation = m_shaderProgram->getAttributeLocation("vNormal");
	// Activate the attribute array at this location
	glEnableVertexAttribArray( normalLocation );
	// Bind the normal buffer on the GL_ARRAY_BUFFER target
	glBindBuffer( GL_ARRAY_BUFFER , m_nBuffer );
	// Specify the location and the format of the vertex normal attribute

	int texCoordLocation = m_shaderProgram->getAttributeLocation("vTexCoord");
	// Activate the attribute array at this location
	glEnableVertexAttribArray( texCoordLocation );
	// Bind the texture coordinate buffer on the GL_ARRAY_BUFFER target
	glBindBuffer( GL_ARRAY_BUFFER , m_tBuffer );
	// Specify the location and the format of the vertex texture coordinate attribute
	glVertexAttribPointer( texCoordLocation, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);



	// Draw the triangles
	glDrawArrays( GL_TRIANGLES, 0, m_positions.size());

	// Release the vertex attribute array
	glDisableVertexAttribArray( positionLocation );
}

CubeRenderable::~CubeRenderable()
{
    glcheck(glDeleteBuffers(1, &m_vBuffer));
    glcheck(glDeleteBuffers(1, &m_cBuffer));
    glcheck(glDeleteBuffers(1, &m_nBuffer));
    glcheck(glDeleteBuffers(1, &m_tBuffer));
}
