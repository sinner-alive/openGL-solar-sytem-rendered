# CosmosEngine

A real-time 3D celestial rendering and orbital mechanics engine built in C++17 with OpenGL 4.1 Core Profile, GLFW, GLAD, GLM, Assimp, and Dear ImGui. It simulates Newtonian orbital motion and axial rotation in high-precision `double` SI units, scales celestial bodies by exact physical ratios, and renders an emissive Sun alongside lit orbiting bodies using separate GLSL shader programs.

## Features

- **Newtonian Orbital & Axial Physics (`Object` / `solar_physics.hpp`):** Computes gravitational acceleration ($\mathbf{a} = -GM\mathbf{r}/r^3$), orbital velocity ($v = \sqrt{GM/r}$), time-stepped integration, axial tilt (such as Earth's $23.44^\circ$), and self-axis spin in `double` precision using SI units (`m`, `kg`, `s`, $G = 6.67430 \times 10^{-11}\,\text{m}^3\,\text{kg}^{-1}\,\text{s}^{-2}$).
- **Exact Physical Ratios & Render Scaling:** Preserves true diameter and mass proportions—such as the ~109.3:1 Sun-to-Earth diameter ratio—and converts `double` SI simulation state into `float` OpenGL transform matrices (`Translate` -> `Tilt` -> `Spin` -> `Scale`).
- **Separate GLSL Shader Pipelines:** Uses dedicated vertex and fragment shaders for the emissive Sun (`sunvert.glsl` / `sunfrag.glsl`) and lit orbiting bodies (`planetvert.glsl` / `planetfrag.glsl`) driven by per-body `model`, `view`, `projection`, and lighting uniforms.
- **Assimp Model & Texture Loading:** Loads `.glb`/`.gltf`, `.obj`, and other Assimp-supported meshes and surface maps, with bounding-box inspection for native model dimensions.
- **Free-Fly Camera & Dear ImGui UI:** Provides mouse look, scroll-wheel FOV zoom, keyboard movement, and Dear ImGui controls with cursor toggling.

## Requirements

- **CMake** 3.20 or newer
- **C++17 compiler** (such as Apple Clang / `clang++`)
- **OpenGL** 4.1+
- **pkg-config**, **GLFW 3**, **GLM**, and **Assimp** (installed via Homebrew on macOS or your system package manager)
- **GLAD** and **Dear ImGui** included under `engine/`

On macOS with Homebrew:

```sh
brew install pkg-config glfw glm assimp
```

## Build and Run

Configure and build from the repository root (`cosmos engine/`):

```sh
cmake -S engine -B engine/build
cmake --build engine/build
```

Run the compiled executable from `engine/` so relative shader and asset paths resolve cleanly:

```sh
cd engine
./build/opengl
```

*(If your `CMakeLists.txt` defines a custom target or binary name, build and run that target name instead.)*

## Controls

| Input | Action |
| --- | --- |
| Mouse movement | Look around |
| Scroll wheel | Adjust camera field of view |
| `W` / `A` / `S` / `D` | Move camera forward / left / backward / right |
| `Q` / `E` | Move camera down / up |
| `Left Shift` | Move faster |
| `Tab` | Toggle mouse capture / UI interaction |
| `Escape` | Close the window |

## Project Layout

```text
CosmosEngine/
├── engine/
│   ├── src/          # Main loop, physics stepping, transforms, and draw calls
│   ├── include/      # Physics headers, Camera, Shader, Model, Mesh, and stb_image
│   ├── shaders/      # GLSL vertex and fragment shaders (Sun and planets)
│   ├── glad/         # GLAD OpenGL loader
│   ├── imgui/        # Dear ImGui sources and GLFW/OpenGL3 backends
│   └── build/        # CMake out-of-source build directory (gitignored)
└── models/         # 3D celestial models (.glb / .gltf / textures)
```

## Physics & Precision Notes

- Keep orbital positions, velocities, masses, and `deltaTime` in `double` SI units to avoid 32-bit `float` precision loss across astronomical distances.
- Cast `double` world positions to `float` only when constructing `glm::mat4` model matrices, and apply `glm::rotate` (`Tilt` then `Spin`) before `glm::scale` and after `glm::translate`.