#!/bin/bash
set -eu
cd "$(dirname "$0")"
if pgrep -x UnrealEditor >/dev/null; then echo "Перед подготовкой закройте Unreal Editor."; exit 1; fi
if [[ ! -s Content/Movies/VT/Kromka-Wind.mp4 ]]; then echo "Проверьте наличие видео и символической ссылки в Content/Movies/VT."; exit 1; fi
for name in Title Art0{1,2,3} Text0{1,2,3}; do
  [[ -s "Content/VT/UI/Opening/T_VT_$name.uasset" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Opening.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_opening.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_OPENING_READY "$log"
  break
done
