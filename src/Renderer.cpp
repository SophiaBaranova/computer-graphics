/**
 * Renderer — draws the scene each frame: clears the screen, draws the opaque parts with Blinn–Phong lighting,
 * then the unlit parts (glowing lamp lenses, the outdoor view), then the transparent parts (glass, curtain),
 * sorted far to near and blended over what is behind them.
 */

#include "Renderer.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <algorithm>
#include <vector>

namespace {

// The required non-black background, seen through the room's open front: warm beige by day,
// dusky blue at night (dark, but still clearly not black). Picked by eye
const glm::vec3 DAY_CLEAR_COLOR(0.85f, 0.80f, 0.72f);
const glm::vec3 NIGHT_CLEAR_COLOR(0.16f, 0.18f, 0.25f);

const int DIFFUSE_MAP_UNIT = 0;
const int HEIGHT_MAP_UNIT = 1;

// Must match lit.frag
const int MAX_POINT_LIGHTS = 8;
const int MAX_SPOT_LIGHTS = 4;

// The pass a part is drawn in
enum class Pass {
    Opaque,
    Unlit,
    Transparent,
    Hidden,
};

// Blend mode with a semi-transparent material, or a diffuse map with alpha. Mask (cut-out) and opaque parts
// are drawn in the opaque pass whatever their alpha
bool isTransparent(const Material& material) {
    if (material.alphaMode != AlphaMode::Blend) {
        return false;
    }
    if (material.opacity < 1.0f) {
        return true;
    }
    return material.diffuseMap != nullptr && material.diffuseMap->hasAlpha();
}

// The pass of a part, from its material and the scene's light state. A lamp lens glows (unlit) while its light
// is on, otherwise it is an ordinary lit part; one of the two outdoor photos is shown, by the sun state
Pass passOf(const Material& material, const Scene& scene) {
    if (material.shading == Shading::LampGlow) {
        if (scene.spotLights().at(static_cast<size_t>(material.lampIndex)).isEnabled()) {
            return Pass::Unlit;
        }
    }
    if (material.shading == Shading::OutdoorDay) {
        if (scene.sunLight().isEnabled()) {
            return Pass::Unlit;
        }
        return Pass::Hidden;
    }
    if (material.shading == Shading::OutdoorNight) {
        if (scene.sunLight().isEnabled()) {
            return Pass::Hidden;
        }
        return Pass::Unlit;
    }
    if (isTransparent(material)) {
        return Pass::Transparent;
    }
    return Pass::Opaque;
}

// A transparent part with its world transform and squared distance to the camera, for sorting
struct TransparentPart {
    const Part* part;
    glm::mat4 model;
    float distanceSquared;
};

}

// Compiles the shaders and sets the GL state shared by all passes.
Renderer::Renderer()
    : litShader(ASSETS_DIR "shaders/lit.vert", ASSETS_DIR "shaders/lit.frag"),
      litMaskShader(ASSETS_DIR "shaders/lit.vert", ASSETS_DIR "shaders/lit.frag", "#define ALPHA_MASK\n"),
      unlitShader(ASSETS_DIR "shaders/unlit.vert", ASSETS_DIR "shaders/unlit.frag") {
    glEnable(GL_DEPTH_TEST);

    litShader.use();
    litShader.setInt("diffuseMap", DIFFUSE_MAP_UNIT);
    litShader.setInt("heightMap", HEIGHT_MAP_UNIT);
    litMaskShader.use();
    litMaskShader.setInt("diffuseMap", DIFFUSE_MAP_UNIT);
    litMaskShader.setInt("heightMap", HEIGHT_MAP_UNIT);
    unlitShader.use();
    unlitShader.setInt("diffuseMap", DIFFUSE_MAP_UNIT);
}

