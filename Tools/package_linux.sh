#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source Tools/ue_linux.sh
project="$PWD/Kicks.uproject"
"$engine/Build/BatchFiles/Linux/Build.sh" KicksEditor Linux Development -Project="$project" -NoHotReloadFromIDE
"$engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$project" \
    -platform=Linux -clientconfig=Development -target=Kicks -build -cook -stage -pak \
    -noP4 -unattended -utf8output -nocompileeditor -skipbuildeditor -map=L_KicksTraining+L_KicksStadium

# O cook não descobre automaticamente todos os caminhos definidos no C++.
stage=Saved/StagedBuilds/Linux
test -x "$stage/Kicks.sh"
for asset in Content/Maps/L_Kicks{Stadium,Training}.umap Content/Audio/S_Kicks*.uasset \
    Content/Characters/Mannequins/Anims/Football/AS_Kicks{Shot,StandingTackle,SprintTackle,SlidingTackle,DiveLeft,DiveRight,Catch,Ready}.uasset \
    Content/Characters/Mannequins/{Meshes/SKM_Manny_Simple,Anims/Unarmed/ABP_Unarmed}.uasset; do
    if ! grep -Fq "Kicks/$asset" "$stage/Manifest_UFSFiles_Linux.txt"; then
        echo "Asset ausente no pacote: $asset" >&2
        exit 1
    fi
done
echo "Jogo disponível em $stage/Kicks.sh"
