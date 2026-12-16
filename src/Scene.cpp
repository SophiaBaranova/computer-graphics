/**
 * Scene — creates the shared meshes, textures, the objects of the room and its lights,
 * and keeps them alive.
 */

#include "Scene.h"

#include "MeshFactory.h"
#include "objects/Armchair.h"
#include "objects/Book.h"
#include "objects/Bookshelf.h"
#include "objects/Carpet.h"
#include "objects/CeilingLamp.h"
#include "objects/CoffeeTable.h"
#include "objects/ImportedObject.h"
#include "objects/Niche.h"
#include "objects/Pillow.h"
#include "objects/Room.h"
#include "objects/SideTable.h"
#include "objects/Sofa.h"
#include "objects/WindowFrame.h"
#include "objects/WindowOpening.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <iterator>
#include <utility>

namespace {

// Daylight from the window (right wall, +X): travels toward -X, down, slightly toward the back wall.
// Values picked by eye
const glm::vec3 SUN_DIRECTION(-1.0f, -0.6f, -0.35f);
const glm::vec3 SUN_COLOR(1.0f, 0.96f, 0.88f);
const float SUN_INTENSITY = 0.6f;
// Bounced light that reaches every surface. Most of it is daylight bounced around the room, so it drops
// when the sun is off. Day: warm, so the surfaces the sun does not reach are not cold gray.
// Night: dim and slightly blue, like moonlight from the window. Values picked by eye
const glm::vec3 DAY_AMBIENT_LIGHT(0.42f, 0.40f, 0.37f);
const glm::vec3 NIGHT_AMBIENT_LIGHT(0.12f, 0.13f, 0.16f);

// The ceiling lamp: one rail with three identical heads, each aimed at its own target
// (the left sofa module, the side table top, the armchair seat). Values picked by eye
const float LAMP_RAIL_START_X = -2.3f;
const float LAMP_RAIL_END_X = 1.3f;
const float LAMP_RAIL_Z = -0.5f;
const LampHead LAMP_HEADS[] = {
    {-1.6f, {-1.5f, 0.75f, -1.9f}},
    {-0.3f, {-0.5f, 0.45f, 0.45f}},
    {1.0f, {1.7f, 0.63f, -0.625f}},
};
// Color presets switched by a key; the first is the start color. Tones of the room (sofa olive, pink-beige), about 2700 K
const glm::vec3 LAMP_COLORS[] = {
    {1.0f, 0.82f, 0.60f},  // warm white
    {0.80f, 0.85f, 0.50f}, // olive
    {1.0f, 0.68f, 0.62f},  // warm pink
};
const float LAMP_INTENSITY = 0.6f;
// Soft falloff over the 2-3 m from the ceiling to the targets
const Attenuation LAMP_ATTENUATION{1.0f, 0.09f, 0.032f};
const float LAMP_INNER_ANGLE = 16.0f;
const float LAMP_OUTER_ANGLE = 26.0f;
// The heads swing along the rail on a sine wave, each a third of a period after the previous one, so they
// never move in step. Small enough that every spot stays on its target's furniture
const float LAMP_SWING_AMPLITUDE = glm::radians(15.0f);
const float LAMP_SWING_PERIOD = 4.0f;  // seconds

// LED strips under the shelves: one strip light along each shelf, near the niche's back wall.
// Warmer than the lamp and fading within ~20 cm, so each lights a band of the back wall under its shelf,
// like the lines in reference.jpg. Values picked by eye
const glm::vec3 LED_COLOR(1.0f, 0.74f, 0.46f);  // about 2400 K
const float LED_INTENSITY = 1.0f;
const Attenuation LED_ATTENUATION{1.0f, 3.0f, 40.0f};
const float LED_HALF_LENGTH = 0.55f;  // 5 cm short of the niche sides
const float LED_DROP = 0.01f;         // below the shelf
// Behind the wall face, 4 cm in front of the niche's back wall; the wall face around the niche faces away from it
const float LED_INSET = 0.31f;

// 48 x 24 is smooth enough for the pillow
const int SPHERE_SEGMENTS = 48;
const int CYLINDER_SEGMENTS = 32;

// Furniture placement (footprint center on the floor)
const glm::vec3 CARPET_POSITION(-0.3f, 0.0f, -0.6f);
const glm::vec3 SOFA_POSITION(-0.7f, 0.0f, -1.975f);
// On the left seat of the sofa, against the back: sofa local (-1.15, 0.61, -0.025),
// the seat top is 0.63 and the pillow sinks 2 cm. Must change together with the sofa sizes
const glm::vec3 PILLOW_POSITION(-1.85f, 0.61f, -2.0f);
const glm::vec3 ARMCHAIR_POSITION(1.8f, 0.0f, -0.625f);
const float ARMCHAIR_YAW = -90.0f;  // faces -X, toward the sofa area
// Both tables at yaw 0: their UV seams face the sofa, away from the start camera
// The coffee table is centered on the sofa, 45 cm in front of it; the side table stands in front of its waist,
// a bit toward the small circle. Both stand fully on the carpet
const glm::vec3 COFFEE_TABLE_POSITION(-0.7f, 0.0f, -0.35f);
const glm::vec3 SIDE_TABLE_POSITION(-0.5f, 0.0f, 0.45f);
// Under the niche center on the back wall plane (z = -DEPTH / 2, see Room)
const glm::vec3 BOOKSHELF_POSITION(Niche::CENTER_X, 0.0f, -2.5f);
// Under the opening center on the right wall plane (x = WIDTH / 2, see Room), facing into the room
const glm::vec3 WINDOW_POSITION(3.0f, 0.0f, WindowOpening::CENTER_Z);
const float WINDOW_YAW = -90.0f;

// Book cover colors: a few light ones from reference.jpg, the rest echo the decor so the books
// stand out from the beige wall — rose and orange petals of the bouquet, the slate blue snake plant pot,
// the dark vase
const glm::vec3 BOOK_WHITE(0.92f, 0.91f, 0.87f);
const glm::vec3 BOOK_CREAM(0.86f, 0.81f, 0.70f);
const glm::vec3 BOOK_ROSE(0.85f, 0.55f, 0.61f);
const glm::vec3 BOOK_TERRACOTTA(0.72f, 0.42f, 0.24f);
const glm::vec3 BOOK_SLATE_BLUE(0.34f, 0.44f, 0.48f);
const glm::vec3 BOOK_CHARCOAL(0.17f, 0.17f, 0.18f);
const glm::vec3 BOOK_OLIVE(0.42f, 0.42f, 0.34f);

// A book on the bookshelf: shelf (0 = bottom), x along it from the niche center, lift above the shelf
// top (stacks), yaw, size (thickness, height, depth), cover color, pose
struct BookSlot {
    int shelf;
    float x;
    float lift;
    float yawDegrees;
    glm::vec3 size;
    glm::vec3 color;
    Book::Pose pose;
};

// Standing books in a row are 2 mm apart; a stacked book's lift is the thickness of the books below it.
// Free places are left for the decor
const BookSlot SHELF_BOOKS[] = {
    // Top shelf: a single lying book and a standing pair on the right
    {2, 0.30f, 0.0f, 0.0f, {0.025f, 0.26f, 0.19f}, BOOK_ROSE, Book::Pose::Lying},
    {2, 0.470f, 0.0f, 0.0f, {0.030f, 0.26f, 0.19f}, BOOK_CREAM, Book::Pose::Standing},
    {2, 0.502f, 0.0f, 0.0f, {0.028f, 0.24f, 0.18f}, BOOK_SLATE_BLUE, Book::Pose::Standing},
    // Middle shelf: a stack of three on the left
    {1, -0.35f, 0.0f, 0.0f, {0.030f, 0.28f, 0.20f}, BOOK_CREAM, Book::Pose::Lying},
    {1, -0.34f, 0.030f, -3.0f, {0.025f, 0.26f, 0.19f}, BOOK_TERRACOTTA, Book::Pose::Lying},
    {1, -0.35f, 0.055f, 2.0f, {0.020f, 0.24f, 0.17f}, BOOK_CHARCOAL, Book::Pose::Lying},
    // Bottom shelf: a row of four on the right
    {0, 0.440f, 0.0f, 0.0f, {0.030f, 0.28f, 0.19f}, BOOK_WHITE, Book::Pose::Standing},
    {0, 0.472f, 0.0f, 0.0f, {0.030f, 0.30f, 0.20f}, BOOK_ROSE, Book::Pose::Standing},
    {0, 0.504f, 0.0f, 0.0f, {0.030f, 0.27f, 0.19f}, BOOK_SLATE_BLUE, Book::Pose::Standing},
    {0, 0.536f, 0.0f, 0.0f, {0.030f, 0.29f, 0.19f}, BOOK_CHARCOAL, Book::Pose::Standing},
};

// A large book lying on the small circle of the coffee table (table space), leaving the big one free
const float COFFEE_TABLE_BOOK_X = 0.75f;
const float COFFEE_TABLE_BOOK_Z = 0.05f;
const float COFFEE_TABLE_BOOK_YAW = 20.0f;
const glm::vec3 COFFEE_TABLE_BOOK_SIZE(0.03f, 0.30f, 0.24f);

// Imported models (assets/models/, each at its real size with the origin at the center of its base).
// Positions picked by eye
// The palm in front of the right part of the niche. Its leaves reach 0.46 m behind the pot center,
// so 2.0 m from the room center they end just before the back wall (z = -2.5)
const glm::vec3 TREE_POSITION(1.9f, 0.0f, -2.0f);
const Finish FOLIAGE_FINISH{16.0f, 0.1f};
// Along the right wall in front of the window frame (which reaches x = 2.95), centered on the window:
// the 4.5 m curtain covers the whole opening. Its width runs along the wall; the model's front side faces
// the window, so the rod is on the window side
const glm::vec3 CURTAIN_POSITION(2.88f, 0.0f, WindowOpening::CENTER_Z);
const float CURTAIN_YAW = 90.0f;
const Finish CURTAIN_FINISH{8.0f, 0.05f};  // matte sheer fabric
// Fabric densities the key moves between: density 0 is sheer, 0.5 medium, 1 dense, values in between are
// interpolated. With the model's alpha (about 0.5-0.65 as loaded) sheer is about 25-33 % opaque, medium is
// the model as loaded, dense almost fully covers the window. A denser fabric lets less of the daylight
// behind it through
struct CurtainLook {
    float opacityScale;
    float translucency;
};
const CurtainLook CURTAIN_SHEER{0.5f, 0.8f};
const CurtainLook CURTAIN_MEDIUM{1.0f, 0.6f};
const CurtainLook CURTAIN_DENSE{2.0f, 0.3f};

// The curtain look for a density in 0..1: sheer to medium on the first half, medium to dense on the second,
// so the three tuned looks are met exactly.
CurtainLook curtainLook(float density) {
    if (density < 0.5f) {
        float t = density / 0.5f;
        return {glm::mix(CURTAIN_SHEER.opacityScale, CURTAIN_MEDIUM.opacityScale, t),
                glm::mix(CURTAIN_SHEER.translucency, CURTAIN_MEDIUM.translucency, t)};
    }
    float t = (density - 0.5f) / 0.5f;
    return {glm::mix(CURTAIN_MEDIUM.opacityScale, CURTAIN_DENSE.opacityScale, t),
            glm::mix(CURTAIN_MEDIUM.translucency, CURTAIN_DENSE.translucency, t)};
}
// The bouquet on the big circle of the coffee table (table space), the book stays on the small one
const float FLOWERS_X = -0.55f;
const float FLOWERS_Z = -0.15f;
const Finish FLOWERS_FINISH{32.0f, 0.3f};  // glossy black vase among the petals
// Decor in the free places of the shelves: the snake plant left of the lying book on the top shelf, where the arch
// leaves room for it; the elephant on the left of the bottom shelf, the books on its right, side on (it is 0.36 m long,
// the shelf only 0.34 m deep); the frog right of the book stack on the middle shelf
const int POTTED_PLANT_SHELF = 2;
const float POTTED_PLANT_X = -0.2f;
const int ELEPHANT_SHELF = 0;
const float ELEPHANT_X = -0.3f;
const float ELEPHANT_YAW = -90.0f;  // its head (model +Z) faces away from the window
const int FROG_SHELF = 1;
const float FROG_X = 0.2f;
const float FROG_YAW = -15.0f;
const Finish CERAMIC_FINISH{48.0f, 0.3f};  // glazed statuettes

// World transform of an object: stands at position, turned by yawDegrees about +Y
glm::mat4 placement(const glm::vec3& position, float yawDegrees) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), position);
    return glm::rotate(transform, glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}

}

