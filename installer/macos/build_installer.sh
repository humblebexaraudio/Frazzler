#!/bin/bash
# One step: checks this Mac's build tools, builds Frazzler, and makes the installer
#   dist/Frazzler-<version>-macOS.pkg
#
# Run it from anywhere:
#   bash installer/macos/build_installer.sh
# or double-click "Make Mac Installer.command" in the Frazzler folder.
#
# It needs CMake and Apple's compilers (either the full Xcode app or just the free
# Command Line Tools). If something is missing or misconfigured it says exactly what
# to do. It fixes the common "No CMAKE_C_COMPILER could be found" error by itself.
#
# Optional signing: set APP_CERT, INST_CERT and NOTARY_PROFILE first (see make_installer.sh).
# Written for the bash that ships with macOS (3.2). The plug-in it builds runs on macOS 10.13 or later.
set -euo pipefail

cd "$(dirname "$0")/../.."          # the Frazzler folder, wherever this is run from
ROOT="$(pwd)"
BUILD_DIR="${BUILD_DIR:-build}"

say()  { printf '\n\033[1m==> %s\033[0m\n' "$*"; }
fail() { printf '\n\033[1;31mProblem:\033[0m %s\n' "$1" >&2; shift; for line in "$@"; do printf '  %s\n' "$line" >&2; done; exit 1; }

# --- 1. This Mac --------------------------------------------------------------------------------
[[ "$(uname -s)" == "Darwin" ]] || fail "This script makes the Mac installer, so it has to run on a Mac." \
    "To make installers without a Mac, push to GitHub: the Actions tab builds both installers."

# --- 2. CMake -----------------------------------------------------------------------------------
CMAKE="$(command -v cmake || true)"
for c in /opt/homebrew/bin/cmake /usr/local/bin/cmake /Applications/CMake.app/Contents/bin/cmake; do
    [[ -z "$CMAKE" && -x "$c" ]] && CMAKE="$c"
done
[[ -n "$CMAKE" ]] || fail "CMake isn't installed." \
    "Install it with Homebrew:   brew install cmake" \
    "(no Homebrew? get it from https://brew.sh, or install CMake from https://cmake.org/download)" \
    "Then run this script again."
say "CMake: $("$CMAKE" --version | head -1)"

# --- 3. Compilers -------------------------------------------------------------------------------
# Prefer the full Xcode app when it's installed and usable. If Xcode is selected but can't be
# used (license not accepted, first-launch setup not run, wrong path), fall back to the Command
# Line Tools, which is what causes "No CMAKE_C_COMPILER could be found" most of the time.
CLT="/Library/Developer/CommandLineTools"
GENERATOR=""
if xcodebuild -version >/dev/null 2>&1 && xcrun -f clang++ >/dev/null 2>&1; then
    GENERATOR="Xcode"
    say "Using Xcode: $(xcodebuild -version | head -1)  ($(xcode-select -p))"
else
    why="$(xcodebuild -version 2>&1 | head -2 || true)"
    if [[ -x "$CLT/usr/bin/clang++" ]]; then
        export DEVELOPER_DIR="$CLT"
        GENERATOR="Unix Makefiles"
        say "Using the Command Line Tools (Xcode isn't usable right now)"
        if echo "$why" | grep -qi "license"; then
            echo "  Note: Xcode is installed but its license hasn't been accepted."
            echo "  That's fine for this build. To use Xcode later: sudo xcodebuild -license accept"
        fi
    else
        fail "Apple's compilers aren't installed, so nothing can be built (that's the 'No CMAKE_C_COMPILER' error)." \
            "Install the free Command Line Tools:   xcode-select --install" \
            "Click Install in the window that opens, wait for it to finish (10-20 minutes)," \
            "then run this script again. The full Xcode app also works but isn't required."
    fi
fi

CC_PATH="$(xcrun -f clang)"; CXX_PATH="$(xcrun -f clang++)"

# Older build tools (macOS SDK before 11) can't make Apple Silicon code, so build Intel-only there.
# The result still runs on every Intel Mac from macOS 10.13, and on Apple Silicon through Rosetta.
ARCH_ARGS=""
SDK_VER="$(xcrun --show-sdk-version 2>/dev/null || true)"
case "$SDK_VER" in ''|*[!0-9.]*) SDK_MAJOR=99 ;; *) SDK_MAJOR="${SDK_VER%%.*}" ;; esac   # unknown: assume current tools
if [[ "$SDK_MAJOR" -lt 11 ]]; then
    ARCH_ARGS="-DCMAKE_OSX_ARCHITECTURES=x86_64"
    say "These build tools (macOS SDK $SDK_VER) can't build for Apple Silicon, so this build is Intel-only"
fi
"$CXX_PATH" --version >/dev/null 2>&1 || fail "The compiler at $CXX_PATH won't run." \
    "Reset the developer tools with:   sudo xcode-select --reset" \
    "If that doesn't help, reinstall them:   xcode-select --install"

# --- 4. A clean build folder when needed ----------------------------------------------------------
# CMake remembers a failed compiler search (and the generator) in the build folder, so a
# folder from a failed or different setup is removed and made fresh.
CACHE="$BUILD_DIR/CMakeCache.txt"
if [[ -f "$CACHE" ]]; then
    old_gen="$(grep '^CMAKE_GENERATOR:INTERNAL=' "$CACHE" | cut -d= -f2- || true)"
    old_cxx="$(grep '^CMAKE_CXX_COMPILER:' "$CACHE" | cut -d= -f2- || true)"
    if [[ "$old_gen" != "$GENERATOR" || -z "$old_cxx" || ! -x "$old_cxx" ]]; then
        say "Removing an old build folder from a different or failed setup"
        rm -rf "$BUILD_DIR"
    fi
elif [[ -d "$BUILD_DIR" ]]; then
    rm -rf "$BUILD_DIR"
fi

# --- 5. Configure and build ----------------------------------------------------------------------
say "Configuring (the first time this downloads JUCE, so it needs internet)"
if [[ "$GENERATOR" == "Xcode" ]]; then
    "$CMAKE" -S "$ROOT" -B "$BUILD_DIR" -G Xcode $ARCH_ARGS        # Xcode chooses its own compilers
else
    "$CMAKE" -S "$ROOT" -B "$BUILD_DIR" -G "$GENERATOR" -DCMAKE_BUILD_TYPE=Release $ARCH_ARGS \
        -DCMAKE_C_COMPILER="$CC_PATH" -DCMAKE_CXX_COMPILER="$CXX_PATH"
fi

say "Building the plug-in (about 5-10 minutes the first time)"
JOBS="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"
if [[ "$GENERATOR" == "Xcode" ]]; then
    "$CMAKE" --build "$BUILD_DIR" --config Release -- -quiet
else
    "$CMAKE" --build "$BUILD_DIR" --config Release -j "$JOBS"
fi

# --- 6. Package --------------------------------------------------------------------------------
say "Making the installer"
BUILD_DIR="$BUILD_DIR" bash installer/macos/make_installer.sh

echo
echo "The installer is in:  $ROOT/dist"
echo "To see it in Finder:  open \"$ROOT/dist\""
