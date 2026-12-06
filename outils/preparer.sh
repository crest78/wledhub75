#!/usr/bin/env bash
# Prépare une copie de WLED prête à compiler pour le panneau de Claudy.
#   ./outils/preparer.sh            -> WLED v16.0.1 dans ./WLED
#   ./outils/preparer.sh v16.0.2    -> une autre version (à tes risques)
# Puis : cd WLED && npm ci && pio run -t upload
# Rien n'est modifié dans les fichiers de WLED : on ajoute seulement
# platformio_override.ini et usermods/claudy_humeur. Pour revenir en
# arrière, supprime le dossier WLED.
set -euo pipefail
VERSION="${1:-v16.0.1}"
ICI="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$ICI/WLED"

if [ ! -d "$DEST/.git" ]; then
  git clone --depth 1 --branch "$VERSION" https://github.com/wled/WLED.git "$DEST"
else
  echo "WLED déjà présent dans $DEST (version : $(git -C "$DEST" describe --tags 2>/dev/null || echo ?))"
fi

cp "$ICI/platformio_override.ini" "$DEST/platformio_override.ini"
rm -rf "$DEST/usermods/claudy_humeur"
cp -r "$ICI/usermods/claudy_humeur" "$DEST/usermods/claudy_humeur"

if ! grep -q "SEENGREAT_V2_S3_PINOUT" "$DEST/wled00/bus_manager.cpp"; then
  echo "ATTENTION : cette version de WLED ne connaît pas SEENGREAT_V2_S3_PINOUT."
  echo "Les dalles seraient pilotées sur de mauvaises broches. Utilise v16.0.1 ou plus récent."
  exit 1
fi
echo
echo "Prêt. Ensuite :"
echo "  cd \"$DEST\""
echo "  npm ci                 # une seule fois (construit l'interface web)"
echo "  pio run -t upload      # compile et flashe l'ESP32-S3 (câble sur le port USB ou UART)"
