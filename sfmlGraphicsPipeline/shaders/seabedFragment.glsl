#version 400

struct PointLight
{
    vec3 position;
    vec3 diffuse;
    float constant;
    float linear;
    float quadratic;
};

const int maxPointLights = 10;
uniform int numberOfPointLight;
uniform PointLight pointLight[maxPointLights];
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

in vec3 surfel_position;
in vec3 surfel_normal;
in vec4 surfel_color;
in vec3 cameraPosition;
out vec4 outColor;

float grain(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = smoothstep(vec2(0), vec2(1), fract(p));
    vec4 corners = vec4(i.x, i.x + 1.0, i.x, i.x + 1.0)
                 + 31.7 * vec4(i.y, i.y, i.y + 1.0, i.y + 1.0);
    vec4 h = fract(corners * 0.18317);
    h = fract(h * (h + 33.13) * (h + h + 13.78));
    return mix(mix(h.x, h.y, f.x), mix(h.z, h.w, f.x), f.y);
}

void main()
{
    vec3 n = normalize(surfel_normal);
    vec3 delta = surfel_position - cameraPosition;
    float distanceToCamera = length(delta);
    vec3 ray = delta / max(distanceToCamera, 0.01);
    vec2 p = surfel_position.xz + surfel_position.y * vec2(0.39, 0.57);

    float sediment = grain(p * 1.35);
    float grit = grain(p * 8.3) - 0.5;
    float detail = 1.0 - smoothstep(13.0, 37.0, distanceToCamera);
    float mottling = 0.74 + 0.49 * sediment + 0.38 * grit * detail;
    float slope = clamp(n.y, 0.0, 1.0);
    float ripple = sin(p.x * 2.8 + p.y * 1.76 + 3.2 * sediment);
    mottling *= 1.0 + 0.09 * ripple * slope * detail * surfel_color.a;

    vec3 key = -directionalLight[0].direction;
    float diffuse = max(dot(n, key), 0.0);
    float caustic = sin(p.x * 2.51 + p.y * 1.36 + time * 0.37)
                   * sin(p.x * 1.41 - p.y * 2.91 - time * 0.44);
    float refracted = smoothstep(0.39, 0.98, caustic) * detail * slope;
    vec3 light = directionalLight[0].ambient + directionalLight[0].diffuse * (diffuse + refracted * 0.23);
    for (int i = 0; i < min(numberOfPointLight, maxPointLights); ++i) {
        PointLight lamp = pointLight[i];
        vec3 toLamp = lamp.position - surfel_position;
        float distanceSquared = dot(toLamp, toLamp);
        if (distanceSquared < 169.0) {
            float radius = max(sqrt(distanceSquared), 0.01);
            float fade = 1.0 - smoothstep(9.0, 13.0, radius);
            float attenuation = fade / (lamp.constant + lamp.linear * radius + lamp.quadratic * distanceSquared);
            light += lamp.diffuse * attenuation * max(dot(n, toLamp / radius), 0.0);
        }
    }
    vec3 color = surfel_color.rgb * mottling * light;
    float backscatter = smoothstep(0.12, 0.93, dot(ray.xz, vec2(-0.88, 0.47)))
        * (1.0 - 0.79 * smoothstep(0.12, 0.73, abs(ray.y - 0.09)));
    vec3 water = mix(waterColor * vec3(0.7, 0.6, 0.5), waterColor,
                     smoothstep(-0.67, 0.17, ray.y)) + backscatter * directionalLight[0].diffuse * 0.045;
    float visibility = exp(-0.023 * max(distanceToCamera - 6.0, 0.0));
    outColor = vec4(mix(water, color, visibility), 1.0);
}
