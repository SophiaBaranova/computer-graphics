#pragma once

#include "Camera.h"
#include "Material.h"
#include "Scene.h"
#include "SceneObject.h"
#include "Shader.h"

#include <glm/glm.hpp>

// Draws the scene. Passes: opaque (lit), unlit (glowing lamp lenses, outdoor view),
// transparent (glass; sorted far to near)
class Renderer {
public:
    Renderer();

    void render(const Scene& scene, const Camera& camera, float aspectRatio) const;

private:
    void drawOpaque(const Scene& scene, const Camera& camera, float aspectRatio) const;
    void drawUnlit(const Scene& scene, const Camera& camera, float aspectRatio) const;
    void drawTransparent(const Scene& scene, const Camera& camera) const;
    void useLitShader(const Shader& shader, const Scene& scene, const Camera& camera, float aspectRatio) const;
    void drawLitPart(const Shader& shader, const Part& part, const glm::mat4& model) const;
    void applyLights(const Shader& shader, const Scene& scene) const;
    void applyMaterial(const Shader& shader, const Material& material) const;
    void applyUnlitMaterial(const Material& material) const;

    // Two variants of lit.frag: discard (alpha cut-out) turns off early depth testing for a whole program,
    // so only litMaskShader has it and only mask parts are drawn with it
    Shader litShader;
    Shader litMaskShader;
    Shader unlitShader;
};
