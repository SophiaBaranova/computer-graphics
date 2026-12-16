#pragma once

#include "Material.h"
#include "Model.h"
#include "SceneObject.h"

#include <glm/glm.hpp>

#include <string>

// An object loaded from a glTF model in assets/models/ (fileName is relative to that folder).
// The model is prepared at its real size in metres, +Y up, with the origin at the center of its base.
// All its parts get the same finish
class ImportedObject : public SceneObject {
public:
    ImportedObject(const std::string& fileName, const Finish& finish, const glm::mat4& transform);

    // How dense the see-through (Blend) parts are, e.g. the curtain fabric: their opacity is the model's
    // opacity × opacityScale (1 = as loaded), translucency is set as given. Other parts are not changed
    void setSeeThrough(float opacityScale, float translucency);

private:
    Model model;
};
