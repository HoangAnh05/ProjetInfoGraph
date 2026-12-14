#version 400

uniform mat4 projMat, viewMat, modelMat;
uniform mat3 NIT;
in vec3 vPosition;
in vec3 vNormal;
out vec4 surfel_color;

void main()
{
    vec4 position = viewMat * modelMat * vec4(vPosition, 1.0);
    vec3 normal = normalize(mat3(viewMat) * NIT * vNormal);
    float diffuse = max(dot(normal, vec3(-0.45, 0.70, 0.55)), 0.0);
    float grazing = 1.0 - max(dot(normal, normalize(-position.xyz)), 0.0);
    float brightness = 0.44 + 0.44 * diffuse + 0.30 * grazing * grazing;
    gl_Position = projMat * position;
    surfel_color = vec4(brightness * vec3(0.50, 0.46, 0.48), 1.0);
}
