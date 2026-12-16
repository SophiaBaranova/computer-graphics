# Virtual Room

Interactive 3D living room rendered with C++ and OpenGL 3.3 Core Profile.
Reference image: `reference.jpg`.

## Features

- 1280×720 window (also its minimum size) opened in the top-right corner of the screen, so the console with the controls stays visible, title "Баранова Софія ІТ-31.1";
- background seen through the room's open front: warm beige by day, dusky blue at night;
- main loop with `deltaTime`;
- control keys printed to the console;
- GLSL shaders loaded from `assets/shaders/` (lit: Blinn–Phong over diffuse texture × color, with alpha blending or cut-out; unlit: color as is, for the glowing lamp lenses and the outdoor view);
- multi-layer texturing: a height map as a second layer on the wood panel, the wood floor, bouclé and the jute carpet — bump lighting (normals tilted by the height slope, no tangents) and darker low places in ambient light;
- lighting: warm ambient + daylight from the window side (directional light); with the daylight off the ambient light drops to a dim, slightly blue night level; each material has its own shininess, so the floor has a soft sheen and the plaster stays matte;
- lamps: a black ceiling track lamp with three identical spot heads (spotlights with a soft-edged cone and distance falloff) aimed at the left sofa module, the side table and the armchair; a lens glows in its light's color while its head is on; the lamp color cycles through three presets (warm white, olive, warm pink) for all heads at once; the heads swing slowly along the rail (±15°, 4 s per swing, out of step with each other) and their light spots move with them; a warm lit line under each niche shelf (LED strip lights: light from the nearest point of a segment, fading within about 20 cm); each light group is switched by its own key;
- free-fly camera: keyboard movement scaled by `deltaTime`, mouse look, zoom 20°–75°;
- room 6 × 5 × 2.8 m (1 unit = 1 m), open at the front like a stage set: wood floor, plaster walls, wood ceiling (diffuse textures, tiled by real-world size, mipmapped); the shell has thickness — plaster outer faces and plaster strips on the cut edges at the open front;
- scene made of objects (each a list of mesh parts with a material), drawn by the renderer with a depth test;
- soft furniture built from rounded boxes, rounded slabs, cylinders and spheres: round jute carpet with the weave following the circles, pressed under the furniture standing on it; two-module olive sofa with a ball pillow, bouclé armchair on a dark-wood base;
- tables: polished marble coffee table with a sharp-edged top of two connected circles on two drum legs, dark-wood side table: a dome top on a round leg twice its height (lathe meshes: surfaces of revolution of a profile);
- wall details: planked walnut panel recessed into the left of the back wall; arched niche in the plaster (its inside a shade darker, as if shadowed) with three dark-wood shelves and books (standing rows and lying stacks; sheet edges textured on the page blocks), one more book on the coffee table; the back wall is thick, flat from outside;
- window: a large three-pane window in the right wall with a dark-wood frame and see-through glass (a faint smudged texture with alpha); behind it, a wide outdoor photo 0.8 m outside, so the view shifts a little when walking; the day photo shows with the daylight on, the night photo with it off;
- transparency: transparent parts are drawn last, sorted far to near and blended over the scene; lamp highlights stay bright on the nearly clear glass;
- imported glTF models (loaded with Assimp, each prepared in Blender at its real size): a palm in a pot in front of the niche; a bouquet of flowers in a glossy black vase on the coffee table; a snake plant on the top shelf, its leaves cut out of a texture by alpha; an elephant and a frog statuette on the lower shelves; a sheer curtain on a dark-wood rod across the whole window — see-through, glowing when the daylight shines through it, its folds blended in the right order; its fabric density changes gradually while `T` is held with `+` / `-` (from sheer through medium to dense);
- the camera starts in front of the room's open side, with the whole room in view.

## Controls

| Key | Action |
|---|---|
| `W` `A` `S` `D` | move |
| `Space` / `Left Ctrl` | up / down |
| Mouse | look around |
| Wheel, `+` / `-` | zoom in / out |
| `Tab` | release / capture mouse |
| `1` | daylight on / off (day / night view) |
| `2` `3` `4` | ceiling lamp heads on / off (left to right) |
| `5` | shelf lights on / off |
| `L` | ceiling lamp color: warm white → olive → warm pink (all heads) |
| `M` | ceiling lamp heads swing: stop / resume |
| `T` + `+` / `T` + `-` (hold) | curtain more / less opaque (gradually) |
| `Esc` | exit |

The mouse cursor is captured on start. Press `Tab` to release it, e.g. to take a screenshot with `PrtSc` or to move the window; press `Tab` again to resume mouse look.

## Requirements

