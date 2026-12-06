#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 vertexColor;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 eyeNormal;
out vec3 eyePosition;
out vec2 textureUV;
out vec4 color;
void main() {
    vec4 eye = view * model * vec4(position, 1.0);
    eyePosition = eye.xyz;
    eyeNormal = normalize(mat3(transpose(inverse(view * model))) * normal);
    textureUV = uv;
    color = vertexColor;
    gl_Position = projection * eye;
}
