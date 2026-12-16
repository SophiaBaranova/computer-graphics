/**
 * Camera — free-fly camera with zoom.
 * Moves in the horizontal plane plus world up/down, looks around by yaw/pitch,
 * zooms by changing the vertical field of view.
 */

#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {

const float MOVE_SPEED = 2.5f;          // m/s
const float MOUSE_SENSITIVITY = 0.1f;   // degrees per pixel
// At 90° front is parallel to WORLD_UP and their cross product is zero
const float MAX_PITCH = 89.0f;
const float DEFAULT_FOV = 57.0f;  // wide enough to show the whole room from the start pose
const float MIN_FOV = 20.0f;
const float MAX_FOV = 75.0f;
const float NEAR_PLANE = 0.05f;
const float FAR_PLANE = 100.0f;
const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

}

// yaw = -90°, pitch = 0° looks along -Z.
Camera::Camera(const glm::vec3& position, float yawDegrees, float pitchDegrees)
    : eyePosition(position), yaw(yawDegrees), pitch(pitchDegrees), fov(DEFAULT_FOV) {
    updateVectors();
}

// Moves like "creative mode": W/S/A/D stay horizontal whatever the pitch,
// Up/Down go along the world up axis.
void Camera::move(Direction direction, float deltaTime) {
    float distance = MOVE_SPEED * deltaTime;
    // Never zero, because |pitch| <= MAX_PITCH < 90°
    glm::vec3 horizontalFront = glm::normalize(glm::vec3(front.x, 0.0f, front.z));

    if (direction == Direction::Forward) {
        eyePosition += horizontalFront * distance;
    } else if (direction == Direction::Backward) {
        eyePosition -= horizontalFront * distance;
    } else if (direction == Direction::Left) {
        eyePosition -= right * distance;
    } else if (direction == Direction::Right) {
        eyePosition += right * distance;
    } else if (direction == Direction::Up) {
        eyePosition += WORLD_UP * distance;
    } else if (direction == Direction::Down) {
        eyePosition -= WORLD_UP * distance;
    }
}

// Turns the camera by a mouse offset in pixels (offsetY > 0 = mouse moved up).
void Camera::rotate(float offsetX, float offsetY) {
    yaw += offsetX * MOUSE_SENSITIVITY;
    pitch += offsetY * MOUSE_SENSITIVITY;
    pitch = std::clamp(pitch, -MAX_PITCH, MAX_PITCH);
    // Keeps float precision after many full turns
    yaw = std::fmod(yaw, 360.0f);
    updateVectors();
}

// Positive degrees zoom in (narrower field of view).
void Camera::zoom(float degrees) {
    fov = std::clamp(fov - degrees, MIN_FOV, MAX_FOV);
}

const glm::vec3& Camera::position() const {
    return eyePosition;
}

glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(eyePosition, eyePosition + front, up);
}

glm::mat4 Camera::projectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fov), aspectRatio, NEAR_PLANE, FAR_PLANE);
}

// Recomputes front, right and up from yaw and pitch.
void Camera::updateVectors() {
    float yawRadians = glm::radians(yaw);
    float pitchRadians = glm::radians(pitch);
    front = glm::normalize(glm::vec3(std::cos(yawRadians) * std::cos(pitchRadians),
                                     std::sin(pitchRadians),
                                     std::sin(yawRadians) * std::cos(pitchRadians)));
    right = glm::normalize(glm::cross(front, WORLD_UP));
    up = glm::normalize(glm::cross(right, front));
}