// Builds the shared meshes and textures first, then the objects that use them.
Scene::Scene()
    : boxMesh(MeshFactory::box()),
      planeMesh(MeshFactory::plane()),
      sphereMesh(MeshFactory::sphere(SPHERE_SEGMENTS)),
      cylinderMesh(MeshFactory::cylinder(CYLINDER_SEGMENTS)),
      sun(SUN_DIRECTION, SUN_COLOR, SUN_INTENSITY) {
    const Texture& woodFloor = loadTexture("wood_floor.jpg");
    const Texture& woodFloorHeight = loadTexture("wood_floor_height.png");
    const Texture& plaster = loadTexture("plaster.jpg");
    const Texture& woodCeiling = loadTexture("wood_ceiling.jpg");
    const Texture& woodPanel = loadTexture("wood_panel.jpg");
    const Texture& woodPanelHeight = loadTexture("wood_panel_height.png");
    // Mirrored inside the carpet rings: the jute photo does not tile
    const Texture& jute = loadTexture("jute.jpg", Texture::Wrap::MirroredRepeat);
    const Texture& juteHeight = loadTexture("jute_height.png", Texture::Wrap::MirroredRepeat);
    // The olive fabric photo does not tile: mirroring hides its edges
    const Texture& fabricOlive = loadTexture("fabric_olive.jpg", Texture::Wrap::MirroredRepeat);
    const Texture& boucle = loadTexture("boucle.jpg");
    const Texture& boucleHeight = loadTexture("boucle_height.png");
    // The wood tiles, but its grain is distinct enough to show a regular repeat;
    // mirroring every other tile breaks it up
    const Texture& darkWood = loadTexture("dark_wood.jpg", Texture::Wrap::MirroredRepeat);
    const Texture& marble = loadTexture("marble.jpg");
    const Texture& bookPages = loadTexture("book_pages.jpg");
    const Texture& glass = loadTexture("glass.png");
    // The outdoor photos are shown once; mirrored wrap keeps the filter at their edges from sampling the opposite edge
    const Texture& outdoorDay = loadTexture("outdoor_day.jpg", Texture::Wrap::MirroredRepeat);
    const Texture& outdoorNight = loadTexture("outdoor_night.jpg", Texture::Wrap::MirroredRepeat);

    sceneObjects.push_back(std::make_unique<Room>(planeMesh, woodFloor, woodFloorHeight, plaster, woodCeiling,
                                                  woodPanel, woodPanelHeight));
    const glm::mat4 sofaPlacement = placement(SOFA_POSITION, 0.0f);
    const glm::mat4 armchairPlacement = placement(ARMCHAIR_POSITION, ARMCHAIR_YAW);
    const glm::mat4 coffeeTablePlacement = placement(COFFEE_TABLE_POSITION, 0.0f);
    const glm::mat4 sideTablePlacement = placement(SIDE_TABLE_POSITION, 0.0f);
    std::vector<Footprint> carpetPressedBy = {Sofa::footprint(sofaPlacement), Armchair::footprint(armchairPlacement),
                                              SideTable::footprint(sideTablePlacement)};
    const std::vector<Footprint> coffeeTableLegs = CoffeeTable::footprints(coffeeTablePlacement);
    carpetPressedBy.insert(carpetPressedBy.end(), coffeeTableLegs.begin(), coffeeTableLegs.end());
    sceneObjects.push_back(
        std::make_unique<Carpet>(jute, juteHeight, placement(CARPET_POSITION, 0.0f), carpetPressedBy));
    sceneObjects.push_back(std::make_unique<Sofa>(fabricOlive, sofaPlacement));
    sceneObjects.push_back(
        std::make_unique<Pillow>(sphereMesh, boucle, boucleHeight, placement(PILLOW_POSITION, 0.0f)));
    sceneObjects.push_back(std::make_unique<Armchair>(boucle, boucleHeight, darkWood, armchairPlacement));
    sceneObjects.push_back(std::make_unique<CoffeeTable>(marble, coffeeTablePlacement));
    sceneObjects.push_back(std::make_unique<SideTable>(darkWood, sideTablePlacement));

    const glm::mat4 bookshelfPlacement = placement(BOOKSHELF_POSITION, 0.0f);
    sceneObjects.push_back(std::make_unique<Bookshelf>(boxMesh, darkWood, bookshelfPlacement));
    for (const BookSlot& slot : SHELF_BOOKS) {
        glm::mat4 onShelf = Bookshelf::onShelf(bookshelfPlacement, slot.shelf, slot.x, slot.yawDegrees);
        onShelf = glm::translate(onShelf, glm::vec3(0.0f, slot.lift, 0.0f));
        sceneObjects.push_back(
            std::make_unique<Book>(boxMesh, bookPages, slot.size, slot.color, slot.pose, onShelf));
    }
    const glm::mat4 onCoffeeTable = CoffeeTable::onTop(coffeeTablePlacement, COFFEE_TABLE_BOOK_X,
                                                       COFFEE_TABLE_BOOK_Z, COFFEE_TABLE_BOOK_YAW);
    sceneObjects.push_back(std::make_unique<Book>(boxMesh, bookPages, COFFEE_TABLE_BOOK_SIZE, BOOK_OLIVE,
                                                  Book::Pose::Lying, onCoffeeTable));

    sceneObjects.push_back(
        std::make_unique<ImportedObject>("tree/tree.gltf", FOLIAGE_FINISH, placement(TREE_POSITION, 0.0f)));
    sceneObjects.push_back(
        std::make_unique<ImportedObject>("flowers/flowers.gltf", FLOWERS_FINISH,
                                         CoffeeTable::onTop(coffeeTablePlacement, FLOWERS_X, FLOWERS_Z, 0.0f)));
    sceneObjects.push_back(std::make_unique<ImportedObject>(
        "potted_plant/potted_plant.gltf", FOLIAGE_FINISH,
        Bookshelf::onShelf(bookshelfPlacement, POTTED_PLANT_SHELF, POTTED_PLANT_X, 0.0f)));
    sceneObjects.push_back(std::make_unique<ImportedObject>(
        "elephant/elephant.gltf", CERAMIC_FINISH,
        Bookshelf::onShelf(bookshelfPlacement, ELEPHANT_SHELF, ELEPHANT_X, ELEPHANT_YAW)));
    sceneObjects.push_back(std::make_unique<ImportedObject>(
        "frog/frog.gltf", CERAMIC_FINISH, Bookshelf::onShelf(bookshelfPlacement, FROG_SHELF, FROG_X, FROG_YAW)));
    auto curtainObject = std::make_unique<ImportedObject>("curtain/curtain.gltf", CURTAIN_FINISH,
                                                          placement(CURTAIN_POSITION, CURTAIN_YAW));
    curtain = curtainObject.get();
    CurtainLook startLook = curtainLook(curtainDensity);
    curtain->setSeeThrough(startLook.opacityScale, startLook.translucency);
    sceneObjects.push_back(std::move(curtainObject));

    sceneObjects.push_back(std::make_unique<WindowFrame>(boxMesh, planeMesh, darkWood, glass, outdoorDay,
                                                         outdoorNight, placement(WINDOW_POSITION, WINDOW_YAW)));

    const std::vector<LampHead> lampHeads(std::begin(LAMP_HEADS), std::end(LAMP_HEADS));
    auto lampObject = std::make_unique<CeilingLamp>(boxMesh, cylinderMesh, LAMP_RAIL_START_X, LAMP_RAIL_END_X,
                                                    LAMP_RAIL_Z, lampHeads);
    ceilingLamp = lampObject.get();
    sceneObjects.push_back(std::move(lampObject));
    // In head order: the lens of head i glows with spotLightList[i]
    for (const LampHead& head : lampHeads) {
        spotLightList.emplace_back(CeilingLamp::lightPosition(LAMP_RAIL_Z, head),
                                   CeilingLamp::lightDirection(LAMP_RAIL_Z, head), LAMP_COLORS[0], LAMP_INTENSITY,
                                   LAMP_ATTENUATION, LAMP_INNER_ANGLE, LAMP_OUTER_ANGLE);
    }

    for (int shelf = 0; shelf < Bookshelf::SHELF_COUNT; ++shelf) {
        const glm::vec4 middle(0.0f, Bookshelf::shelfBottom(shelf) - LED_DROP, -LED_INSET, 1.0f);
        const glm::vec4 halfSpan(LED_HALF_LENGTH, 0.0f, 0.0f, 0.0f);  // along the shelf
        pointLightList.emplace_back(glm::vec3(bookshelfPlacement * middle), LED_COLOR, LED_INTENSITY,
                                    LED_ATTENUATION, glm::vec3(bookshelfPlacement * halfSpan));
    }
}

