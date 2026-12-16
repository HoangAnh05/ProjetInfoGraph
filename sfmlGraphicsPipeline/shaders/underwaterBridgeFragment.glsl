#version 400

struct PointLight
{
    vec3 position;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

const int maxPointLights = 10;
uniform int numberOfPointLight;
uniform PointLight pointLight[maxPointLights];
uniform sampler2D texSampler;
struct DirectionalLight
{
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform DirectionalLight directionalLight[1];
uniform float time;
uniform vec3 waterColor;
uniform vec2 ryanPosition;

in vec2 surfel_texCoord;
in vec3 surfel_position;
in vec3 surfel_normal;
in vec3 cameraPosition;
out vec4 outColor;

void main()
{
    vec3 surface = texture(texSampler, surfel_texCoord).rgb;
    vec3 gray = vec3(dot(surface, vec3(0.22, 0.71, 0.07)));
    vec3 base = mix(gray, surface, 0.36);
    vec3 normal = normalize(surfel_normal);
    vec3 viewDelta = cameraPosition - surfel_position;
    float distanceToCamera = length(viewDelta);
    vec3 viewDir = viewDelta / max(distanceToCamera, 0.001);
    vec3 toSurface = -directionalLight[0].direction;

    float diffuse = max(dot(normal, toSurface), 0.0);
    float reflection = pow(max(dot(normal, normalize(toSurface + viewDir)), 0.0), 17.0);
    vec2 p = surfel_position.xz;
    float wave = sin(dot(p, vec2(3.1, 2.4)) + time * 0.8)
               * sin(dot(p, vec2(-2.2, 4.0)) - time * 0.6);
    float caustic = smoothstep(0.42, 0.99, wave) * max(normal.y, 0.0);
    vec3 light = directionalLight[0].ambient + (diffuse + 0.23 * caustic) * directionalLight[0].diffuse;
    vec3 specular = reflection * 0.57 * directionalLight[0].specular;

    for (int i = 0; i < min(numberOfPointLight, maxPointLights); ++i) {
        PointLight lamp = pointLight[i];
        vec3 delta = lamp.position - surfel_position;
        float distanceToLight = max(length(delta), 0.001);
        vec3 toLight = delta / distanceToLight;
        float attenuation = 1.0 / (lamp.constant + lamp.linear * distanceToLight
            + lamp.quadratic * distanceToLight * distanceToLight);
        light += attenuation * max(dot(normal, toLight), 0.0) * lamp.diffuse;
        float shine = pow(max(dot(normal, normalize(toLight + viewDir)), 0.0), 26.0);
        specular += 0.19 * attenuation * shine * lamp.specular;
    }

    vec2 shadowOffset = (p - ryanPosition - vec2(0.15, 0.23)) / vec2(1.05, 1.42);
    float shadow = max(1.0 - dot(shadowOffset, shadowOffset), 0.0);
    float deckShadow = 0.44 * shadow * shadow * max(normal.y, 0.0)
        * smoothstep(-1.92, -1.66, surfel_position.y);
    vec3 color = (base * light + specular) * (1.0 - deckShadow);
    vec3 ray = -viewDir;
    float backscatter = smoothstep(0.12, 0.93, dot(ray.xz, vec2(-0.88, 0.47)))
        * (1.0 - 0.79 * smoothstep(0.12, 0.73, abs(ray.y - 0.09)));
    vec3 water = mix(waterColor * vec3(0.7, 0.6, 0.5), waterColor,
                     smoothstep(-0.67, 0.17, ray.y)) + backscatter * directionalLight[0].diffuse * 0.045;
    float visibility = exp(-0.023 * max(distanceToCamera - 6.0, 0.0));
    outColor = vec4(mix(water, color, visibility), 1.0);
}
