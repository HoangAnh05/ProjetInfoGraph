#version 400

uniform mat4 projMat, viewMat;
uniform float time;
out float opacity;

vec3 randomPoint(float id)
{
    return fract(sin((id + 1.0) * vec3(0.10321, 0.17381, 0.14197)) * vec3(43758.54, 15270.31, 65219.3));
}

void main()
{
    float id = float(gl_VertexID);
    vec3 seed = randomPoint(id);
    vec3 camera = -vec3(viewMat[3]) * mat3(viewMat);
    vec2 drift = vec2(time * 0.083, time * 0.053) + 0.21 * sin(vec2(0.59, 0.76) * time + id);
    vec2 xz = camera.xz + mod(seed.xz * 70.0 + drift - camera.xz + 35.0, 70.0) - 35.0;
    float y = mod(seed.y * 23.0 - 0.12 * time, 23.0) - 7.7;
    vec4 viewPosition = viewMat * vec4(xz.x, y, xz.y, 1.0);
    float distanceToCamera = length(viewPosition.xyz);
    float fade = smoothstep(1.5, 5.5, distanceToCamera) * (1.0 - smoothstep(22.0, 34.0, distanceToCamera));
    opacity = fade * smoothstep(-7.7, -6.9, y) * (1.0 - smoothstep(14.5, 15.3, y))
        * (0.15 + 0.23 * seed.z);
    gl_PointSize = clamp(27.5 / max(distanceToCamera, 1.0), 1.15, 3.50);
    gl_Position = projMat * viewPosition;
}
