#version 400

uniform mat4 projMat, viewMat;
uniform float time;
uniform float revealStart;
uniform int foregroundCount;
flat out float brightness;
flat out float temperature;
flat out float sparkle;
out vec2 particleCoord;

uint hash(uint value)
{
    value ^= value >> 16u;
    value *= 0x7feb352du;
    value ^= value >> 15u;
    value *= 0x846ca68bu;
    return value ^ (value >> 16u);
}

float variation(uint id)
{
    return float(hash(id) & 0x00ffffffu) / 16777216.0;
}

void main()
{
    uint id = uint(gl_InstanceID) * 7u;
    vec3 seed = vec3(variation(id), variation(id + 1u), variation(id + 2u));
    float size = variation(id + 3u);
    temperature = variation(id + 4u);
    float phase = 6.2831853 * variation(id + 5u);
    float current = time * mix(0.022, 0.095, seed.z);
    bool foreground = gl_InstanceID < foregroundCount;
    vec3 position = foreground
        ? vec3(mix(-8.5, 13.0, seed.x), mix(-1.25, 6.2, seed.y), mix(5.5, 22.0, seed.z))
        : vec3((seed.x - 0.5) * 106.0, mix(-4.5, 37.0, seed.y),
               mix(15.0, 98.0, seed.z * seed.z));
    position += vec3(-0.032 * time + 0.18 * sin(current + phase),
                     0.22 * sin(current + phase * 1.8),
                     0.20 * cos(current + phase));
    float pulse = 0.78 + 0.22 * sin(time * (0.32 + 0.47 * seed.y) + phase);
    if (foregroundCount > 0) {
        // Keep the final scene's foreground drifting gently even after the camera settles.
        float drift = (foreground ? 1.0 : 0.55) * mix(0.65, 1.35, seed.x);
        position += drift * vec3(-0.038 * time,
                                 0.16 * sin(time * 0.48 + phase),
                                 0.12 * cos(time * 0.36 - phase));
        // Two independent rhythms keep the glow from flashing in sync.
        pulse = 0.84 + 0.08 * sin(time * mix(1.0, 2.5, seed.y) + phase)
                     + 0.03 * sin(time * mix(2.8, 4.3, size) - phase);
    }
    vec4 viewPosition = viewMat * vec4(position, 1.0);
    float distanceToCamera = length(viewPosition.xyz);
    float reveal = smoothstep(revealStart, revealStart + 4.0, time);
    sparkle = smoothstep(0.965, 0.998, size);
    brightness = reveal * pulse * mix(0.19, 0.96, size * size) * exp(-0.012 * distanceToCamera);
    float radius = foreground ? mix(0.025, 0.075, size * size)
                              : mix(0.075, 0.23, size * size);
    radius *= 1.0 + 1.35 * sparkle;
    particleCoord = vec2((gl_VertexID & 1) == 0 ? -1.0 : 1.0,
                         (gl_VertexID & 2) == 0 ? -1.0 : 1.0);
    viewPosition.xy += particleCoord * radius;
    gl_Position = projMat * viewPosition;
}
