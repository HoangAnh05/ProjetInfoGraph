#version 400
uniform mat4 projMat, viewMat;
uniform vec3 shotStart, shotEnd;
uniform float shotProgress;
out float brightness;

void main()
{
    float trail = float(gl_VertexID) / 63.0;
    float head = min(shotProgress, 1.0);
    float along = head - trail * 0.22;
    brightness = smoothstep(0.0, 0.06, along) *
        (1.0 - smoothstep(1.0, 1.24, shotProgress)) * (1.0 - trail);
    vec3 position = mix(shotStart, shotEnd, clamp(along, 0.0, 1.0));
    vec4 viewPosition = viewMat * vec4(position, 1.0);
    gl_PointSize = clamp((120.0 - trail * 70.0) / max(length(viewPosition.xyz), 1.0), 2.0, 14.0);
    gl_Position = projMat * viewPosition;
}
