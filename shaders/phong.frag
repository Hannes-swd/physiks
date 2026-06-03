#version 450 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in vec4 FragPosLightSpace;

uniform vec3  lightDir;
uniform vec3  lightColor;
uniform vec3  viewPos;
uniform vec3  objectColor;
uniform float ambientStrength;
uniform bool  selected;
uniform sampler2D shadowMap;

out vec4 FragColor;

float shadowCalc(vec4 fragPosLS) {
    vec3 proj = fragPosLS.xyz / fragPosLS.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0) return 0.0;

    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcf = texture(shadowMap, proj.xy + vec2(x, y) * texelSize).r;
            shadow += proj.z - 0.003 > pcf ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

void main() {
    vec3 norm     = normalize(Normal);
    vec3 lightN   = normalize(-lightDir);
    vec3 viewDir  = normalize(viewPos - FragPos);

    vec3 ambient  = ambientStrength * lightColor * objectColor;

    float diff    = max(dot(norm, lightN), 0.0);
    vec3 diffuse  = diff * lightColor * objectColor;

    vec3 halfVec  = normalize(lightN + viewDir);
    float spec    = pow(max(dot(norm, halfVec), 0.0), 64.0);
    vec3 specular = 0.25 * spec * lightColor;

    float shadow  = shadowCalc(FragPosLightSpace);
    vec3 result   = ambient + (1.0 - shadow) * (diffuse + specular);

    if (selected)
        result = mix(result, vec3(1.0, 0.65, 0.0), 0.35);

    FragColor = vec4(result, 1.0);
}
