#!/usr/bin/env bash
set -euo pipefail

# Força SDL3 em X11 (XWayland) para evitar 'AcquireNextImage() failed due to the outdated swapchain'
# no UE 5.9.0 Preview 2 com NVIDIA + Wayland ao abrir/redimensionar PIE.
export SDL_VIDEODRIVER=x11

source "$(dirname "${BASH_SOURCE[0]}")/ue_linux.sh"
PROJECT_PATH="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/Kicks.uproject"

exec "$UE_EDITOR" "$PROJECT_PATH" "$@"
