#version 400

uniform vec3 glowColor;

in vec2 haloCoord;
out vec4 fragmentColor;

void main()
{
    float falloff = max(1.0 - dot(haloCoord, haloCoord), 0.0);
    float softGlow = falloff * falloff;
    float halo = softGlow * (0.56 + 0.54 * softGlow * softGlow);
    fragmentColor = vec4(glowColor * halo, 0.0);
}
