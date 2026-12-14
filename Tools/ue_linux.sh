#!/usr/bin/env bash
# Origem comum do editor, dos testes e do empacotamento.
if [[ -z "${UE_ENGINE:-}" && -n "${UE_EDITOR:-}" ]]; then
    UE_ENGINE="$(dirname "$(realpath "$UE_EDITOR")")/../.."
fi
engine="${UE_ENGINE:-/mnt/games_nvme/Linux_Unreal_Engine_5.9.0_preview-2/Engine}"
engine="$(realpath "$engine")"
UE_EDITOR="${UE_EDITOR:-$engine/Binaries/Linux/UnrealEditor}"
if [[ ! -x "$UE_EDITOR" || ! "$UE_EDITOR" -ef "$engine/Binaries/Linux/UnrealEditor" ]]; then
    echo 'Defina UE_ENGINE com a pasta Engine da Unreal 5.9.0 Preview 2 e confira UE_EDITOR.' >&2
    exit 1
fi
python3 - "$engine/Build/Build.version" <<'PY'
import json
import sys
from pathlib import Path

version = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8-sig"))
actual = tuple(version[key] for key in ("MajorVersion", "MinorVersion", "PatchVersion", "Changelist"))
if actual != (5, 9, 0, 60738873):
    sys.exit(f"KICKS requer Unreal Engine 5.9.0 Preview 2 (CL 60738873). Versão encontrada {actual}.")
print("KICKS — Unreal Engine 5.9.0 Preview 2 (CL 60738873)")
PY
