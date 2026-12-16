#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 uvScale;
uniform vec2 uvOffset;

out vec2 texCoord;

void main() {
    texCoord = aTexCoord * uvScale + uvOffset;
    gl_Position = projection * view * model * vec4(aPosition, 1.0);
}
