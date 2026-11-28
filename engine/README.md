# 🌌 CosmosEngine — Real-Time Simulated Universe

A C++20 universe simulator featuring N-body gravity, stellar evolution,
black hole physics, procedural galaxy generation, and AI civilisations.
Built for **macOS / Apple M2** with OpenGL 4.1 + GLFW.

---

## 📦 Prerequisites

### 1 — Xcode Command Line Tools
```bash
xcode-select --install
```

### 2 — Homebrew (if not installed)
```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### 3 — Dependencies
```bash
brew install cmake glfw pkg-config
```

---

## 🔨 Build (Command Line)

```bash
cd CosmosEngine

# Create build directory and generate Xcode project
mkdir build && cd build
cmake .. -G Xcode -DCMAKE_BUILD_TYPE=Release

# Open in Xcode
open CosmosEngine.xcodeproj

# — OR — build directly from terminal
cmake --build . --config Release -j$(sysctl -n hw.logicalcpu)

# Run
./Release/CosmosEngine
```

---

## 🖥️ Open in Xcode (Recommended on M2)

```bash
cd CosmosEngine
mkdir xbuild && cd xbuild
cmake .. -G Xcode
open CosmosEngine.xcodeproj
```

Inside Xcode:
1. Select the **CosmosEngine** scheme
2. Set destination to **My Mac**
3. Press **⌘R** to build and run

> ⚠️ If Xcode shows "OpenGL deprecated" warnings, they are suppressed via
> `GL_SILENCE_DEPRECATION` in CMakeLists.txt. OpenGL 4.1 works fine on macOS.

---

## 🎮 Controls

| Key / Mouse        | Action                              |
|--------------------|-------------------------------------|
| **Left drag**      | Orbit camera around target          |
| **Right drag**     | Pan camera                          |
| **Scroll wheel**   | Zoom in / out                       |
| **Space**          | Pause / Resume simulation           |
| **↑ / ↓**          | Speed up / slow down time           |
| **1**              | Scene: Galaxy Cluster               |
| **2**              | Scene: Black Hole Collision         |
| **3**              | Scene: AI Civilisations             |
| **R**              | Reset current scene                 |
| **F**              | Fly camera to nearest black hole    |
| **G**              | Toggle reference grid               |
| **D**              | Toggle dark matter visibility       |
| **B**              | Toggle bloom post-processing        |
| **ESC**            | Quit                                |

---

## 🏗️ Project Structure

```
CosmosEngine/
├── CMakeLists.txt
├── include/
│   ├── core/
│   │   └── Engine.hpp          ← Top-level orchestrator
│   ├── physics/
│   │   ├── Body.hpp            ← Universal body struct
│   │   ├── Octree.hpp          ← Barnes-Hut tree
│   │   └── PhysicsEngine.hpp   ← N-body + stellar evolution
│   ├── rendering/
│   │   ├── Camera.hpp          ← Arcball / fly camera
│   │   └── Renderer.hpp        ← OpenGL 4.1 particle renderer
│   ├── ai/
│   │   └── AIEngine.hpp        ← GA-driven civilisations
│   ├── procedural/
│   │   └── ProceduralGen.hpp   ← Perlin noise + galaxy layout
│   └── utils/
│       └── MathUtils.hpp       ← Vec3, Mat4, Color, helpers
└── src/
    ├── main.cpp
    ├── core/Engine.cpp
    ├── physics/
    │   ├── Octree.cpp
    │   └── PhysicsEngine.cpp
    ├── rendering/
    │   ├── Camera.cpp
    │   └── Renderer.cpp
    ├── ai/AIEngine.cpp
    └── procedural/ProceduralGen.cpp
```

---

## 🧠 Architecture

```
Engine (main loop)
│
├── PhysicsEngine
│   ├── BarnesHutTree (O(n log n) gravity)
│   ├── Leapfrog integrator (multithreaded)
│   ├── Stellar evolution FSM
│   │     GasCloud → Protostar → MainSequence
│   │     → RedGiant → Supernova → NeutronStar / BlackHole
│   └── Merger detection
│
├── Renderer (OpenGL 4.1)
│   ├── GPU particle batch (VAO/VBO)
│   ├── GLSL shaders (star glow, bloom)
│   ├── Framebuffer → bright-pass → composite
│   └── Accretion disk rendering
│
├── AIEngine
│   ├── Civilisation FSM
│   │     Emerging → Spacefaring → Interstellar → Dying
│   ├── Genetic Algorithm (genome crossover + mutation)
│   ├── Expansion / war logic
│   └── Diplomacy (neutral / allied / at war)
│
└── ProceduralGen
    ├── Perlin noise (3D fractal)
    ├── Large-scale structure (filaments + voids)
    └── Planetary system generator (Titius-Bode spacing)
