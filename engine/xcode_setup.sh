#!/bin/bash
# ============================================================
#  CosmosEngine — xcode_setup.sh
#  Generates an Xcode project and opens it
# ============================================================
set -e
cd "$(dirname "$0")"

GREEN='\033[0;32m'; NC='\033[0m'
ok() { echo -e "${GREEN}✅ $1${NC}"; }

echo "🌌 CosmosEngine — Xcode Project Generator"
echo ""

# Check prerequisites
command -v cmake     &>/dev/null || { echo "Install cmake:      brew install cmake";      exit 1; }
command -v pkg-config&>/dev/null || { echo "Install pkg-config: brew install pkg-config"; exit 1; }
pkg-config --exists glfw3        || { echo "Install GLFW:       brew install glfw";        exit 1; }
ok "Dependencies found"

# Create Xcode build folder
XBUILD="xcode_build"
rm -rf "$XBUILD"
mkdir  "$XBUILD"
cd     "$XBUILD"

echo ""
echo "⚙️  Generating Xcode project..."
cmake .. -G Xcode \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
    -Wno-dev

ok "Xcode project generated in $XBUILD/"
echo ""
echo "📂 Opening Xcode..."
open CosmosEngine.xcodeproj

echo ""
echo "Inside Xcode:"
echo "  1. Select the 'CosmosEngine' scheme (top left)"
echo "  2. Destination: My Mac"
echo "  3. Press ⌘R to build and run"
echo ""
echo "Tip: Set Build Configuration to 'Release' for full M2 performance."
