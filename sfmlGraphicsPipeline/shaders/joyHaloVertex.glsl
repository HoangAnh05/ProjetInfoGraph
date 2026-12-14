#version 400

uniform mat4 projMat, viewMat;
uniform vec3 glowCenter;

out vec2 haloCoord;

void main()
{
    const vec2 corners[4] = vec2[4](vec2(-1, -1), vec2(1, -1), vec2(-1, 1), vec2(1, 1));
    haloCoord = corners[gl_VertexID];
    vec4 center = viewMat * vec4(glowCenter, 1.0);
    center.xy += haloCoord * vec2(3.55, 4.25);

    // Move the quad behind the face along the view rays, preserving its projected footprint.
    center.xyz *= 1.0 + 1.8 / max(-center.z, 1.0);
    gl_Position = projMat * center;
}
