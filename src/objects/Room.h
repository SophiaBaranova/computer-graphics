#pragma once

#include "Mesh.h"
#include "SceneObject.h"
#include "Texture.h"

// Floor, three walls and the ceiling of the living room, open at the front; the back wall has a recessed
// wood panel and an arched niche, the right wall has the window opening
class Room : public SceneObject {
public:
    Room(const Mesh& plane, const Texture& woodFloor, const Texture& woodFloorHeight, const Texture& plaster,
         const Texture& woodCeiling, const Texture& woodPanel, const Texture& woodPanelHeight);

private:
    void addOuterShell(const Mesh& plane, const Texture& plaster);
};
