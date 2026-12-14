#version 460 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
uniform mat4 model, viewProjection;
uniform vec2 viewport;
const float widthPixels = 2.0;

void main() {
    vec4 clip = viewProjection * model * vec4(position, 1);
    vec3 n = transpose(inverse(mat3(model))) * normal;
    vec4 dir = viewProjection * vec4(n, 0);
    // Project the normal into pixel space before normalizing it.
    vec2 axis = (dir.xy * clip.w - clip.xy * dir.w) * viewport;
    clip.xy += axis / max(length(axis), 1e-6) * (2.0 * widthPixels / viewport) * clip.w;
    gl_Position = clip;
}