// Draws one frame. Each pass is a separate method, in drawing order.
void Renderer::render(const Scene& scene, const Camera& camera, float aspectRatio) const {
    glm::vec3 clearColor = NIGHT_CLEAR_COLOR;
    if (scene.sunLight().isEnabled()) {
        clearColor = DAY_CLEAR_COLOR;
    }
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    drawOpaque(scene, camera, aspectRatio);
    drawUnlit(scene, camera, aspectRatio);
    drawTransparent(scene, camera);
}

// Opaque pass: the parts that hide what is behind them, lit by the scene lights. Cut-out (mask) parts are drawn
// last with the discard variant: the depth buffer is mostly filled by then, so more of their fragments are
// rejected by the depth test, which runs after their fragment shader
void Renderer::drawOpaque(const Scene& scene, const Camera& camera, float aspectRatio) const {
    useLitShader(litShader, scene, camera, aspectRatio);
    for (const auto& object : scene.objects()) {
        for (const Part& part : object->parts()) {
            if (passOf(part.material, scene) != Pass::Opaque || part.material.alphaMode == AlphaMode::Mask) {
                continue;
            }
            drawLitPart(litShader, part, object->transform() * part.local);
        }
    }

    useLitShader(litMaskShader, scene, camera, aspectRatio);
    for (const auto& object : scene.objects()) {
        for (const Part& part : object->parts()) {
            if (passOf(part.material, scene) != Pass::Opaque || part.material.alphaMode != AlphaMode::Mask) {
                continue;
            }
            drawLitPart(litMaskShader, part, object->transform() * part.local);
        }
    }
}

// Binds a lit shader variant and uploads the per-frame uniforms: camera and lights.
// Uniforms belong to a program, so each variant needs its own upload
void Renderer::useLitShader(const Shader& shader, const Scene& scene, const Camera& camera, float aspectRatio) const {
    shader.use();
    shader.setMat4("view", camera.viewMatrix());
    shader.setMat4("projection", camera.projectionMatrix(aspectRatio));
    shader.setVec3("viewPosition", camera.position());
    applyLights(shader, scene);
}

// Uploads the transform and material of one part to a lit shader variant and draws it.
void Renderer::drawLitPart(const Shader& shader, const Part& part, const glm::mat4& model) const {
    shader.setMat4("model", model);
    // Translation does not affect normals, so the 3x3 part is enough
    shader.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    applyMaterial(shader, part.material);
    part.mesh->draw();
}

// Uploads the ambient color and the enabled lights. Enabled lights are packed
// from index 0, and the count tells the shader how many to use.
void Renderer::applyLights(const Shader& shader, const Scene& scene) const {
    shader.setVec3("ambientColor", scene.ambientLight());

    int directionalCount = 0;
    const DirectionalLight& sun = scene.sunLight();
    if (sun.isEnabled()) {
        sun.apply(shader, directionalCount);
        ++directionalCount;
    }
    shader.setInt("directionalLightCount", directionalCount);

    int pointCount = 0;
    for (const PointLight& light : scene.pointLights()) {
        if (pointCount == MAX_POINT_LIGHTS) {
            break;
        }
        if (light.isEnabled()) {
            light.apply(shader, pointCount);
            ++pointCount;
        }
    }
    shader.setInt("pointLightCount", pointCount);

    int spotCount = 0;
    for (const SpotLight& light : scene.spotLights()) {
        if (spotCount == MAX_SPOT_LIGHTS) {
            break;
        }
        if (light.isEnabled()) {
            light.apply(shader, spotCount);
            ++spotCount;
        }
    }
    shader.setInt("spotLightCount", spotCount);
}

