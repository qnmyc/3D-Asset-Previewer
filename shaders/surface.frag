#version 460 core
in vec3 worldPosition, worldNormal, worldTangent;
in float tangentSign;
in vec2 uv;
out vec4 result;
layout(binding = 0) uniform sampler2D baseMap;
layout(binding = 1) uniform sampler2D normalMap;
layout(binding = 2) uniform sampler2D metalRoughMap;
layout(binding = 3) uniform sampler2D aoMap;
layout(binding = 4) uniform sampler2D emissiveMap;
layout(binding = 5) uniform sampler2D shadowMap;
uniform vec4 baseColor;
uniform vec3 emissive, cameraPosition, sunDirection, sunColor;
uniform float metallic, roughness;
uniform int hasBase, hasNormal, hasMetalRough, hasAO, hasEmission;
uniform int shadingMode, enableShadow;
uniform mat4 lightVP;
const float PI = 3.14159265359;

// Compare this point's light-space depth against the nearest depth seen by the light.
float visibility(vec3 n) {
    if (enableShadow == 0) return 1.0;
    vec4 clip = lightVP * vec4(worldPosition, 1);
    vec3 q = clip.xyz / clip.w * .5 + .5;
    if (any(lessThan(q, vec3(0))) || any(greaterThan(q, vec3(1)))) return 1.0;
    float bias = max(.0015 * (1.0 - dot(n, sunDirection)), .00025);
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float lit = 0.0;
    // 3x3 PCF: average nine depth comparisons to soften jagged edges.
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
            lit += q.z - bias <= texture(shadowMap, q.xy + vec2(x, y) * texel).r ? 1.0 : 0.0;
    return lit / 9.0;
}

// Metallic/roughness PBR: GGX distribution, Smith visibility, Schlick Fresnel.
vec3 pbr(vec3 n, vec3 v, vec3 l, vec3 base, float metal, float rough) {
    vec3 halfVector = v + l;
    vec3 h = halfVector * inversesqrt(max(dot(halfVector, halfVector), .00001));
    float nv = max(dot(n, v), .0001), nl = max(dot(n, l), 0.0);
    float nh = max(dot(n, h), 0.0), vh = max(dot(v, h), 0.0);
    float a = rough * rough, a2 = a * a;
    float denominator = nh * nh * (a2 - 1.0) + 1.0;
    float distribution = a2 / (PI * denominator * denominator);
    float smith = .5 / max(nl * sqrt(nv * nv * (1.0 - a2) + a2) +
                            nv * sqrt(nl * nl * (1.0 - a2) + a2), .0001);
    vec3 f0 = mix(vec3(.04), base, metal);
    vec3 fresnel = f0 + (1.0 - f0) * pow(clamp(1.0 - vh, 0.0, 1.0), 5.0);
    return ((1.0 - fresnel) * (1.0 - metal) * base / PI + distribution * smith * fresnel) * nl;
}

void main() {
    vec3 base = baseColor.rgb * (hasBase != 0 ? texture(baseMap, uv).rgb : vec3(1));
    vec3 n = normalize(worldNormal);
    if (!gl_FrontFacing) n = -n;
    if (hasNormal != 0) {
        vec3 t = worldTangent - n * dot(n, worldTangent);
        if (dot(t, t) > .00001) {
            t = normalize(t);
            vec3 b = cross(n, t) * tangentSign;
            n = normalize(mat3(t, b, n) * (texture(normalMap, uv).xyz * 2.0 - 1.0));
        }
    }
    // glTF packs roughness in G and metallic in B.
    vec3 mr = hasMetalRough != 0 ? texture(metalRoughMap, uv).rgb : vec3(1);
    float metal = clamp(metallic * mr.b, 0.0, 1.0);
    float rough = clamp(roughness * mr.g, .045, 1.0);
    float ao = hasAO != 0 ? texture(aoMap, uv).r : 1.0;
    vec3 emission = emissive * (hasEmission != 0 ? texture(emissiveMap, uv).rgb : vec3(1));
    vec3 v = normalize(cameraPosition - worldPosition);
    float lit = visibility(n);
    vec3 color;
    if (shadingMode == 0) {
        color = pbr(n, v, sunDirection, base, metal, rough) * sunColor * lit;
    } else {
        // Basic NPR: three diffuse bands and a small, hard-edged highlight.
        float diffuse = max(dot(n, sunDirection), 0.0) * lit;
        float band = diffuse < .25 ? 0.0 : (diffuse < .65 ? .5 : 1.0);
        vec3 shade = mix(vec3(.22, .28, .42), vec3(1), band);
        vec3 h = v + sunDirection;
        h *= inversesqrt(max(dot(h, h), .00001));
        float highlight = step(.95, dot(n, h)) * step(.001, diffuse) * lit;
        color = (base * shade + vec3(.35 * highlight)) * sunColor / PI;
    }
    // Small constant ambient term; authored AO affects this only. No SSAO or IBL.
    color += base * .04 * ao + emission;
    // Fixed display conversion in this shader; no post-processing passes.
    color = max(color, vec3(0));
    color = color / (vec3(1) + color);
    vec3 srgb = mix(12.92 * color, 1.055 * pow(color, vec3(1.0 / 2.4)) - .055,
                    step(vec3(.0031308), color));
    result = vec4(srgb, 1);
}
