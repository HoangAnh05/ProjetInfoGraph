#version 400

uniform mat4 projMat, viewMat, modelMat;
uniform mat3 NIT;
uniform vec2 elbowRotation;
uniform vec3 armEmission;

in vec3 vPosition;
in vec3 vNormal;
out vec4 surfel_color;

void main()
{
    const vec2 elbow = vec2(-0.16, -2.62);
    float forearmWeight = 1.0 - smoothstep(-3.52, -2.03, vPosition.y);
    mat2 bend = mat2(elbowRotation.x, elbowRotation.y, -elbowRotation.y, elbowRotation.x);

    vec3 articulatedPosition = vPosition;
    articulatedPosition.xy = mix(vPosition.xy, elbow + bend * (vPosition.xy - elbow), forearmWeight);
    vec3 articulatedNormal = vNormal;
    articulatedNormal.xy = mix(vNormal.xy, bend * vNormal.xy, forearmWeight);

    vec4 position = viewMat * modelMat * vec4(articulatedPosition, 1.0);
    vec3 normal = normalize(mat3(viewMat) * NIT * articulatedNormal);
    float diffuse = max(dot(normal, vec3(-0.45, 0.70, 0.55)), 0.0);
    float grazing = 1.0 - max(dot(normal, normalize(-position.xyz)), 0.0);
    float brightness = 0.44 + 0.44 * diffuse + 0.30 * grazing * grazing;
    vec3 color = brightness * vec3(0.012, 0.024, 0.056)
        + armEmission * (0.25 + 0.32 * diffuse + 0.24 * grazing);
    gl_Position = projMat * position;
    surfel_color = vec4(color, 1.0);
}
