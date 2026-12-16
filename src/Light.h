#pragma once

#include "Shader.h"

#include <glm/glm.hpp>

// Base of every light. The shader sees color × intensity as one color.
class Light {
public:
    virtual ~Light() = default;

    // Writes this light into element `index` of its type's uniform array; the shader must be in use
    virtual void apply(const Shader& shader, int index) const = 0;

    bool isEnabled() const;
    void setEnabled(bool enabled);
    glm::vec3 color() const;
    void setColor(const glm::vec3& color);

protected:
    Light(const glm::vec3& color, float intensity);

    glm::vec3 radiance() const;  // color × intensity

private:
    glm::vec3 lightColor;
    float lightIntensity;
    bool lightEnabled = true;
};

// Light from far away, same direction everywhere (daylight through the window)
class DirectionalLight : public Light {
public:
    // direction is the way the light travels; it must be non-zero
    DirectionalLight(const glm::vec3& direction, const glm::vec3& color, float intensity);

    void apply(const Shader& shader, int index) const override;

private:
    glm::vec3 lightDirection;  // normalized
};

// Distance falloff 1 / (constant + linear·d + quadratic·d²)
struct Attenuation {
    float constant;
    float linear;
    float quadratic;
};

// Light in all directions, fading with distance, from a point or a straight strip (shelf LEDs).
// The strip runs from position - halfSpan to position + halfSpan; a zero halfSpan is a single point
class PointLight : public Light {
public:
    PointLight(const glm::vec3& position, const glm::vec3& color, float intensity, const Attenuation& attenuation,
               const glm::vec3& halfSpan = glm::vec3(0.0f));

    void apply(const Shader& shader, int index) const override;

private:
    glm::vec3 lightPosition;  // the middle of the strip
    glm::vec3 lightHalfSpan;
    Attenuation lightAttenuation;
};

// Light from a point inside a cone with a soft edge (ceiling lamp heads)
class SpotLight : public Light {
public:
    // direction must be non-zero; innerDegrees < outerDegrees: full brightness inside the inner cone,
    // none outside the outer one. Throws std::invalid_argument otherwise
    SpotLight(const glm::vec3& position, const glm::vec3& direction, const glm::vec3& color, float intensity,
              const Attenuation& attenuation, float innerDegrees, float outerDegrees);

    void apply(const Shader& shader, int index) const override;
    // Moves the light and turns it; direction must be non-zero
    void aim(const glm::vec3& position, const glm::vec3& direction);

private:
    glm::vec3 lightPosition;
    glm::vec3 lightDirection;  // normalized
    Attenuation lightAttenuation;
    float innerCutOff;  // cos of the inner angle
    float outerCutOff;  // cos of the outer angle
};
