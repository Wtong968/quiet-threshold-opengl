#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in float material;
uniform mat4 view;
uniform mat4 projection;
out vec3 worldPos;
out vec3 N;
flat out int kind;
void main() {
    worldPos = position;
    N = normal;
    kind = int(material + 0.5);
    gl_Position = projection * view * vec4(position, 1.0);
}