- CMake ≥ 3.16
- C++17 compiler (GCC, Clang or MSVC)
- Linux: X11 development packages

  ```
  sudo apt install cmake xorg-dev
  ```

- Windows: Visual Studio 2019 or newer with "Desktop development with C++"

All libraries are included in `external/`, no download is needed. The first build also compiles Assimp and takes a few minutes.

## Build and run

### Linux

```
cmake -S . -B build -DGLFW_BUILD_WAYLAND=OFF
cmake --build build
./VirtualRoom
```

`-DGLFW_BUILD_WAYLAND=OFF` builds GLFW with X11 only (it also works on Wayland desktops via XWayland). Without it, the Wayland development packages are required: `libwayland-dev libxkbcommon-dev wayland-protocols`.

### Windows

From the Developer Command Prompt:

```
cmake -S . -B build
cmake --build build --config Release
VirtualRoom.exe
```

The executable is placed in the repository root and loads `assets/` relative to the working directory, so start it from the root (a double-click does that). It links the MSVC runtime statically: to run it on another PC, copy `VirtualRoom.exe` together with the `assets/` folder.

## Project structure

```
├── CMakeLists.txt
├── reference.jpg           # target look of the scene
├── assets/
│   ├── shaders/            # GLSL shaders (lit.vert/.frag — Blinn–Phong; unlit.vert/.frag — lamp lenses, outdoor view)
│   ├── models/             # glTF models (.gltf + .bin + textures): tree (palm), flowers (bouquet), potted_plant (snake plant), curtain, elephant, frog
│   └── textures/           # diffuse maps (wood_floor, plaster, wood_ceiling, wood_panel, jute, fabric_olive, boucle, dark_wood, marble, book_pages,
│                           # outdoor_day, outdoor_night), glass.png (with alpha) and height maps (wood_floor_height, wood_panel_height, boucle_height, jute_height)
├── external/
│   ├── assimp/             # Assimp 6.0.2 — glTF model loading (static, glTF importer only)
│   ├── glad/               # OpenGL 3.3 Core loader (generated by glad 0.1.36)
│   ├── glfw/               # GLFW 3.4 — window, context, input
│   ├── glm/                # GLM 1.0.1 — math (header-only)
│   └── stb/                # stb_image 2.30 — image loading (single header)
└── src/
    ├── main.cpp            # entry point, error reporting
    ├── Application.h/.cpp  # main loop, deltaTime, input, console controls
    ├── Window.h/.cpp       # GLFW window, OpenGL context, mouse, scroll and key-press input
    ├── Camera.h/.cpp       # free-fly camera with zoom
    ├── Shader.h/.cpp       # GLSL program loading and uniforms
    ├── Mesh.h/.cpp         # vertex layout, geometry on the GPU
    ├── MeshFactory.h/.cpp  # procedural meshes (box, plane, cylinder, sphere, rounded box/slab, concentric disk, lathe, arch)
    ├── Texture.h/.cpp      # 2D texture loaded from JPG/PNG (repeat or mirrored repeat)
    ├── Material.h          # surface parameters of a part (color, diffuse map, height map, tiling, shininess, opacity and alpha mode, translucency, lit, glowing or outdoor view)
    ├── Model.h/.cpp        # glTF model loaded by Assimp: meshes with their materials and textures
    ├── Light.h/.cpp        # light base class, directional, point (or strip) and spot lights
    ├── SceneObject.h/.cpp  # base class: object made of mesh parts
    ├── Scene.h/.cpp        # owns shared meshes, textures, the room objects and lights
    ├── Renderer.h/.cpp     # clears the frame, draws the opaque parts, the glowing lenses and outdoor view, then the glass and the curtain
    └── objects/
        ├── Room.h/.cpp     # floor, walls, ceiling, wood panel, niche
        ├── Carpet.h/.cpp   # round jute rug: concentric bands, pressed under the furniture
        ├── Sofa.h/.cpp     # olive sofa: rounded seats and backrests
        ├── Pillow.h/.cpp   # bouclé ball pillow
        ├── Armchair.h/.cpp # bouclé armchair on a wooden plinth
        ├── CoffeeTable.h/.cpp # marble table: two-circle top on two drum legs
        ├── SideTable.h/.cpp # dark-wood side table: dome top on a round leg
        ├── Bookshelf.h/.cpp # dark-wood shelves in the niche
        ├── Book.h/.cpp     # book: covers, spine and a page block
        ├── CeilingLamp.h/.cpp # track lamp: rail and aimed, swinging spot heads with lenses
        ├── WindowFrame.h/.cpp # window: dark-wood frame, glass, day / night outdoor photo
        ├── ImportedObject.h/.cpp # room object loaded from a glTF model (plants, statuettes, curtain)
        ├── Backrest.h/.cpp # backrest outline shared by the sofa and the armchair
        ├── Arc.h/.cpp      # elliptic arcs for lathe profiles and table outlines
        ├── Footprint.h     # outline an object stands on (presses the carpet)
        ├── Niche.h         # size of the arched niche (Room, Bookshelf, Scene)
        └── WindowOpening.h # size of the window opening (Room, WindowFrame, Scene)
```

