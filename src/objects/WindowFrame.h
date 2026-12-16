#pragma once

#include "Mesh.h"
#include "SceneObject.h"
#include "Texture.h"

#include <glm/glm.hpp>

// Window in the right wall (see WindowOpening.h): a dark-wood frame with two mullions, a glass pane
// and the view outside — a day and a night photo on a panel 0.8 m behind the glass, shown with the daylight on / off.
// The origin is on the wall plane under the opening center; local +Z points into the room
class WindowFrame : public SceneObject {
public:
    WindowFrame(const Mesh& box, const Mesh& plane, const Texture& darkWood, const Texture& glass,
                const Texture& outdoorDay, const Texture& outdoorNight, const glm::mat4& transform);
};
