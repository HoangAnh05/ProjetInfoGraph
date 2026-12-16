#version 400

in float opacity;
out vec4 outColor;

void main()
{
    vec2 p = gl_PointCoord * 2.0 - 1.0;
    float falloff = max(1.0 - dot(p, p), 0.0);
    outColor = vec4(0.08, 0.14, 0.28, 0.45 * opacity * falloff * falloff);
}
