#version 400
in float brightness;
out vec4 fragmentColor;

void main()
{
    vec2 p = gl_PointCoord * 2.0 - 1.0;
    float falloff = max(1.0 - dot(p, p), 0.0);
    fragmentColor = vec4(vec3(1.0, 0.14, 0.52) * brightness * falloff * falloff * 0.21, 0.0);
}
