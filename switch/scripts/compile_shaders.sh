#!/bin/sh
set -eu

usage() {
    echo "Usage: sh switch/scripts/compile_shaders.sh <switch1|switch2> [output-directory]" >&2
    exit 2
}

[ "$#" -ge 1 ] || usage

TARGET="$1"
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)

case "$TARGET" in
    switch1)
        COMPILER="${DEKO3D_SHADER_COMPILER:-uam}"
        ;;
    switch2)
        COMPILER="${DRAKO3D_SHADER_COMPILER:-uam2}"
        ;;
    *)
        usage
        ;;
esac

OUTPUT_DIR="${2:-$REPO_ROOT/switch/generated/shaders/$TARGET}"

if ! command -v "$COMPILER" >/dev/null 2>&1; then
    echo "Shader compiler '$COMPILER' was not found in PATH." >&2
    case "$TARGET" in
        switch1) echo "Install the devkitPro Deko3D shader tools (UAM)." >&2 ;;
        switch2) echo "Build/install the separate UAM2 host tool for Drako3D." >&2 ;;
    esac
    exit 1
fi

mkdir -p "$OUTPUT_DIR"
# Remove stale outputs so a renamed/deleted shader can never leak into RomFS.
rm -f "$OUTPUT_DIR"/*.dksh
MANIFEST="$OUTPUT_DIR/manifest.tsv"
: > "$MANIFEST"

COMPILED=0

for SOURCE in "$REPO_ROOT"/switch/shaders/*; do
    [ -f "$SOURCE" ] || continue

    FILE_NAME=$(basename "$SOURCE")
    case "$FILE_NAME" in
        *.vert) STAGE="vert" ;;
        *.frag) STAGE="frag" ;;
        *.geom) STAGE="geom" ;;
        *.tesc) STAGE="tess_ctrl" ;;
        *.tese) STAGE="tess_eval" ;;
        *.comp) STAGE="comp" ;;
        *) continue ;;
    esac

    OUTPUT="$OUTPUT_DIR/${FILE_NAME%.*}.dksh"

    echo "[$TARGET] $FILE_NAME -> $(basename "$OUTPUT")"
    "$COMPILER" --stage="$STAGE" --out="$OUTPUT" "$SOURCE"

    if command -v sha256sum >/dev/null 2>&1; then
        HASH=$(sha256sum "$OUTPUT" | awk '{print $1}')
    elif command -v shasum >/dev/null 2>&1; then
        HASH=$(shasum -a 256 "$OUTPUT" | awk '{print $1}')
    else
        HASH="unavailable"
    fi

    printf '%s\t%s\t%s\n' "$FILE_NAME" "$STAGE" "$HASH" >> "$MANIFEST"
    COMPILED=$((COMPILED + 1))
done

if [ "$COMPILED" -eq 0 ]; then
    echo "No supported shader source files found under switch/shaders." >&2
    exit 1
fi

echo "Compiled $COMPILED shader(s) for $TARGET."
echo "Manifest: $MANIFEST"
echo "Do not copy DKSH output between Switch 1 and Switch 2 builds."
