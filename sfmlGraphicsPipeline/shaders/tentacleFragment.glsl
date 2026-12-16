#version 400

uniform vec3 baseColor;
uniform bool emissive;

in vec3 tubeNormal;
in vec3 viewPosition;
out vec4 fragmentColor;

void main()
{
    vec3 normal = normalize(tubeNormal);
    vec3 toCamera = normalize(-viewPosition);
    const vec3 toLight = vec3(-0.45, 0.70, 0.55);
    float diffuse = max(dot(normal, toLight), 0.0);
    float highlight = pow(max(dot(normal, normalize(toLight + toCamera)), 0.0), 22.0);
    float rim = 1.0 - max(dot(normal, toCamera), 0.0);
    vec3 color = baseColor * (0.24 + 0.53 * diffuse + 0.25 * rim * rim) + 0.35 * baseColor * highlight;
    if (emissive)
        color += baseColor * (0.35 + 0.25 * rim);
    fragmentColor = vec4(color, 1.0);
}
