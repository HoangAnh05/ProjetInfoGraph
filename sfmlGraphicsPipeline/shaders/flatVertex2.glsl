#version 400

uniform mat4 projMat, viewMat, modelMat;

in vec3 vPosition;

in vec3 vNormal;
out vec4 surfel_color;

void main()
{
    gl_Position = projMat*viewMat*modelMat*vec4(vPosition, 1.0f);
    surfel_color = vec4(vNormal, 1.0f) * 0.5 + 0.5;
}
