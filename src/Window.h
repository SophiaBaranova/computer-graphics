#pragma once

#include <glm/vec2.hpp>

#include <set>
#include <string>

struct GLFWwindow;

class Window {
public:
    Window(const std::string& title, int minWidth, int minHeight);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void close();
    void swapBuffers();
    void pollEvents();

    bool isKeyDown(int key) const;
    float aspectRatio() const;
    int width() const;
    int height() const;

    glm::vec2 consumeMouseDelta();   // pixels since last call; x right, y up
    float consumeScrollOffset();     // wheel notches since last call; positive = away from user
    bool consumeKeyPress(int key);   // whether the key was pressed since last call (held keys count once)

private:
    void setCursorCaptured(bool captured);
    void moveToTopRightCorner();

    static void framebufferSizeCallback(GLFWwindow* handle, int width, int height);
    static void keyCallback(GLFWwindow* handle, int key, int scancode, int action, int mods);
    static void cursorPosCallback(GLFWwindow* handle, double x, double y);
    static void scrollCallback(GLFWwindow* handle, double offsetX, double offsetY);
    static void focusCallback(GLFWwindow* handle, int focused);

    GLFWwindow* handle = nullptr;
    int framebufferWidth = 0;
    int framebufferHeight = 0;

    bool cursorCaptured = false;
    bool hasLastCursorPos = false;
    double lastCursorX = 0.0;
    double lastCursorY = 0.0;
    glm::vec2 mouseDelta{0.0f};
    float scrollOffset = 0.0f;
    std::set<int> pressedKeys;
};
