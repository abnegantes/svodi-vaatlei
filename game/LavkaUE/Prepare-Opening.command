#!/bin/bash
set -eu
cd "$(dirname "$0")"
if pgrep -x UnrealEditor >/dev/null; then echo "Перед подготовкой закройте Unreal Editor."; exit 1; fi
if [[ ! -s Content/Movies/VT/Kromka-Wind.mp4 ]]; then echo "Проверьте наличие видео и символической ссылки в Content/Movies/VT."; exit 1; fi
if head -c 100 Content/VT/Audio/Music/SW_VT_Ambiment.uasset 2>/dev/null | LC_ALL=C grep -aqm1 '^version https://git-lfs.github.com/spec/v1'; then
  echo "Вместо темы лавки загружен указатель Git LFS. Выполните git lfs pull в корне проекта."
  exit 1
fi
art="${VT_ART_ROOT:-$PWD/../../graphics-and-assets}"
opening=(Dialogue/T_VT_Dialogue{Paper,Ink} Buttons/T_VT_Hint_Copper Opening/T_VT_{Title,Menu0,Menu1,Art01,Art02,Art03,Text01,Text02,Text03,AboutBackground,About1,About2,About3} Buttons/T_VT_Back_Copper_RU_{Normal,Hovered})
while read -r key w h; do opening+=("Book/T_VT_Book_$key"); done < Migration/Scripts/book_layers.txt
for name in "${opening[@]}"; do
  target="Content/VT/UI/$name.uasset"
  case "$name" in
    Opening/T_VT_Title) src="$art/start-screen/menu-aged-copper.png" ;;
    Opening/T_VT_Art01) src="$art/intro-scenes/without-text/01.png" ;;
    Opening/T_VT_Text01) src="$art/intro-scenes/with-text/01.png" ;;
    Opening/T_VT_Menu*) src="$art/start-screen/${name#Opening/T_VT_}.png" ;;
    Buttons/T_VT_Hint_Copper) src="$art/ui/buttons/T_UI_Hint_Copper.png" ;;
    Dialogue/*) src="$art/ui/dialogue/${name#Dialogue/}.png" ;;
    Book/*) src="$art/ui/book/${name#Book/T_VT_Book_}.png" ;;
    *) src="" ;;
  esac
  [[ -s "$target" && ! "$src" -nt "$target" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Opening.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_opening.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_OPENING_READY "$log"
  break
done
for name in Tomas Biruta Lloys Vaclav Kaspar Ruta Miklash M_VT_DoorGlow M_VT_PropGlow M_VT_VisitorWindow; do
  asset="$name/T_VT_$name"
  if [[ "$name" == M_VT_* ]]; then asset="$name"; fi
  target="Content/VT/Art/Characters/$asset.uasset"
  if [[ -s "$target" && ( "$name" != M_VT_* || "$target" -nt Migration/Scripts/prepare_visitors.py ) ]]; then continue; fi
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Visitors.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_visitors.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_VISITORS_READY "$log"
  break
done
for value in 0{0..9} 1{0..5}; do
  [[ -s "Content/VT/UI/Grace/T_VT_GraceEye_$value.uasset" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Grace.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_grace.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_GRACE_READY "$log"
  break
done
[[ -s Content/Movies/VT/Vaatlah-Ribbons-Gentle.mp4 ]] || { echo "Не найден фон видений в Content/Movies/VT"; exit 1; }
for card in Day01_Image Day0{2,3}_{Image,Principle,Operation}; do
  [[ -s "Content/VT/UI/Visions/T_VT_Vision_$card.uasset" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Visions.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_visions.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_VISIONS_READY "$log"
  break
done
for item in Endings/T_VT_Ending_{NoAnswer,IncompleteSequence,FirstChapter,Detachment} Buttons/T_VT_{Continue,FinishDemo}_Copper_RU_{Normal,Hovered}; do
  [[ -s "Content/VT/UI/$item.uasset" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Endings.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_endings.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_ENDINGS_READY "$log"
  break
done
layers="Migration/Scripts/athanor_layers.txt"
[[ -s "$layers" ]] || { echo "Не найден список слоёв Атанора"; exit 1; }
offers="Migration/Scripts/offering_layers.txt"
[[ -s "$offers" ]] || { echo "Не найден список слоёв Остатков"; exit 1; }
while read -r item source; do
  [[ -s "Content/VT/UI/$item.uasset" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Athanor.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_athanor.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_ATHANOR_READY "$log"
  break
done < <(sed 's|^|Athanor/T_VT_Athanor_|' "$layers"; cat "$offers")

treatment="Migration/Scripts/treatment_layers.txt"
[[ -s "$treatment" ]] || { echo "Не найден список слоёв лечения"; exit 1; }
while read -r item source width height alpha; do
  [[ -s "Content/VT/UI/$item.uasset" ]] && continue
  editor="${UE_EDITOR:-/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd}"
  mkdir -p Saved/Logs
  log="$PWD/Saved/Logs/VT_Treatment.log"
  "$editor" "$PWD/LavkaUE.uproject" -run=pythonscript -script="$PWD/Migration/Scripts/prepare_treatment.py" -nullrhi -unattended -nosound -nop4 -NoSplash -NoAnalytics -NoLiveCoding -abslog="$log" -stdout -FullStdOutLogOutput
  grep VT_TREATMENT_READY "$log"
  break
done < "$treatment"