// Unlit pass: the glowing lenses (in their light's color) and the outdoor view (in its own), not lit by the lights.
// Back faces are culled: from outside the room the outdoor panel is not seen mirrored
void Renderer::drawUnlit(const Scene& scene, const Camera& camera, float aspectRatio) const {
    unlitShader.use();
    unlitShader.setMat4("view", camera.viewMatrix());
    unlitShader.setMat4("projection", camera.projectionMatrix(aspectRatio));
    glEnable(GL_CULL_FACE);

    for (const auto& object : scene.objects()) {
        for (const Part& part : object->parts()) {
            if (passOf(part.material, scene) != Pass::Unlit) {
                continue;
            }
            unlitShader.setMat4("model", object->transform() * part.local);
            applyUnlitMaterial(part.material);
            // A lens glows in its light's current color
            if (part.material.shading == Shading::LampGlow) {
                const SpotLight& spot = scene.spotLights().at(static_cast<size_t>(part.material.lampIndex));
                unlitShader.setVec3("color", spot.color());
            }
            part.mesh->draw();
        }
    }

    glDisable(GL_CULL_FACE);
}

// Transparent pass: lit like the opaque parts, drawn far to near and blended over what is already drawn.
// They do not write depth, so a nearer transparent part never hides one behind it; a part whose material
// writesDepth does, so its own layers are not blended in the wrong order.
void Renderer::drawTransparent(const Scene& scene, const Camera& camera) const {
    std::vector<TransparentPart> transparentParts;
    for (const auto& object : scene.objects()) {
        for (const Part& part : object->parts()) {
            if (passOf(part.material, scene) != Pass::Transparent) {
                continue;
            }
            glm::mat4 model = object->transform() * part.local;
            glm::vec3 toPart = glm::vec3(model[3]) - camera.position();
            transparentParts.push_back({&part, model, glm::dot(toPart, toPart)});
        }
    }
    if (transparentParts.empty()) {
        return;
    }

    std::sort(transparentParts.begin(), transparentParts.end(),
              [](const TransparentPart& a, const TransparentPart& b) { return a.distanceSquared > b.distanceSquared; });

    // View, projection and lights are still set on litShader from the opaque pass. Only blend parts are
    // transparent, and they never need the discard variant
    litShader.use();
    glEnable(GL_BLEND);
    // lit.frag writes premultiplied alpha
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    for (const TransparentPart& transparent : transparentParts) {
        if (transparent.part->material.writesDepth) {
            glDepthMask(GL_TRUE);
        } else {
            glDepthMask(GL_FALSE);
        }
        drawLitPart(litShader, *transparent.part, transparent.model);
    }

    // Depth writes must be on again for the next frame's glClear of the depth buffer
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// Uploads the material uniforms for the next draw call.
void Renderer::applyMaterial(const Shader& shader, const Material& material) const {
    shader.setVec3("color", material.color);
    shader.setVec2("uvScale", material.uvScale);
    shader.setVec2("uvOffset", material.uvOffset);
    shader.setFloat("shininess", material.shininess);
    shader.setFloat("specularStrength", material.specularStrength);
    shader.setFloat("opacity", material.opacity);
    shader.setInt("alphaMode", static_cast<int>(material.alphaMode));
    shader.setFloat("alphaCutoff", material.alphaCutoff);
    shader.setFloat("translucency", material.translucency);

    if (material.diffuseMap != nullptr) {
        material.diffuseMap->bind(DIFFUSE_MAP_UNIT);
        shader.setInt("hasDiffuseMap", 1);
    } else {
        shader.setInt("hasDiffuseMap", 0);
    }

    if (material.heightMap != nullptr) {
        material.heightMap->bind(HEIGHT_MAP_UNIT);
        shader.setInt("hasHeightMap", 1);
        shader.setFloat("bumpDepth", material.bumpDepth);
    } else {
        shader.setInt("hasHeightMap", 0);
    }
}

// Uploads the material uniforms the unlit shader has: color and diffuse map with its tiling.
void Renderer::applyUnlitMaterial(const Material& material) const {
    unlitShader.setVec3("color", material.color);
    unlitShader.setVec2("uvScale", material.uvScale);
    unlitShader.setVec2("uvOffset", material.uvOffset);

    if (material.diffuseMap != nullptr) {
        material.diffuseMap->bind(DIFFUSE_MAP_UNIT);
        unlitShader.setInt("hasDiffuseMap", 1);
    } else {
        unlitShader.setInt("hasDiffuseMap", 0);
    }
}
