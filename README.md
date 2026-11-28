# CosmosEngine

A real-time 3D orbital mechanics and celestial rendering engine built in C++17 with OpenGL 4.1 Core Profile, GLFW, GLAD, GLM, Assimp, and Dear ImGui. Built on macOS (`clang++`) around Newtonian gravity, exact physical ratios, separate emissive and lit GLSL shaders, and clean model and camera transformations.

## Features

- **Newtonian Orbital & Spin Physics (`Object` class):** Computes gravitational acceleration, circular orbital velocity ($v = \sqrt{\frac{GM}{r}}$ or two-body circular velocity), time-stepped trajectories, axial tilt, and self-axis rotation in `double` precision using SI units before converting coordinates to `float` for OpenGL matrices.
- **Exact Mass, Distance & Size Ratios:** Preserves true physical ratios—including the ~109.3:1 Sun-to-Earth diameter ratio, exact mass proportions, and configurable render-unit scaling (`metersPerRenderUnit`) so orbital math remains accurate while camera framing stays practical.
- **Separate GLSL Shader Programs:** Uses dedicated vertex and fragment shaders for an emissive, unlit Sun and lit orbiting bodies (Earth and other celestial meshes) driven by per-object `model` matrices (`translate` -> `tilt` -> `spin` -> `scale`), `view`, `projection`, and lighting uniforms.
- **3D Model & Texture Loading via Assimp:** Loads `.glb`/`.gltf`, `.obj`, and other Assimp-supported meshes and textures, with bounding-box checks for native model dimensions.
- **Free-Fly Camera & Dear ImGui UI:** Supports mouse look, scroll-wheel FOV adjustment, keyboard movement, and Dear ImGui controls with cursor toggling.

## Requirements

- **CMake** 3.20 or newer
- **C++17 Compiler** (e.g., Apple Clang / `clang++`)
- **OpenGL** 4.1+
- **GLFW 3**, **GLM**, and **Assimp** (installed via Homebrew on macOS or your system package manager)
- **GLAD** and **Dear ImGui** included under `engine/`

## Build and Run

Run the build from the `engine` directory:

```sh
cd engine
cmake -S . -B build
cmake --build build
```

Launch the executable from `engine` so relative paths to models, textures, and GLSL shaders resolve cleanly:

```sh
./build/opengl
```

*(If your `CMakeLists.txt` specifies a custom target or binary name, build and run that target name instead.)*

## Controls

| Input | Action |
| --- | --- |
| Mouse movement | Look around |
| Scroll wheel | Adjust camera field of view |
| `W` / `A` / `S` / `D` | Move camera forward / left / backward / right |
| `Q` / `E` | Move camera down / up |
| `Left Shift` | Move faster |
| `Tab` | Toggle mouse capture / UI interaction |
| `Escape` | Close window |

## Project Layout

```text
CosmosEngine/
├── engine/
│   ├── src/          # Main loop, physics stepping, transform & draw calls, UI
│   ├── include/      # Object physics class, Camera, Shader, Model, and ImGui headers
│   ├── shaders/      # Separate GLSL vertex and fragment shaders (Sun and Earth/planets)
│   └── build/        # CMake out-of-source build directory
├── models/         # 3D celestial models (Sun, Earth, Moon, etc.)
└── textures/       # Surface maps and cubemap textures
```

## Scale & Precision Notes

- Keep orbital positions, velocities, masses, and `deltaTime` in `double` SI units (`m`, `kg`, `s`, $G = 6.67430 \times 10^{-11}\,\text{m}^3\,\text{kg}^{-1}\,\text{s}^{-2}$) to prevent 32-bit `float` precision loss over large distances.
- Cast `double` world positions to `float` render coordinates only when building `glm::mat4` model matrices, and place `glm::rotate` before `glm::scale` (after `glm::translate`) so axial tilt and self-rotation apply cleanly around each body's local center.