const std::vector<std::unique_ptr<SceneObject>>& Scene::objects() const {
    return sceneObjects;
}

const DirectionalLight& Scene::sunLight() const {
    return sun;
}

glm::vec3 Scene::ambientLight() const {
    if (sun.isEnabled()) {
        return DAY_AMBIENT_LIGHT;
    }
    return NIGHT_AMBIENT_LIGHT;
}

const std::vector<PointLight>& Scene::pointLights() const {
    return pointLightList;
}

const std::vector<SpotLight>& Scene::spotLights() const {
    return spotLightList;
}

void Scene::toggleSun() {
    sun.setEnabled(!sun.isEnabled());
}

void Scene::toggleCeilingLamp(int head) {
    SpotLight& spot = spotLightList.at(static_cast<size_t>(head));
    spot.setEnabled(!spot.isEnabled());
}

void Scene::cycleCeilingLampColor() {
    lampColorIndex = (lampColorIndex + 1) % std::size(LAMP_COLORS);
    for (SpotLight& spot : spotLightList) {
        spot.setColor(LAMP_COLORS[lampColorIndex]);
    }
}

void Scene::changeCurtainDensity(float delta) {
    curtainDensity = glm::clamp(curtainDensity + delta, 0.0f, 1.0f);
    CurtainLook look = curtainLook(curtainDensity);
    curtain->setSeeThrough(look.opacityScale, look.translucency);
}

