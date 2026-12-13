#!/usr/bin/env bash
set -euo pipefail

# Força SDL3 em X11 (XWayland) para evitar 'AcquireNextImage() failed due to the outdated swapchain'
# no UE 5.9 Preview 2 com NVIDIA + Wayland ao abrir/redimensionar PIE.
export SDL_VIDEODRIVER=x11

UE_EDITOR="${UE_EDITOR:-/mnt/games_nvme/Linux_Unreal_Engine_5.9.0_preview-2/Engine/Binaries/Linux/UnrealEditor}"
PROJECT_PATH="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/Kicks.uproject"

exec "$UE_EDITOR" "$PROJECT_PATH" "$@"
