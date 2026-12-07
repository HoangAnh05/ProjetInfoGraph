#include "./../include/IndexedCubeRenderable.hpp"
#include "./../include/gl_helper.hpp"
#include "./../include/log.hpp"
#include "./../include/Utils.hpp"
#include <list>
#include <glm/gtc/type_ptr.hpp>
#include <GL/glew.h>

static std::list<glm::vec4> colors = {
	glm::vec4(1, 0, 0, 1), // Red
	glm::vec4(0, 1, 0, 1), // Green
	glm::vec4(0, 0, 1, 1), // Blue
	glm::vec4(1, 1, 0, 1), // Yellow
	glm::vec4(1, 0.5, 0, 1), // Orange
	glm::vec4(1, 1, 1, 1)  // White
};

IndexedCubeRenderable::IndexedCubeRenderable(ShaderProgramPtr shaderProgram)
    : Renderable(shaderProgram),
      m_vBuffer(0), m_cBuffer(0),
      m_nBuffer(0), m_tBuffer(0), m_iBuffer(0)
{
    // 8 vertices
    m_positions = {
        {-0.5f, -0.5f, -0.5f}, // 0
        { 0.5f, -0.5f, -0.5f}, // 1
        { 0.5f,  0.5f, -0.5f}, // 2
        {-0.5f,  0.5f, -0.5f}, // 3
        {-0.5f, -0.5f,  0.5f}, // 4
        { 0.5f, -0.5f,  0.5f}, // 5
        { 0.5f,  0.5f,  0.5f}, // 6
        {-0.5f,  0.5f,  0.5f}  // 7
    };

    // 36 indices = 12 triangles
    m_indices = {
        0, 2, 1, 0, 3, 2, // Back
        4, 5, 6, 4, 6, 7, // Front
        0, 4, 7, 0, 7, 3, // Left
        1, 2, 6, 1, 6, 5, // Right
        0, 1, 5, 0, 5, 4, // Bottom
        3, 7, 6, 3, 6, 2  // Top
    };

    // One color per vertex
    for (int i = 0; i < 8; ++i) {
        m_colors.push_back(*std::next(colors.begin(), i % colors.size()));
    }

    m_model = glm::mat4(1.0f);

    glGenBuffers(1, &m_vBuffer);
    glGenBuffers(1, &m_cBuffer);
    glGenBuffers(1, &m_iBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, m_vBuffer);
    glBufferData(GL_ARRAY_BUFFER,
                 m_positions.size() * sizeof(glm::vec3),
                 m_positions.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, m_cBuffer);
    glBufferData(GL_ARRAY_BUFFER,
                 m_colors.size() * sizeof(glm::vec4),
                 m_colors.data(), GL_STATIC_DRAW);

    // Send indices to GPU
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_iBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 m_indices.size() * sizeof(unsigned int),
                 m_indices.data(), GL_STATIC_DRAW);
}

void IndexedCubeRenderable::do_draw()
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
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_iBuffer);

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(m_indices.size()),
        GL_UNSIGNED_INT,
        nullptr
    );

    glDisableVertexAttribArray(positionLocation);
    glDisableVertexAttribArray(colorLocation);
    glDisableVertexAttribArray(normalLocation);
    glDisableVertexAttribArray(texCoordLocation);
}

IndexedCubeRenderable::~IndexedCubeRenderable()
{
    glcheck(glDeleteBuffers(1, &m_vBuffer));
    glcheck(glDeleteBuffers(1, &m_cBuffer));
    glcheck(glDeleteBuffers(1, &m_nBuffer));
    glcheck(glDeleteBuffers(1, &m_tBuffer));
    glcheck(glDeleteBuffers(1, &m_iBuffer));

}