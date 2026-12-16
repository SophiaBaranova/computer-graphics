#pragma once

#include "Camera.h"
#include "Renderer.h"
#include "Scene.h"
#include "Window.h"

class Application {
public:
    Application();

    void run();

private:
    void processInput();
    static void printControls();

    Window window;  // first: destroyed last, other members need its GL context
    Camera camera;
    Scene scene;
    Renderer renderer;
    float deltaTime = 0.0f;
    float lastFrameTime = 0.0f;
};
