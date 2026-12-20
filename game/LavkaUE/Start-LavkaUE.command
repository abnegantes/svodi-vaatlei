#!/bin/bash
set -eu
cd "$(dirname "$0")"
if pgrep -x UnrealEditor >/dev/null; then echo "Unreal Editor уже открыт. Используйте открытое окно."; exit 1; fi
mkdir -p Saved/Logs
editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
if [[ ! -x "$editor" ]]; then echo "Unreal Engine 5.8 не найден. Укажите путь к UnrealEditor-Cmd в UE_EDITOR."; exit 1; fi
bash Prepare-Opening.command
for test in 1 2; do
 echo "Проверка карты $test/2"
 log="$PWD/Saved/Logs/LavkaCheck$test.log"
 "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/check_map.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
 grep 'LAVKA_VERIFIED' "$log"
done
echo "Карта L_VT_Workshop проверена. Открываю редактор."
exec "$(dirname "$editor")/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/LavkaUE.uproject" -nop4
