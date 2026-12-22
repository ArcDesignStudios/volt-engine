#!/bin/bash
set -e

SHADER_DIR=""
SHADERC=""
BGFX_SRC=""
PLATFORMS=()

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --shaderc)
            SHADERC="$2"
            shift 2
            ;;
        --bgfx-src)
            BGFX_SRC="$2"
            shift 2
            ;;
        --platform)
            PLATFORMS+=("$2")
            shift 2
            ;;
        *)
            SHADER_DIR="$1"
            shift
            ;;
    esac
done

# Validate path helper
validate_path() {
    local path=$1
    local type=$2
    if [[ -z "$path" ]]; then
        echo "Error: no $type provided"
        return 1
    fi
    
    case "$type" in
        d)
            if [[ ! -d "$path" ]]; then
                echo "Error: directory not found at '$path'"
                return 1
            fi
            ;;
        f)
            if [[ ! -f "$path" ]]; then
                echo "Error: file not found at '$path'"
                return 1
            fi
            ;;
        *)
            echo "Error: unknown type '$type'"
            return 1
            ;;
    esac
}

# Validate inputs
validate_path "$SHADER_DIR" "d" || exit 1
validate_path "$SHADERC" "f" || exit 1
validate_path "$BGFX_SRC" "d" || exit 1

if [[ ${#PLATFORMS[@]} -eq 0 ]]; then
    echo "Error: no platforms specified (use --platform osx)"
    echo "Valid platforms: osx, ios, windows, linux, android"
    exit 1
fi

# Map platforms to shader compilation profiles
# See: https://bkaradzic.github.io/bgfx/tools.html#shaderc
declare -A PLATFORM_PROFILES
PLATFORM_PROFILES[osx]="metal"        # Metal on macOS
PLATFORM_PROFILES[ios]="metal"        # Metal on iOS
PLATFORM_PROFILES[windows]="s_5_0"    # HLSL Shader Model 5.0
PLATFORM_PROFILES[linux]="150"        # OpenGL 1.5
PLATFORM_PROFILES[android]="120"      # OpenGL 1.2

# Validate all platforms exist
for PLATFORM in "${PLATFORMS[@]}"; do
    if [[ ! -v PLATFORM_PROFILES[$PLATFORM] ]]; then
        echo "Error: unknown platform '$PLATFORM'"
        echo "Valid platforms: ${!PLATFORM_PROFILES[@]}"
        exit 1
    fi
done

# Find shader files
mapfile -d '' VS_SHADERS < <(find "$SHADER_DIR" -name "vs_*.sc" -print0)
mapfile -d '' FS_SHADERS < <(find "$SHADER_DIR" -name "fs_*.sc" -print0)

echo "Found ${#VS_SHADERS[@]} vertex shaders"
echo "Found ${#FS_SHADERS[@]} fragment shaders"

# Compile a single shader
compile_shader() {
    local shader=$1
    local type=$2
    local platform=$3
    local profile=$4
    
    local shader_folder=$(dirname "$shader")
    local varying_def="$shader_folder/varying.def.sc"
    if [[ ! -f "$varying_def" ]]; then
        varying_def="$SHADER_DIR/varying.def.sc"
    fi
    local shader_name=$(basename "$shader" .sc)
    local out_dir="$SHADER_DIR/compiled/$platform"
    
    # Validate varying.def.sc exists
    if [[ ! -f "$varying_def" ]]; then
        echo "  Error: varying.def.sc not found in $shader_folder or $SHADER_DIR"
        return 1
    fi
    
    mkdir -p "$out_dir"
    echo "  Compiling $shader_name ($type)..."
    
    if ! "$SHADERC" \
        -f "$shader" \
        -o "$out_dir/$shader_name.bin" \
        --type "$type" \
        --platform "$platform" \
        -p "$profile" \
        --varyingdef "$varying_def" \
        -i "$BGFX_SRC/src"; then
        echo "  Error: failed to compile $shader_name"
        return 1
    fi
}

# Compile all shaders for each platform
for PLATFORM in "${PLATFORMS[@]}"; do
    PROFILE=${PLATFORM_PROFILES[$PLATFORM]}
    echo "--- Compiling for $PLATFORM (profile: $PROFILE) ---"
    
    for SHADER in "${VS_SHADERS[@]}"; do
        compile_shader "$SHADER" "vertex" "$PLATFORM" "$PROFILE" || exit 1
    done
    
    for SHADER in "${FS_SHADERS[@]}"; do
        compile_shader "$SHADER" "fragment" "$PLATFORM" "$PROFILE" || exit 1
    done
done

echo "Done!"
