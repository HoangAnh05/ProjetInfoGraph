#version 400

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

in vec3 worldRay;
flat in vec3 cameraPosition;
out vec4 outColor;

void main()
{
    vec3 ray = normalize(worldRay);
    float elevation = ray.y;
    float backscatter = smoothstep(0.12, 0.93, dot(ray.xz, vec2(-0.88, 0.47)))
        * (1.0 - 0.79 * smoothstep(0.12, 0.73, abs(ray.y - 0.09)));
    vec3 water = mix(waterColor * vec3(0.7, 0.6, 0.5), waterColor,
                     smoothstep(-0.67, 0.17, elevation)) + backscatter * directionalLight[0].diffuse * 0.045;

    // Light filtered through the moving water surface above the basin.
    float travel = abs(23.0 - cameraPosition.y) / max(elevation, 0.055);
    vec2 surface = cameraPosition.xz + travel * ray.xz;
    float swell = sin(surface.x * 0.137 + surface.y * 0.25 + 0.19 * time);
    float chop = sin(surface.y * 0.44 - surface.x * 0.39 - 0.31 * time + swell * 1.3);
    float crossWave = sin(surface.x * 0.73 + surface.y * 0.51 + 0.36 * time + chop * 1.6);
    float ripple = smoothstep(0.39, 0.99, swell * chop);
    float ridge = smoothstep(0.78, 0.985, 1.0 - abs(chop + 0.29 * crossWave)) * (0.62 + 0.38 * swell);
    float ceiling = smoothstep(0.04, 0.75, elevation) * exp(-0.020 * travel);
    float tiltedLight = max(dot(ray, -directionalLight[0].direction), 0.0);
    float bands = sin(ray.x * 25.2 - ray.z * 7.8 + 0.36 * sin(ray.z * 4.4 + time * 0.12));
    float shaft = smoothstep(0.36, 0.97, tiltedLight) * (0.48 + 0.52 * smoothstep(-0.55, 0.94, bands));
    water += ceiling * 0.46 * directionalLight[0].diffuse * (0.76 + 0.73 * ripple + 0.54 * ridge + 0.65 * shaft);
    water += smoothstep(-0.09, 0.67, elevation) * shaft * 0.42 * directionalLight[0].diffuse;
    outColor = vec4(water, 1.0);
}
