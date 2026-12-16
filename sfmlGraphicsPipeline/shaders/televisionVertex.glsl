#version 400

uniform mat4 projMat, viewMat, modelMat;
in vec3 vPosition;
out vec2 screenUV;

void main()
{
    screenUV = (vPosition.xy - vec2(-0.42, 1.04)) / vec2(0.84, 0.52);
    gl_Position = projMat * viewMat * modelMat * vec4(vPosition, 1.0);
}
