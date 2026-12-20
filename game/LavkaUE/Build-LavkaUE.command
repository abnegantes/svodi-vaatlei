#!/bin/bash
set -eu
cd "$(dirname "$0")"
if pgrep -x UnrealEditor >/dev/null; then
  echo "Перед сборкой закройте Unreal Editor."
  exit 1
fi
editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
engine="$(dirname "$editor")/../.."
build="$engine/Build/BatchFiles/Mac/Build.sh"
if [[ ! -x "$build" || ! -x "$editor" ]]; then
  echo "Укажите в UE_EDITOR полный путь к UnrealEditor-Cmd из Unreal Engine 5.8."
  exit 1
fi
"$build" UnrealEditor Mac Development -Project="$PWD/LavkaUE.uproject" \
  -Plugin="$PWD/Plugins/LavkaView/LavkaView.uplugin" -Architecture=arm64 \
  -MaxParallelActions=1 -NoUBA -NoHotReloadFromIDE
bash Prepare-Opening.command
