#version 400

in float opacity;
out vec4 outColor;

void main()
{
    vec2 p = gl_PointCoord * 2.0 - 1.0;
    float falloff = max(1.0 - dot(p, p), 0.0);
    outColor = vec4(0.56, 0.66, 0.59, opacity * falloff * falloff);
}
