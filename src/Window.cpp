/**
 * Window — owns the GLFW window and its OpenGL 3.3 Core context.
 * Opens at its minimum size in the top-right corner of the primary monitor,
 * loads OpenGL functions via GLAD,
 * keeps the viewport in sync with the framebuffer size, answers key queries,
 * captures/releases the cursor and collects mouse movement, scroll and single key presses for the frame.
 */

#include "Window.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>

namespace {

void glfwErrorCallback(int code, const char* description) {
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}

}

// Initializes GLFW, creates the window at its minimum size in the top-right
// corner of the primary monitor with an OpenGL 3.3 Core context and loads
// OpenGL functions. Throws std::runtime_error on failure.
Window::Window(const std::string& title, int minWidth, int minHeight) {
    // Set before glfwInit so that initialization errors are reported too
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // Required by macOS for a Core Profile context; harmless elsewhere
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    // Shown only after it is moved, so it does not flash at the default position
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    // X11 WM_CLASS is Latin-1; without these hints GLFW copies the UTF-8 title
    // into it and the desktop shows a garbled app name
    glfwWindowHintString(GLFW_X11_CLASS_NAME, "VirtualRoom");
    glfwWindowHintString(GLFW_X11_INSTANCE_NAME, "VirtualRoom");

    handle = glfwCreateWindow(minWidth, minHeight, title.c_str(), nullptr, nullptr);
    if (handle == nullptr) {
        glfwTerminate();
        throw std::runtime_error("Failed to create a window with an OpenGL 3.3 Core context");
    }
    glfwSetWindowSizeLimits(handle, minWidth, minHeight, GLFW_DONT_CARE, GLFW_DONT_CARE);
    moveToTopRightCorner();
    glfwShowWindow(handle);

    glfwMakeContextCurrent(handle);
    // V-sync: swap buffers once per monitor refresh
    glfwSwapInterval(1);

    // Needs a current context, so it must come after glfwMakeContextCurrent
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        glfwDestroyWindow(handle);
        glfwTerminate();
        throw std::runtime_error("Failed to load OpenGL functions");
    }

    // Lets the static callbacks find this object
    glfwSetWindowUserPointer(handle, this);
    glfwSetFramebufferSizeCallback(handle, framebufferSizeCallback);
    glfwSetKeyCallback(handle, keyCallback);

    setCursorCaptured(true);
    // Raw motion skips OS mouse acceleration; it applies only while the cursor is captured
    if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(handle, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    glfwSetCursorPosCallback(handle, cursorPosCallback);
    glfwSetScrollCallback(handle, scrollCallback);
    glfwSetWindowFocusCallback(handle, focusCallback);

    // Framebuffer size is in pixels and can differ from window size on HiDPI screens
    glfwGetFramebufferSize(handle, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
}

// Places the window in the top-right corner of the primary monitor's work area
// (the screen without taskbars), leaving the left side free for the console
// with the control keys.
void Window::moveToTopRightCorner() {
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (monitor == nullptr) {
        return;
    }
    int areaX = 0;
    int areaY = 0;
    int areaWidth = 0;
    int areaHeight = 0;
    glfwGetMonitorWorkarea(monitor, &areaX, &areaY, &areaWidth, &areaHeight);

    // Frame sizes include the title bar and borders drawn by the window manager
    int frameLeft = 0;
    int frameTop = 0;
    int frameRight = 0;
    int frameBottom = 0;
    glfwGetWindowFrameSize(handle, &frameLeft, &frameTop, &frameRight, &frameBottom);

    int windowWidth = 0;
    int windowHeight = 0;
    glfwGetWindowSize(handle, &windowWidth, &windowHeight);

    int x = areaX + areaWidth - windowWidth - frameRight;
    int y = areaY + frameTop;
    if (x < areaX + frameLeft) {
        x = areaX + frameLeft;
    }
    glfwSetWindowPos(handle, x, y);
}

Window::~Window() {
    glfwDestroyWindow(handle);
    // The app has a single Window, so it also owns the GLFW library lifetime
    glfwTerminate();
}

// Main loop helpers: close state, buffer swap and event processing.
bool Window::shouldClose() const {
    return glfwWindowShouldClose(handle);
}

void Window::close() {
    glfwSetWindowShouldClose(handle, GLFW_TRUE);
}

void Window::swapBuffers() {
    glfwSwapBuffers(handle);
}

void Window::pollEvents() {
    glfwPollEvents();
}

bool Window::isKeyDown(int key) const {
    return glfwGetKey(handle, key) == GLFW_PRESS;
}

// Framebuffer size in pixels and its width/height ratio (for the projection matrix).
float Window::aspectRatio() const {
    // A minimized window has a zero-sized framebuffer
    if (framebufferHeight == 0) {
        return 1.0f;
    }
    return static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
}

int Window::width() const {
    return framebufferWidth;
}

int Window::height() const {
    return framebufferHeight;
}

// Captured: hidden cursor with unlimited movement, for mouse look.
// Released: normal cursor, so other apps (e.g. the screenshot tool) can use the mouse.
void Window::setCursorCaptured(bool captured) {
    cursorCaptured = captured;
    glfwSetInputMode(handle, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    // The cursor position after a mode switch is unrelated to the stored one
    hasLastCursorPos = false;
}

// Input accumulated by the callbacks since the previous call; reading resets it.
glm::vec2 Window::consumeMouseDelta() {
    glm::vec2 delta = mouseDelta;
    mouseDelta = glm::vec2(0.0f);
    return delta;
}

float Window::consumeScrollOffset() {
    float offset = scrollOffset;
    scrollOffset = 0.0f;
    return offset;
}

bool Window::consumeKeyPress(int key) {
    return pressedKeys.erase(key) > 0;
}

// Called by GLFW on resize/maximize: stores the new size and resizes the viewport.
// GLFW callbacks are plain functions, so the Window is found via the user pointer.
void Window::framebufferSizeCallback(GLFWwindow* handle, int width, int height) {
    auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    window->framebufferWidth = width;
    window->framebufferHeight = height;
    glViewport(0, 0, width, height);
}

// Called by GLFW once per key press (held keys send GLFW_REPEAT, ignored here).
// Tab releases/captures the cursor; single presses are kept for consumeKeyPress;
// held-key actions are polled with isKeyDown.
void Window::keyCallback(GLFWwindow* handle, int key, int /*scancode*/, int action, int /*mods*/) {
    auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_TAB) {
        window->setCursorCaptured(!window->cursorCaptured);
    }
    window->pressedKeys.insert(key);
}

// Called by GLFW on cursor movement: adds the offset since the previous event.
void Window::cursorPosCallback(GLFWwindow* handle, double x, double y) {
    auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    // A released cursor moves freely and must not turn the camera
    if (!window->cursorCaptured) {
        return;
    }
    // The first event after capture or focus gain is a jump, not a movement
    if (!window->hasLastCursorPos) {
        window->lastCursorX = x;
        window->lastCursorY = y;
        window->hasLastCursorPos = true;
        return;
    }
    window->mouseDelta.x += static_cast<float>(x - window->lastCursorX);
    // Screen Y grows downward, camera pitch grows upward
    window->mouseDelta.y += static_cast<float>(window->lastCursorY - y);
    window->lastCursorX = x;
    window->lastCursorY = y;
}

// Called by GLFW on wheel/touchpad scroll; horizontal scroll is ignored.
void Window::scrollCallback(GLFWwindow* handle, double /*offsetX*/, double offsetY) {
    auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    window->scrollOffset += static_cast<float>(offsetY);
}

// After Alt+Tab the cursor position is unrelated to the stored one,
// so the next cursor event is treated as the first.
void Window::focusCallback(GLFWwindow* handle, int focused) {
    auto* window = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    if (focused == GLFW_TRUE) {
        window->hasLastCursorPos = false;
    }
}
