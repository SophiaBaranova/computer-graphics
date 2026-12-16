/**
 * Application — owns all subsystems and runs the main loop:
 * measures deltaTime, handles input, asks the Renderer to draw the Scene,
 * prints controls to the console.
 */

#include "Application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <iostream>

namespace {

const char* const WINDOW_TITLE = "Баранова Софія ІТ-31.1";
const int MIN_WINDOW_WIDTH = 1280;
const int MIN_WINDOW_HEIGHT = 720;

// In front of the room's open side, a bit left of center, eye height: the whole room in view,
// looking past the sofa toward the niche and the window
const glm::vec3 CAMERA_START_POSITION(-1.2f, 1.55f, 3.7f);
const float CAMERA_START_YAW = -68.0f;
const float CAMERA_START_PITCH = -5.5f;

const float SCROLL_ZOOM_STEP = 2.0f;  // degrees per wheel notch
const float KEY_ZOOM_SPEED = 30.0f;   // degrees per second
const float CURTAIN_DENSITY_SPEED = 0.5f;  // share of the sheer-to-dense range per second (T held with + / -)

}

Application::Application()
    : window(WINDOW_TITLE, MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT),
      camera(CAMERA_START_POSITION, CAMERA_START_YAW, CAMERA_START_PITCH) {
    printControls();
}

// Main loop: one iteration per frame until the window is closed.
// deltaTime (seconds since the previous frame) keeps movement FPS-independent.
void Application::run() {
    // Start from the current time so the first deltaTime is near zero
    lastFrameTime = static_cast<float>(glfwGetTime());

    while (!window.shouldClose()) {
        float currentFrameTime = static_cast<float>(glfwGetTime());
        deltaTime = currentFrameTime - lastFrameTime;
        lastFrameTime = currentFrameTime;

        processInput();
        scene.update(deltaTime);
        renderer.render(scene, camera, window.aspectRatio());

        window.swapBuffers();
        window.pollEvents();
    }
}

// Reads keyboard, mouse and scroll once per frame; drives the camera and the light switches.
// Each key is checked separately, so several can be held at once.
void Application::processInput() {
    if (window.isKeyDown(GLFW_KEY_ESCAPE)) {
        window.close();
    }

    if (window.isKeyDown(GLFW_KEY_W)) {
        camera.move(Camera::Direction::Forward, deltaTime);
    }
    if (window.isKeyDown(GLFW_KEY_S)) {
        camera.move(Camera::Direction::Backward, deltaTime);
    }
    if (window.isKeyDown(GLFW_KEY_A)) {
        camera.move(Camera::Direction::Left, deltaTime);
    }
    if (window.isKeyDown(GLFW_KEY_D)) {
        camera.move(Camera::Direction::Right, deltaTime);
    }
    if (window.isKeyDown(GLFW_KEY_SPACE)) {
        camera.move(Camera::Direction::Up, deltaTime);
    }
    if (window.isKeyDown(GLFW_KEY_LEFT_CONTROL)) {
        camera.move(Camera::Direction::Down, deltaTime);
    }

    // GLFW key codes are physical keys: "+" shares the "=" key on the US layout
    bool plusDown = window.isKeyDown(GLFW_KEY_EQUAL) || window.isKeyDown(GLFW_KEY_KP_ADD);
    bool minusDown = window.isKeyDown(GLFW_KEY_MINUS) || window.isKeyDown(GLFW_KEY_KP_SUBTRACT);
    // With T held, + / - change the curtain density instead of the zoom
    if (window.isKeyDown(GLFW_KEY_T)) {
        if (plusDown) {
            scene.changeCurtainDensity(CURTAIN_DENSITY_SPEED * deltaTime);
        }
        if (minusDown) {
            scene.changeCurtainDensity(-CURTAIN_DENSITY_SPEED * deltaTime);
        }
    } else {
        if (plusDown) {
            camera.zoom(KEY_ZOOM_SPEED * deltaTime);
        }
        if (minusDown) {
            camera.zoom(-KEY_ZOOM_SPEED * deltaTime);
        }
    }

    // Light switches: one press toggles, holding the key does not repeat it
    if (window.consumeKeyPress(GLFW_KEY_1)) {
        scene.toggleSun();
    }
    if (window.consumeKeyPress(GLFW_KEY_2)) {
        scene.toggleCeilingLamp(0);
    }
    if (window.consumeKeyPress(GLFW_KEY_3)) {
        scene.toggleCeilingLamp(1);
    }
    if (window.consumeKeyPress(GLFW_KEY_4)) {
        scene.toggleCeilingLamp(2);
    }
    if (window.consumeKeyPress(GLFW_KEY_5)) {
        scene.toggleShelfLights();
    }
    if (window.consumeKeyPress(GLFW_KEY_L)) {
        scene.cycleCeilingLampColor();
    }
    if (window.consumeKeyPress(GLFW_KEY_M)) {
        scene.toggleLampSwing();
    }

    glm::vec2 mouseDelta = window.consumeMouseDelta();
    camera.rotate(mouseDelta.x, mouseDelta.y);
    camera.zoom(window.consumeScrollOffset() * SCROLL_ZOOM_STEP);
}

void Application::printControls() {
    // Lists only the keys that are already implemented
    std::cout << "=== Virtual Room: controls ===\n"
              << "  W A S D            move\n"
              << "  Space / Left Ctrl  up / down\n"
              << "  Mouse              look around\n"
              << "  Wheel, + / -       zoom in / out\n"
              << "  Tab                release / capture mouse\n"
              << "  1                  daylight on / off (day / night view)\n"
              << "  2 3 4              ceiling lamp heads on / off (left to right)\n"
              << "  5                  shelf lights on / off\n"
              << "  L                  ceiling lamp color: warm white / olive / warm pink\n"
              << "  M                  ceiling lamp heads swing: stop / resume\n"
              << "  T + / T -          curtain more / less opaque (hold)\n"
              << "  Esc                exit\n"
              << std::endl;
}
