#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source Tools/ue_linux.sh
project="$PWD/Kicks.uproject"
"$engine/Build/BatchFiles/Linux/Build.sh" KicksEditor Linux Development -Project="$project" -NoHotReloadFromIDE
run_kicks_tests() {
    local suite="$1" log="$PWD/Saved/Logs/Tests-$1.log"
    shift
    timeout 180 "$engine/Binaries/Linux/UnrealEditor-Cmd" "$project" "$@" \
        '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' \
        -nullrhi -forcelogflush -nosound -unattended -NoSplash -abslog="$log" \
        -ExecCmds="t.MaxFPS 60,Automation RunTests $suite;Quit" -TestExit="Automation Test Queue Empty" >/dev/null || { tail -35 "$log"; return 1; }
    grep 'Test Completed. Result={Success}' "$log"
    grep -q 'TEST COMPLETE. EXIT CODE: 0' "$log"
}
run_kicks_tests Kicks
run_kicks_tests Kicks.Gameplay.Training /Game/Maps/L_KicksTraining -game
run_kicks_tests Kicks.Gameplay.FootballActions /Game/Maps/L_KicksTraining -game
run_kicks_tests Kicks.Gameplay.AssistedShots /Game/Maps/L_KicksTraining -game
run_kicks_tests Kicks.Gameplay.Mechanics /Game/Maps/L_KicksTraining -game
run_kicks_tests Kicks.Gameplay.Keeper /Game/Maps/L_KicksTraining -game
run_kicks_tests Kicks.Gameplay.Stadium /Game/Maps/L_KicksStadium -game
run_kicks_tests Kicks.Gameplay.MatchStart /Game/Maps/L_KicksStadium -game
run_kicks_tests Kicks.Gameplay.LocalTwoPlayers /Game/Maps/L_KicksStadium -game
run_kicks_tests Kicks.Gameplay.MainMenu /Game/Maps/L_KicksMenu -game
