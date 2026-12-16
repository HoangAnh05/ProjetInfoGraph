#version 400

uniform mat4 projMat, viewMat, modelMat;
in vec3 vPosition;
out vec4 surfel_color;

void main()
{
    gl_Position = projMat * viewMat * modelMat * vec4(vPosition, 1.0);
    surfel_color = vec4(1.0, 0.35, 0.65, 1.0);
}