#version 400

flat in float brightness;
flat in float temperature;
flat in float sparkle;
in vec2 particleCoord;
out vec4 fragmentColor;

void main()
{
    vec2 p = particleCoord;
    float radius = length(p);
    if (radius >= 1.0)
        discard;
    float edge = 1.0 - smoothstep(0.58, 1.0, radius);
    float core = exp(-13.0 * radius * radius) * edge;
    float glow = exp(-3.8 * radius * radius) * edge;
    vec2 axis = abs(p);
    float rays = exp(-46.0 * min(axis.x, axis.y)) * (1.0 - max(axis.x, axis.y)) * edge;
    vec3 tint = mix(vec3(0.27, 0.56, 1.0), vec3(0.95, 0.84, 0.68), temperature);
    vec3 light = tint * (0.50 * glow + 0.40 * sparkle * rays)
                 + mix(tint, vec3(1.0), 0.67) * core;
    fragmentColor = vec4(light * brightness, 0.0);
}
