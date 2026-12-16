#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 model;
// transpose(inverse(model)): keeps normals perpendicular to surfaces under non-uniform scale
uniform mat3 normalMatrix;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 uvScale;
uniform vec2 uvOffset;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 texCoord;

void main() {
    vec4 world = model * vec4(aPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal = normalMatrix * aNormal;
    texCoord = aTexCoord * uvScale + uvOffset;
    gl_Position = projection * view * world;
}
