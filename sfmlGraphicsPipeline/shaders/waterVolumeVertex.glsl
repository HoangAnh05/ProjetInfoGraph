#version 400

uniform mat4 projMat, viewMat;
out vec3 worldRay;
flat out vec3 cameraPosition;

void main()
{
    const vec2 corners[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
    vec2 corner = corners[gl_VertexID];
    mat3 cameraToWorld = transpose(mat3(viewMat));
    worldRay = cameraToWorld * vec3(corner.x / projMat[0][0], corner.y / projMat[1][1], -1);
    cameraPosition = -cameraToWorld * viewMat[3].xyz;
    gl_Position = vec4(corner, 1.0, 1.0);
}