void Scene::toggleLampSwing() {
    lampSwinging = !lampSwinging;
}

// Turns each lamp head to its swing angle at the current swing time and moves its spot light with it.
void Scene::update(float deltaTime) {
    if (!lampSwinging) {
        return;
    }
    lampSwingTime += deltaTime;
    const float headCount = static_cast<float>(std::size(LAMP_HEADS));
    for (size_t i = 0; i < std::size(LAMP_HEADS); ++i) {
        const float phase = glm::two_pi<float>() * static_cast<float>(i) / headCount;
        const float wave = glm::two_pi<float>() * lampSwingTime / LAMP_SWING_PERIOD;
        const float angle = LAMP_SWING_AMPLITUDE * std::sin(wave + phase);
        ceilingLamp->swingHead(i, angle);
        spotLightList[i].aim(CeilingLamp::lightPosition(LAMP_RAIL_Z, LAMP_HEADS[i], angle),
                             CeilingLamp::lightDirection(LAMP_RAIL_Z, LAMP_HEADS[i], angle));
    }
}

// The LEDs are switched together: all get the opposite of the first one's state,
// so they never get out of step.
void Scene::toggleShelfLights() {
    if (pointLightList.empty()) {
        return;
    }
    const bool enabled = !pointLightList.front().isEnabled();
    for (PointLight& led : pointLightList) {
        led.setEnabled(enabled);
    }
}

// Loads assets/textures/<fileName> once; later calls return the same texture (wrap is used on the first load).
const Texture& Scene::loadTexture(const std::string& fileName, Texture::Wrap wrap) {
    // try_emplace constructs the Texture in place, and only if the name is not in the map yet
    auto entry = textures.try_emplace(fileName, ASSETS_DIR "textures/" + fileName, wrap).first;
    return entry->second;
}
