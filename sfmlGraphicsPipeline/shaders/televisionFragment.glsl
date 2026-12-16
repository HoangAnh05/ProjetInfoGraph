#version 400

uniform float time;
in vec2 screenUV;
out vec4 fragmentColor;

void main()
{
    vec2 centered = 2.0 * screenUV - 1.0;
    float vignette = 1.0 - 0.56 * dot(centered * vec2(0.78, 0.86), centered * vec2(0.78, 0.86));
    float scanlines = 0.91 + 0.09 * sin(screenUV.y * 272.0);
    float roll = exp(-65.0 * abs(screenUV.y - fract(time * 0.21)));
    float grain = fract(sin(dot(floor(screenUV * vec2(117.0, 67.0)), vec2(12.9898, 78.233))
                           + floor(time * 15.0)) * 43758.55);
    float waves = 0.5 + 0.5 * sin(28.0 * screenUV.x + 5.0 * sin(screenUV.y * 11.0 - time * 1.8));
    float signal = 0.30 + 0.30 * waves + 0.16 * grain + 0.19 * roll;
    fragmentColor = vec4(vec3(0.33, 0.72, 0.95) * signal * vignette * scanlines, 1.0);
}
