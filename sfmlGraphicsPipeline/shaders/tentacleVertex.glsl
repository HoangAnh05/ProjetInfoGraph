#version 400

uniform mat4 projMat, modelViewMat;

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;

out vec3 tubeNormal;
out vec3 viewPosition;

void main()
{
    vec4 position = modelViewMat * vec4(vPosition, 1.0);
    viewPosition = position.xyz;
    tubeNormal = mat3(modelViewMat) * vNormal;
    gl_Position = projMat * position;
}
