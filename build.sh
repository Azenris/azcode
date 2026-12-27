#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
CONFIG="${1:-debug}"

case "${CONFIG,,}" in
    debug|release) CONFIG="${CONFIG,,}" ;;
    *)
        echo "Usage: $0 [debug|release]" >&2
        exit 2
        ;;
esac

case "$(uname -s)" in
    Linux*) PRESET="linux-$CONFIG" ;;
    *) PRESET="$CONFIG" ;;
esac

cmake --preset "$PRESET" -S "$SCRIPT_DIR"
cmake --build --preset "$PRESET" --parallel
