#!/usr/bin/env bash
# Bundle all dynamic library dependencies into the app bundle
# This makes the app self-contained without requiring Homebrew

set -e

APP_BUNDLE="${1:-Cytadela.app}"
# Support both cytadela and cytadela.bin executables
if [ -f "$APP_BUNDLE/Contents/MacOS/cytadela.bin" ]; then
    EXECUTABLE="$APP_BUNDLE/Contents/MacOS/cytadela.bin"
else
    EXECUTABLE="$APP_BUNDLE/Contents/MacOS/cytadela"
fi
FRAMEWORKS_DIR="$APP_BUNDLE/Contents/Frameworks"

echo "=== Bundling Dependencies ==="
echo "App: $APP_BUNDLE"
echo "Executable: $EXECUTABLE"

# Clear and recreate Frameworks directory
rm -rf "$FRAMEWORKS_DIR"
mkdir -p "$FRAMEWORKS_DIR"

# Track processed libraries using a temp file
PROCESSED_FILE=$(mktemp)
trap "rm -f $PROCESSED_FILE" EXIT

is_processed() {
    grep -q "^$1$" "$PROCESSED_FILE" 2>/dev/null
}

mark_processed() {
    echo "$1" >> "$PROCESSED_FILE"
}

# Search directories for finding libraries
SEARCH_DIRS=(
    "/opt/homebrew/lib"
    "/opt/homebrew/opt/sdl12-compat/lib"
    "/opt/homebrew/opt/sdl2/lib"
    "/opt/homebrew/opt/sdl2_mixer/lib"
    "/opt/homebrew/opt/game-music-emu/lib"
    "/opt/homebrew/opt/libxmp/lib"
    "/opt/homebrew/opt/fluid-synth/lib"
    "/opt/homebrew/opt/libvorbis/lib"
    "/opt/homebrew/opt/flac/lib"
    "/opt/homebrew/opt/mpg123/lib"
    "/opt/homebrew/opt/opusfile/lib"
    "/opt/homebrew/opt/wavpack/lib"
    "/opt/homebrew/opt/opus/lib"
    "/opt/homebrew/opt/libogg/lib"
    "/opt/homebrew/opt/libsndfile/lib"
    "/opt/homebrew/opt/lame/lib"
    "/opt/homebrew/opt/readline/lib"
    "/opt/homebrew/opt/glib/lib"
    "/opt/homebrew/opt/gettext/lib"
    "/opt/homebrew/opt/pcre2/lib"
    "/opt/homebrew/opt/portaudio/lib"
    "/opt/homebrew/Cellar/libvorbis/1.3.7/lib"
    "/Applications/VLC.app/Contents/MacOS/lib"
)

# Function to find a library by name
find_lib() {
    local lib_name="$1"
    # Strip any path prefixes
    lib_name=$(basename "$lib_name")
    
    for dir in "${SEARCH_DIRS[@]}"; do
        if [ -f "$dir/$lib_name" ]; then
            echo "$dir/$lib_name"
            return
        fi
    done
}