```

---

## ⚙️ Key Algorithms

### Barnes–Hut  (O(n log n) gravity)
```
θ = 0.7   ← opening angle
For each body:
  Walk octree:
    If node is leaf OR (s/d < θ):
      Apply gravity from node's centre-of-mass
    Else:
      Recurse into 8 children
```

### Leapfrog (Symplectic integrator)
```
v(t+½)  = v(t)   + a(t)   × dt/2    ← kick
x(t+1)  = x(t)   + v(t+½) × dt      ← drift
a(t+1)  = f( x(t+1) )               ← force
v(t+1)  = v(t+½) + a(t+1) × dt/2   ← kick
```
Energy-conserving over long simulations.

### Stellar Mass → Lifespan
```
lifespan (Myr) = 10,000 × M^(-2.5)

Example:
  1 M☉  → 10,000 Myr (10 Gyr)   ← our Sun
  10 M☉ →    32 Myr
  50 M☉ →     1.1 Myr
```

### GA Genome Fitness
```
fitness = techResearchRate × 0.4
        + adaptability     × 0.3
        + cooperativity    × 0.2
        + expansionRate    × 0.1
```

---

## 🚀 Development Roadmap

| Phase | Feature                        | Status |
|-------|-------------------------------|--------|
| 1     | N-body physics + rendering     | ✅     |
| 2     | 3D camera + galaxy spawn       | ✅     |
| 3     | Barnes-Hut + multithreading    | ✅     |
| 4     | Black holes + accretion disk   | ✅     |
| 5     | Star lifecycle + supernovas    | ✅     |
| 6     | AI civilisations + GA          | ✅     |
| 7     | Metal GPU compute (optional)   | 🔲     |
| 8     | ImGui debug overlay            | 🔲     |
| 9     | Gravitational lensing shader   | 🔲     |
| 10    | Save / load universe state     | 🔲     |

---

## 🔭 Extending the Engine

### Add gravitational lensing
In `Renderer.cpp`, add a ray-bending pass in `renderBlackHoleLensing()`:
```glsl
// In lensing fragment shader:
vec2 offset = bhPos - fragPos;
float r     = length(offset);
float bend  = schwarzschildR / (r * r);
uv         += normalize(offset) * bend;
fragColor   = texture(uScene, uv);
```

### Add Metal compute for physics
Replace `PhysicsEngine::buildTree()` + `integrateLeapfrog()` with
a Metal compute shader dispatching one thread per body.
Dispatch size: `MTLSize{(N+63)/64, 1, 1}` with threadgroup `{64,1,1}`.

### Add ImGui HUD
```bash
brew install imgui   # or add as submodule
```
Add `imgui_impl_glfw.cpp` + `imgui_impl_opengl3.cpp` to sources,
call `ImGui::Begin("Cosmos HUD")` inside `Engine::render()`.

---

## 📐 Physics Units (Internal)

| Quantity     | Unit                    |
|--------------|------------------------|
| Distance     | Arbitrary sim units (≈ AU) |
| Mass         | Solar masses (M☉)       |
| Time         | 1 tick ≈ 1,000 years    |
| Temperature  | Kelvin                  |
| G            | 1.0 (normalised)        |

---

## 🐛 Troubleshooting

**GLFW not found:**
```bash
brew install glfw
export PKG_CONFIG_PATH="/opt/homebrew/lib/pkgconfig:$PKG_CONFIG_PATH"
```

**OpenGL errors on macOS:**
Make sure `GL_SILENCE_DEPRECATION` is defined (it is in CMakeLists.txt).
macOS caps at OpenGL 4.1 — do not use 4.2+ features.

**Slow with many bodies:**
Reduce `numStars` in `setupGalaxyScene()` or increase `theta_` in
`BarnesHutTree` (0.9 = faster, less accurate).

**Blank window:**
Check shader compile errors in stderr — they print to Xcode console.

---

## 📚 References

- Barnes & Hut (1986) — *A hierarchical O(n log n) force calculation algorithm*
- Leapfrog / Verlet integration — *Numerical Recipes in C++*
- Salpeter IMF (1955) — stellar mass distribution
- Holland (1975) — *Adaptation in Natural and Artificial Systems* (GA)
- Perlin (1985) — *An Image Synthesizer*
