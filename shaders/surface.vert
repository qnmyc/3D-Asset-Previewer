#version 460 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texcoord;
layout(location = 3) in vec4 tangent;
uniform mat4 model, viewProjection;
out vec3 worldPosition, worldNormal, worldTangent;
out float tangentSign;
out vec2 uv;
void main() {
    vec4 p = model * vec4(position, 1);
    worldPosition = p.xyz;
    worldNormal = normalize(transpose(inverse(mat3(model))) * normal);
    worldTangent = normalize(mat3(model) * tangent.xyz);
    tangentSign = tangent.w;
    uv = texcoord;
    gl_Position = viewProjection * p;
}
