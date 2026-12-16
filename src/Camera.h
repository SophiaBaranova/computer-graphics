#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    enum class Direction { Forward, Backward, Left, Right, Up, Down };

    Camera(const glm::vec3& position, float yawDegrees, float pitchDegrees);

    void move(Direction direction, float deltaTime);
    void rotate(float offsetX, float offsetY);
    void zoom(float degrees);

    const glm::vec3& position() const;
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspectRatio) const;

private:
    void updateVectors();

    glm::vec3 eyePosition;
    glm::vec3 front;
    glm::vec3 right;
    glm::vec3 up;
    float yaw;    // degrees
    float pitch;  // degrees
    float fov;    // vertical, degrees
};
