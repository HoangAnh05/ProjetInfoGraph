#version 400

uniform vec3 lampColor;
in vec2 shaftCoord;
out vec4 outColor;

void main()
{
    float depth = shaftCoord.y;
    float radius = mix(0.35, 0.98, depth);
    float core = max(1.0 - abs(shaftCoord.x) / radius, 0.0);
    float fade = smoothstep(0.0, 0.13, depth) * (1.0 - smoothstep(0.23, 1.0, depth));
    outColor = vec4(lampColor * (0.25 * core * core * fade), 0.0);
}
