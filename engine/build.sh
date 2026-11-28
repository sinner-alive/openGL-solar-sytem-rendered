#!/bin/bash
# ============================================================
#  CosmosEngine — build.sh
#  One-shot build + run for macOS / Apple M2
# ============================================================
set -e
cd "$(dirname "$0")"

# ── Colours ─────────────────────────────────────────────────
RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'; NC='\033[0m'

banner() { echo -e "${GREEN}[CosmosEngine] $1${NC}"; }
warn()   { echo -e "${YELLOW}[WARNING] $1${NC}"; }
fail()   { echo -e "${RED}[ERROR] $1${NC}"; exit 1; }

banner "🌌 CosmosEngine Build Script"
echo ""

# ── Check dependencies ───────────────────────────────────────
command -v cmake  &>/dev/null || fail "cmake not found. Run: brew install cmake"
command -v pkg-config &>/dev/null || fail "pkg-config not found. Run: brew install pkg-config"
pkg-config --exists glfw3 || fail "glfw3 not found. Run: brew install glfw"

banner "✅ Dependencies OK"

# ── CMake configure + build ──────────────────────────────────
BUILD_DIR="build_release"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

banner "⚙️  Configuring CMake..."
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -Wno-dev \
    2>&1 | tail -5

CORES=$(sysctl -n hw.logicalcpu)
banner "🔨 Building with $CORES cores..."
cmake --build . --config Release -j"$CORES"

banner "🚀 Launching CosmosEngine..."
echo ""
echo "  Controls:"
echo "    Mouse drag  — orbit/pan camera"
echo "    Scroll      — zoom"
echo "    SPACE       — pause/resume"
echo "    ↑/↓         — time ×2 / ÷2"
echo "    1/2/3       — switch scene"
echo "    R           — reset"
echo "    F           — fly to black hole"
echo "    ESC         — quit"
echo ""

./CosmosEngine
