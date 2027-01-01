#!/bin/sh
# Runs every app on your computer, against a mock module. Needs clang++ or g++ with C++17.
cd "$(dirname "$0")" || exit 1
here=$(pwd)
out=$(mktemp -d)
bad=0
for app in Orbita Quadriade Numeri Pentacolo Nervo Spigolo Calcio Operatori Mosca Vettore Grani Nastro Colpo Vocali Dadi; do
  p="$here/$app/prova"
  mkdir -p "$out/$app"
  cp "$p"/*.bin "$out/$app/" 2>/dev/null
  case $app in
    Spigolo|Calcio|Operatori|Vettore|Grani|Nastro|Colpo) data="suono_prototipo.bin schermi_prototipo.bin" ;;
    Dadi) data="suono_prototipo.bin ingresso.bin facce_prototipo.bin" ;;
    Mosca) data="passi_prototipo.bin suono_prototipo.bin schermi_prototipo.bin" ;;
    Pentacolo) data="schermi_prototipo.bin scale_prototipo.bin" ;;
    Nervo) data="corda_prototipo.bin schermi_prototipo.bin" ;;
    Vocali) data="suono_prototipo.bin schermi_prototipo.bin coro_prototipo.bin" ;;
    *) data= ;;
  esac
  if "${CXX:-c++}" -std=c++17 -O2 -I "$here/Orbita/prova" -I "$here/Grani" "$p/prova.cpp" -o "$out/$app/prova" 2>"$out/$app.txt"; then
    (cd "$out/$app" && ./prova $data) >"$out/$app.txt" 2>&1
  fi
  yes=$(grep -c '^ok' "$out/$app.txt")
  no=$(grep -c '^NO' "$out/$app.txt")
  echo "$app: $yes ok, $no failed"
  [ "$yes" -gt 0 ] && [ "$no" -eq 0 ] || { bad=1; cat "$out/$app.txt"; }
done
exit $bad
