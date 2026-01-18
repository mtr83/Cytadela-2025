#!/bin/bash
# Cytadela 2025 Build Script
# Builds the game and copies HD textures to the app bundle
# Updated for SDL2

set -e

PROJECT_DIR="/Volumes/T7/Development/Cytadela"
APP_BUNDLE="$PROJECT_DIR/Cytadela2025.app"
SRC_DIR="$PROJECT_DIR/src"

echo "=== Cytadela 2025 Build Script (SDL2) ==="
echo ""

# SDL2 flags
SDL2_CFLAGS=$(sdl2-config --cflags)
SDL2_LIBS=$(sdl2-config --libs)

# Step 1: Compile all source files
echo "[1/4] Compiling source files..."
cd "$SRC_DIR"
# Compile all .cpp files including subdirectories (full rebuild)
find . -name "*.cpp" -not -name "._*" | while read f; do
    g++ -g -O0 $SDL2_CFLAGS \
        -I/Applications/VLC.app/Contents/MacOS/include -I. -I./cmf -I./3Dg \
        -c "$f" -o "$(basename "${f%.cpp}.o")" 2>&1 | grep -E "error:" || true
done

# Step 2: Link
echo "[2/4] Linking..."
g++ -g -O0 -framework OpenGL -framework CoreFoundation \
    -L/Applications/VLC.app/Contents/MacOS/lib \
    -o cytadela *.o \
    $SDL2_LIBS -lSDL2_mixer -lvlc

# Step 3: Copy to app bundle
echo "[3/4] Copying to app bundle..."
cp -f cytadela "$APP_BUNDLE/Contents/MacOS/cytadela.bin"
install_name_tool -add_rpath "/Applications/VLC.app/Contents/MacOS/lib" \
    "$APP_BUNDLE/Contents/MacOS/cytadela.bin" 2>/dev/null || true

# Step 4: Copy HD textures if they exist
echo "[4/4] Copying HD textures..."
HD_TEX_SRC="$PROJECT_DIR/data/tex_hd"
HD_TEX_DST="$APP_BUNDLE/Contents/Resources/tex_hd"

if [ -d "$HD_TEX_SRC" ]; then
    mkdir -p "$HD_TEX_DST"
    # Copy all HD texture files (*.far) recursively
    if [ "$(find "$HD_TEX_SRC" -name '*.far' 2>/dev/null | head -1)" ]; then
        # Copy root-level .far files
        cp -f "$HD_TEX_SRC"/*.far "$HD_TEX_DST/" 2>/dev/null || true
        # Copy fonts subdirectory if it exists
        if [ -d "$HD_TEX_SRC/fonts" ]; then
            mkdir -p "$HD_TEX_DST/fonts"
            cp -f "$HD_TEX_SRC/fonts"/*.far "$HD_TEX_DST/fonts/" 2>/dev/null || true
            echo "  Copied HD fonts to app bundle"
        fi
        echo "  Copied HD textures to app bundle:"
        find "$HD_TEX_DST" -name "*.far" -exec ls -lh {} \; 2>/dev/null | awk '{print "    " $NF " (" $5 ")"}'
    else
        echo "  No HD .far files found in $HD_TEX_SRC"
        echo "  Generate them with: python3 tools/upscale_textures.py --archives Gfx.far Menu.far --scale 4 --local"
    fi
else
    echo "  No HD textures directory found at $HD_TEX_SRC"
    echo "  Generate them with: python3 tools/upscale_textures.py --archives Gfx.far Menu.far --scale 4 --local"
fi

# Step 5: Bundle dependencies
echo "[5/5] Bundling dependencies..."
"$PROJECT_DIR/bundle_dependencies.sh" "$APP_BUNDLE"

# Clean up macOS resource forks
find "$APP_BUNDLE" -name "._*" -delete 2>/dev/null || true

# Re-sign
echo ""
echo "Signing app bundle..."
codesign --force --deep --sign - "$APP_BUNDLE"

echo ""
echo "✅ Build complete: $APP_BUNDLE"
echo ""
echo "HD textures location: $HD_TEX_DST"