## Credits

Textures:

| File | Source |
|---|---|
| `assets/textures/wood_floor.jpg` | [Wood Floor Ash](https://www.poliigon.com/texture/ash-wood-board-texture-light-beige/4186) — Poliigon (base color, 1K) |
| `assets/textures/wood_floor_height.png` | [Wood Floor Ash](https://www.poliigon.com/texture/ash-wood-board-texture-light-beige/4186) — Poliigon (displacement, 1K); high-passed and leveled |
| `assets/textures/wood_ceiling.jpg` | [Wood 044](https://ambientcg.com/view?id=Wood044) — ambientCG (color map, 1K) |
| `assets/textures/plaster.jpg` | [Pinterest pin](https://pin.it/7zrnbMX2B) — original source unknown; cropped to a square, brightness evened out and edges blended to tile seamlessly |
| `assets/textures/jute.jpg` | [Softer Than Sisal](https://www.uniquecarpetsltd.com/product/softer-than-sisal) — Unique Carpets product photo, license unknown |
| `assets/textures/jute_height.png` | made from `jute.jpg`: gray, softened, high-passed, leveled |
| `assets/textures/fabric_olive.jpg` | [Byzantina](https://brentanofabrics.com/product/byzantina/) — Brentano product photo, license unknown; cropped to a square |
| `assets/textures/boucle.jpg` | [Cream boucle](https://www.meshy.ai/textures/fabric/cream-boucle) — Meshy, CC0 (color, 1K) |
| `assets/textures/boucle_height.png` | [Cream boucle](https://www.meshy.ai/textures/fabric/cream-boucle) — Meshy, CC0 (color, 1K); gray, high-passed, leveled |
| `assets/textures/dark_wood.jpg` | [Wood 066](https://ambientcg.com/view?id=Wood066) — ambientCG (color map, 1K) |
| `assets/textures/marble.jpg` | [Marble 014](https://ambientcg.com/view?id=Marble014) — ambientCG (color map, 1K) |
| `assets/textures/book_pages.jpg` | [Pinterest pin](https://www.pinterest.com/pin/410812797287014173/) — original source unknown; turned 90°, gray, brightness evened out |
| `assets/textures/wood_panel.jpg` | [Plank Flooring 04](https://polyhaven.com/a/plank_flooring_04) — Poly Haven, CC0 (diffuse, 1K) |
| `assets/textures/wood_panel_height.png` | [Plank Flooring 04](https://polyhaven.com/a/plank_flooring_04) — Poly Haven, CC0 (displacement, 1K) |
| `assets/textures/glass.png` | generated: pale neutral gray with tileable smudges in the alpha channel (alpha 0.20–0.45) |
| `assets/textures/outdoor_day.jpg` | [Photo by Alessandro Matonti](https://unsplash.com/photos/a-grassy-hill-with-trees-on-it-n_Oi9drO6RA?utm_source=unsplash&utm_medium=referral&utm_content=creditShareLink) — Unsplash License; resized to 4500 × 3000 |
| `assets/textures/outdoor_night.jpg` | made from `outdoor_day.jpg` with ChatGPT (night version of the same view); upscaled 4× with [Upscayl](https://upscayl.org) (standard model), resized to the day photo's size |

Models (from Sketchfab; scaled, re-centered and simplified in Blender, unused texture maps removed):

| Folder | Source |
|---|---|
| `assets/models/tree/` | ["Palm Plant"](https://skfb.ly/6VsxQ) by SomeKevin — [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `assets/models/flowers/` | ["flowers with the vase"](https://sketchfab.com/3d-models/flowers-with-the-vase-0f58352d377840cdbeef0bd71b24aff6) by Musaev H.N. — [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `assets/models/potted_plant/` | ["potted_plant"](https://skfb.ly/oMMFM) by Chen CheHsuan — [CC BY-NC 4.0](http://creativecommons.org/licenses/by-nc/4.0/) (non-commercial use only) |
| `assets/models/curtain/` | ["curtain"](https://skfb.ly/oMG8J) by rebuilderai — [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/); widened to two panels, a rod with finials added (textured with `dark_wood.jpg`) |
| `assets/models/elephant/` | ["Elephant statuette"](https://skfb.ly/owBVW) by Emm — [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `assets/models/frog/` | ["Small Frog Statuette"](https://skfb.ly/oPMHT) by Martin Teichmann — [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
