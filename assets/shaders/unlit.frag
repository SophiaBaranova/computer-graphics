#version 330 core

in vec2 texCoord;

uniform vec3 color;
uniform sampler2D diffuseMap;
uniform bool hasDiffuseMap;

out vec4 fragColor;

void main() {
    vec3 baseColor = color;
    if (hasDiffuseMap) {
        baseColor *= texture(diffuseMap, texCoord).rgb;
    }
    fragColor = vec4(baseColor, 1.0);
}
