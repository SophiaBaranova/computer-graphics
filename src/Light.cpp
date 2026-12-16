/**
 * Light — base class of the scene lights, and the directional, point and spot lights.
 * Each light uploads itself into its element of the lit shader's uniform arrays.
 */

#include "Light.h"

#include <cmath>
#include <stdexcept>
#include <string>

Light::Light(const glm::vec3& color, float intensity)
    : lightColor(color), lightIntensity(intensity) {
}

bool Light::isEnabled() const {
    return lightEnabled;
}

void Light::setEnabled(bool enabled) {
    lightEnabled = enabled;
}

glm::vec3 Light::color() const {
    return lightColor;
}

void Light::setColor(const glm::vec3& color) {
    lightColor = color;
}

glm::vec3 Light::radiance() const {
    return lightColor * lightIntensity;
}

DirectionalLight::DirectionalLight(const glm::vec3& direction, const glm::vec3& color, float intensity)
    : Light(color, intensity), lightDirection(glm::normalize(direction)) {
}

// Fills directionalLights[index] in the lit shader.
void DirectionalLight::apply(const Shader& shader, int index) const {
    const std::string prefix = "directionalLights[" + std::to_string(index) + "].";
    shader.setVec3(prefix + "direction", lightDirection);
    shader.setVec3(prefix + "color", radiance());
}

PointLight::PointLight(const glm::vec3& position, const glm::vec3& color, float intensity,
                       const Attenuation& attenuation, const glm::vec3& halfSpan)
    : Light(color, intensity), lightPosition(position), lightHalfSpan(halfSpan), lightAttenuation(attenuation) {
}

// Fills pointLights[index] in the lit shader.
void PointLight::apply(const Shader& shader, int index) const {
    const std::string prefix = "pointLights[" + std::to_string(index) + "].";
    shader.setVec3(prefix + "position", lightPosition);
    shader.setVec3(prefix + "halfSpan", lightHalfSpan);
    shader.setVec3(prefix + "color", radiance());
    shader.setFloat(prefix + "constant", lightAttenuation.constant);
    shader.setFloat(prefix + "linear", lightAttenuation.linear);
    shader.setFloat(prefix + "quadratic", lightAttenuation.quadratic);
}

// The cone angles are stored as cosines, the form the shader compares with.
SpotLight::SpotLight(const glm::vec3& position, const glm::vec3& direction, const glm::vec3& color,
                     float intensity, const Attenuation& attenuation, float innerDegrees, float outerDegrees)
    : Light(color, intensity),
      lightPosition(position),
      lightDirection(glm::normalize(direction)),
      lightAttenuation(attenuation),
      innerCutOff(std::cos(glm::radians(innerDegrees))),
      outerCutOff(std::cos(glm::radians(outerDegrees))) {
    // The shader divides by innerCutOff - outerCutOff for the soft edge
    if (innerDegrees >= outerDegrees) {
        throw std::invalid_argument("SpotLight: the inner cone angle must be smaller than the outer one");
    }
}

void SpotLight::aim(const glm::vec3& position, const glm::vec3& direction) {
    lightPosition = position;
    lightDirection = glm::normalize(direction);
}

// Fills spotLights[index] in the lit shader.
void SpotLight::apply(const Shader& shader, int index) const {
    const std::string prefix = "spotLights[" + std::to_string(index) + "].";
    shader.setVec3(prefix + "position", lightPosition);
    shader.setVec3(prefix + "direction", lightDirection);
    shader.setVec3(prefix + "color", radiance());
    shader.setFloat(prefix + "constant", lightAttenuation.constant);
    shader.setFloat(prefix + "linear", lightAttenuation.linear);
    shader.setFloat(prefix + "quadratic", lightAttenuation.quadratic);
    shader.setFloat(prefix + "innerCutOff", innerCutOff);
    shader.setFloat(prefix + "outerCutOff", outerCutOff);
}
