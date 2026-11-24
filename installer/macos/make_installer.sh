#!/bin/bash
# Builds a shareable macOS installer: dist/Frazzler-<version>-macOS.pkg
# It installs the AU and VST3 for all users in /Library/Audio/Plug-Ins, and the
# user guide in /Applications/Humble Bexar Audio.
#
# Run it from the Frazzler folder after a Release build:
#   bash installer/macos/make_installer.sh
#
# Optional signing + notarization (needs a paid Apple Developer account).
# Set these first, using the exact certificate names shown in Keychain Access:
#   export APP_CERT="Developer ID Application: Your Name (TEAMID)"
#   export INST_CERT="Developer ID Installer: Your Name (TEAMID)"
#   export NOTARY_PROFILE="frazzler-notary"   # created once with: xcrun notarytool store-credentials
set -euo pipefail

VERSION="1.1.0"
ID_PREFIX="com.humblebexaraudio.frazzler"
BUILD_DIR="${BUILD_DIR:-build}"
OUT="dist/Frazzler-${VERSION}-macOS.pkg"
GUIDE="docs/Frazzler User Guide.pdf"

cd "$(dirname "$0")/../.."   # the Frazzler folder, wherever this is run from

AU=$(find "$BUILD_DIR" -path "*Release*" -name "Frazzler.component" -type d -prune | head -1)
VST3=$(find "$BUILD_DIR" -path "*Release*" -name "Frazzler.vst3" -type d -prune | head -1)
if [[ -z "$AU" || -z "$VST3" ]]; then
    echo "Couldn't find the Release build in $BUILD_DIR. Run installer/macos/build_installer.sh instead: it builds and packages in one step." >&2
    exit 1
fi
if [[ ! -f "$GUIDE" ]]; then
    echo "Couldn't find '$GUIDE'. Build it with: python3 docs/make_user_guide.py" >&2
    exit 1
fi
echo "AU:    $AU"
echo "VST3:  $VST3"
echo "Guide: $GUIDE"

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/au" "$WORK/vst3" "$WORK/docs"
ditto "$AU"   "$WORK/au/Frazzler.component"
ditto "$VST3" "$WORK/vst3/Frazzler.vst3"
cp "$GUIDE" "$WORK/docs/"

# 1. Sign the plug-ins (optional)
if [[ -n "${APP_CERT:-}" ]]; then
    echo "Signing plug-ins..."
    for b in "$WORK/au/Frazzler.component" "$WORK/vst3/Frazzler.vst3"; do
        codesign --force --options runtime --timestamp --sign "$APP_CERT" "$b"
        codesign --verify --strict "$b"
    done
else
    echo "APP_CERT not set: plug-ins will be unsigned."
fi

# 2. One component package per format. Bundles are marked non-relocatable so the
#    installer always puts them in the plug-in folders (and not wherever an old copy is).
make_component () {   # root, install location, identifier, output
    local plist="$WORK/$3.plist"
    pkgbuild --analyze --root "$1" "$plist" > /dev/null
    local n
    n=$(plutil -extract 0 raw -o - "$plist" > /dev/null 2>&1 && echo 1 || echo 0)
    if [[ "$n" == "1" ]]; then
        plutil -replace 0.BundleIsRelocatable -bool NO "$plist"
    fi
    pkgbuild --root "$1" --component-plist "$plist" --install-location "$2" \
             --identifier "$3" --version "$VERSION" "$4"
}
make_component "$WORK/au"   "/Library/Audio/Plug-Ins/Components" "${ID_PREFIX}.au"   "$WORK/au.pkg"
make_component "$WORK/vst3" "/Library/Audio/Plug-Ins/VST3"       "${ID_PREFIX}.vst3" "$WORK/vst3.pkg"
pkgbuild --root "$WORK/docs" --install-location "/Applications/Humble Bexar Audio" \
         --identifier "${ID_PREFIX}.guide" --version "$VERSION" "$WORK/guide.pkg"

# 3. Combine into one installer (signed if INST_CERT is set)
SIGN_ARGS=()
if [[ -n "${INST_CERT:-}" ]]; then
    SIGN_ARGS=(--sign "$INST_CERT" --timestamp)
else
    echo "INST_CERT not set: the installer will be unsigned."
fi
mkdir -p dist
rm -f "$OUT"
productbuild --identifier "${ID_PREFIX}" --version "$VERSION" \
             --package "$WORK/au.pkg" --package "$WORK/vst3.pkg" --package "$WORK/guide.pkg" \
             ${SIGN_ARGS[@]+"${SIGN_ARGS[@]}"} "$OUT"

# 4. Notarize and staple (optional, needs a signed installer)
if [[ -n "${NOTARY_PROFILE:-}" && -n "${INST_CERT:-}" ]]; then
    echo "Notarizing (usually takes a few minutes)..."
    xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$OUT"
    spctl --assess --type install -vv "$OUT" || true
fi

echo
echo "Done: $(pwd)/$OUT"