# Recursive function to copy a library and all its dependencies
process_lib() {
    local lib_path="$1"
    local lib_name=$(basename "$lib_path")
    local dest="$FRAMEWORKS_DIR/$lib_name"
    
    # Skip if already processed
    if is_processed "$lib_name"; then
        return
    fi
    mark_processed "$lib_name"
    
    if [ ! -f "$lib_path" ]; then
        echo "  Warning: $lib_path not found"
        return
    fi
    
    echo "  Bundling: $lib_name"
    cp -f "$lib_path" "$dest"
    chmod 755 "$dest"
    
    # Get all non-system dependencies from the ORIGINAL library
    local deps=$(otool -L "$lib_path" 2>/dev/null | tail -n +2 | awk '{print $1}' | \
        grep -v "^/System" | grep -v "^/usr/lib" | grep -v "@executable_path" || true)
    
    for dep in $deps; do
        local dep_name=$(basename "$dep")
        
        # Skip self-reference
        if [ "$dep_name" = "$lib_name" ]; then
            continue
        fi
        
        # Find and process the dependency
        local dep_path=""
        if [[ "$dep" == @rpath/* ]] || [[ "$dep" == /opt/homebrew/* ]]; then
            dep_path=$(find_lib "$dep_name")
        fi
        
        if [ -n "$dep_path" ] && [ -f "$dep_path" ]; then
            process_lib "$dep_path"
        fi
    done
}

# Function to relink a single library file
relink_lib() {
    local lib_file="$1"
    
    # Get all dependencies from the bundled copy
    local deps=$(otool -L "$lib_file" 2>/dev/null | tail -n +2 | awk '{print $1}' | \
        grep -v "^/System" | grep -v "^/usr/lib" | grep -v "@executable_path" || true)
    
    for dep in $deps; do
        local dep_name=$(basename "$dep")
        
        # Only relink if we have this library bundled
        if [ -f "$FRAMEWORKS_DIR/$dep_name" ]; then
            install_name_tool -change "$dep" "@executable_path/../Frameworks/$dep_name" "$lib_file" 2>/dev/null || true
        fi
    done
    
    # Update the library's own ID
    local lib_name=$(basename "$lib_file")
    install_name_tool -id "@executable_path/../Frameworks/$lib_name" "$lib_file" 2>/dev/null || true
}

# Known root libraries to bundle
ROOT_LIBS=(
    "/opt/homebrew/opt/sdl12-compat/lib/libSDL-1.2.0.dylib"
    "/opt/homebrew/opt/sdl2_mixer/lib/libSDL2_mixer-2.0.0.dylib"
    "/opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib"
    "/Applications/VLC.app/Contents/MacOS/lib/libvlc.dylib"
    "/Applications/VLC.app/Contents/MacOS/lib/libvlccore.dylib"
)

echo ""
echo "Phase 1: Copying libraries..."

# Process all root libraries (this recursively copies dependencies)
for lib in "${ROOT_LIBS[@]}"; do
    if [ -f "$lib" ]; then
        process_lib "$lib"
    fi
done

echo ""
echo "Phase 2: Relinking all bundled libraries..."

# Now relink everything in the Frameworks folder
for lib_file in "$FRAMEWORKS_DIR"/*.dylib; do
    if [ -f "$lib_file" ]; then
        relink_lib "$lib_file"
    fi
done

echo ""
echo "Phase 3: Relinking executable..."
relink_lib "$EXECUTABLE"

# Copy VLC plugins if they exist
VLC_PLUGINS_DIR="/Applications/VLC.app/Contents/MacOS/plugins"
DEST_PLUGINS="$APP_BUNDLE/Contents/MacOS/plugins"
if [ -d "$VLC_PLUGINS_DIR" ] && [ ! -d "$DEST_PLUGINS" ]; then
    echo ""
    echo "Phase 4: Copying VLC plugins..."
    cp -R "$VLC_PLUGINS_DIR" "$DEST_PLUGINS"
    # Fix plugin references
    find "$DEST_PLUGINS" -name "*.dylib" -print0 2>/dev/null | while IFS= read -r -d '' plugin; do
        install_name_tool -change "@rpath/libvlccore.dylib" "@executable_path/../Frameworks/libvlccore.dylib" "$plugin" 2>/dev/null || true
        install_name_tool -change "@rpath/libvlc.dylib" "@executable_path/../Frameworks/libvlc.dylib" "$plugin" 2>/dev/null || true
    done
    echo "  Copied VLC plugins"
fi

echo ""
echo "=== Bundled Libraries ==="
ls -1 "$FRAMEWORKS_DIR"/*.dylib 2>/dev/null | while read f; do
    size=$(stat -f%z "$f" 2>/dev/null || echo "?")
    echo "  $(basename "$f") ($size bytes)"
done

echo ""
echo "=== Verifying (checking for Homebrew paths) ==="
homebrew_refs=$(for lib in "$FRAMEWORKS_DIR"/*.dylib; do otool -L "$lib" 2>/dev/null | grep "/opt/homebrew"; done | wc -l | tr -d ' ')
if [ "$homebrew_refs" -eq 0 ]; then
    echo "✅ No Homebrew paths found in bundled libraries"
else
    echo "⚠️  Found $homebrew_refs Homebrew references remaining"
fi

echo ""
echo "✅ Dependencies bundled successfully"
