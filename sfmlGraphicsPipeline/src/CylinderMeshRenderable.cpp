#include "./../include/CylinderMeshRenderable.hpp"
#include "./../include/gl_helper.hpp"
#include "./../include/log.hpp"
#include "./../include/Utils.hpp"

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GL/glew.h>

CylinderMeshRenderable::~CylinderMeshRenderable()
{}

CylinderMeshRenderable::CylinderMeshRenderable(ShaderProgramPtr shaderProgram, bool indexed, unsigned int slices, bool vertex_normals) :
    MeshRenderable(shaderProgram, indexed)
{
    if (indexed){
        std::vector<glm::uvec3> indices;
        getUnitIndexedCylinder(m_positions, m_normals, indices, 3);
        // getUniIndexedCube fills a std::vector<glm::uvec3> of length n,
        // but m_indices is a std::vector<unsigned int> of length 3n.
        // We need to unpack the values.
        unpack(indices, m_indices);

        // Set random colors per vertex
        m_colors.resize(m_positions.size(), glm::vec4(0));
        for (size_t i=0; i<m_colors.size(); ++i)
            m_colors[i] = randomColor();
        
    }else{
        // Go to Utils.cpp and fill this function
        getUnitCylinder(m_positions, m_normals, m_tcoords, slices, vertex_normals);
        // Set random colors per triangle
        m_colors.resize(m_positions.size(), glm::vec4(0));


        glm::vec4 color1 = randomColor();
        glm::vec4 color2 = randomColor();
        for (size_t i=0; i<m_colors.size(); i+=12){
            
            m_colors[ 0+i] = color1;
            m_colors[ 1+i] = color1;
            m_colors[ 2+i] = color1;
            m_colors[ 3+i] = color2;
            m_colors[ 4+i] = color2;
            m_colors[ 5+i] = color2;
            m_colors[ 6+i] = color2;
            m_colors[ 7+i] = color2;
            m_colors[ 8+i] = color2;
            m_colors[ 9+i] = color1;
            m_colors[10+i] = color1;
            m_colors[11+i] = color1;
        }
    }
    // See MeshRenderable::update_all_buffers
    update_all_buffers();
}