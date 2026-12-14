#version 400

uniform mat4 projMat, viewMat;
uniform vec3 lampLayout;
out vec2 shaftCoord;

void main()
{
    const vec2 corners[4] = vec2[4](vec2(-1, 0), vec2(1, 0), vec2(-1, 1), vec2(1, 1));
    float z = lampLayout[gl_InstanceID];
    vec3 top = vec3(0, lampLayout.z, z);
    vec3 bottom = top + vec3(0, -5.65, (z < 0.0 ? 1.0 : -1.0) * 2.45);
    vec3 camera = -vec3(viewMat[3]) * mat3(viewMat);
    vec3 across = cross(bottom - top, camera - mix(top, bottom, 0.5));
    float width = length(across);
    vec3 right = width > 0.001 ? across / width : vec3(1, 0, 0);
    shaftCoord = corners[gl_VertexID];
    vec3 position = mix(top, bottom, shaftCoord.y) + 2.34 * shaftCoord.x * right;
    gl_Position = projMat * viewMat * vec4(position, 1.0);
}
