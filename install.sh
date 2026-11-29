#!/usr/bin/env bash
set -euo pipefail

# Mizzle Installation Script
# Installs macOS Tahoe Liquid Glass UI, shaders, CLI command, and desktop entry

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "=========================================================="
echo "          Installing Mizzle (macOS Tahoe Edition)         "
echo "=========================================================="

# 1. Determine install prefix
SYSTEM_INSTALL=false
if [[ "${EUID}" -eq 0 ]] || [[ "${1:-}" == "--system" ]]; then
    SYSTEM_INSTALL=true
    PREFIX="/usr/local"
else
    PREFIX="${HOME}/.local"
fi

echo "-> Installation target: ${PREFIX}"

# 2. Check build requirements
echo "-> Checking dependencies..."
MISSING_PKGS=()
for cmd in cmake ninja pkg-config; do
    if ! command -v "${cmd}" >/dev/null 2>&1; then
        MISSING_PKGS+=("${cmd}")
    fi
done

if [[ ${#MISSING_PKGS[@]} -gt 0 ]]; then
    echo "Error: Missing required build tools: ${MISSING_PKGS[*]}" >&2
    echo "Please install them via your package manager (e.g., sudo pacman -S ${MISSING_PKGS[*]})" >&2
    exit 1
fi

for pkg in gtk4 gtk4-layer-shell-0 epoxy pangocairo egl gdk-pixbuf-2.0; do
    if ! pkg-config --exists "${pkg}" 2>/dev/null; then
        echo "Error: Missing required library: ${pkg}" >&2
        exit 1
    fi
done
echo "✓ All dependencies satisfied."

# 3. Build project
echo "-> Compiling Mizzle..."
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"
echo "✓ Build successful."

# 4. Install binaries and assets
echo "-> Installing files to ${PREFIX}..."
mkdir -p "${PREFIX}/bin"
mkdir -p "${PREFIX}/share/mizzle/shaders"
mkdir -p "${PREFIX}/share/applications"

install -m 755 "${BUILD_DIR}/liquid-glass-ui" "${PREFIX}/bin/liquid-glass-ui"
install -m 755 "${SCRIPT_DIR}/mizzle" "${PREFIX}/bin/mizzle"
install -m 644 "${SCRIPT_DIR}/shaders/"* "${PREFIX}/share/mizzle/shaders/"
install -m 644 "${SCRIPT_DIR}/mizzle.desktop" "${PREFIX}/share/applications/mizzle.desktop"

# 5. Ensure user config directory and default pinned apps
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/mizzle"
mkdir -p "${CONFIG_DIR}"
if [[ ! -f "${CONFIG_DIR}/dock_apps.json" ]]; then
    cat > "${CONFIG_DIR}/dock_apps.json" << 'EOF'
[
  {
    "id": "finder",
    "name": "Finder",
    "exec": "thunar",
    "desktopFile": "thunar.desktop",
    "iconName": "system-file-manager",
    "isPinned": true,
    "builtinVectorIdx": 0
  },
  {
    "id": "browser",
    "name": "Safari",
    "exec": "brave",
    "desktopFile": "brave-browser.desktop",
    "iconName": "brave-desktop",
    "isPinned": true,
    "builtinVectorIdx": 2
  },
  {
    "id": "terminal",
    "name": "Terminal",
    "exec": "alacritty",
    "desktopFile": "Alacritty.desktop",
    "iconName": "Alacritty",
    "isPinned": true,
    "builtinVectorIdx": 10
  },
  {
    "id": "settings",
    "name": "System Settings",
    "exec": "cinnamon-settings",
    "desktopFile": "cinnamon-settings.desktop",
    "iconName": "preferences-system",
    "isPinned": true,
    "builtinVectorIdx": 9
  },
  {
    "id": "music",
    "name": "Music",
    "exec": "",
    "desktopFile": "",
    "iconName": "music-app",
    "isPinned": true,
    "builtinVectorIdx": 8
  },
  {
    "id": "widgets",
    "name": "Widgets",
    "exec": "",
    "desktopFile": "",
    "iconName": "view-grid",
    "isPinned": true,
    "builtinVectorIdx": 1
  },
  {
    "id": "tuner",
    "name": "Glass Tuner",
    "exec": "",
    "desktopFile": "",
    "iconName": "preferences-color",
    "isPinned": true,
    "builtinVectorIdx": 10
  },
  {
    "id": "trash",
    "name": "Trash",
    "exec": "thunar trash:///",
    "desktopFile": "",
    "iconName": "user-trash",
    "isPinned": true,
    "builtinVectorIdx": 11
  }
]
EOF
    echo "✓ Default dock configuration initialized at: ${CONFIG_DIR}/dock_apps.json"
fi

# 6. Ensure PATH includes ~/.local/bin if installing to ~/.local
if [[ "${PREFIX}" == "${HOME}/.local" ]]; then
    if [[ ":$PATH:" != *":$HOME/.local/bin:"* ]]; then
        echo "-> Adding ~/.local/bin to your PATH in shell configurations..."
        for rc in "${HOME}/.bashrc" "${HOME}/.zshrc"; do
            if [[ -f "${rc}" ]]; then
                if ! grep -q 'PATH=.*\.local/bin' "${rc}"; then
                    echo 'export PATH="$HOME/.local/bin:$PATH"' >> "${rc}"
                fi
            fi
        done
        export PATH="${HOME}/.local/bin:${PATH}"
    fi
fi

# Update desktop database if available
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "${PREFIX}/share/applications" 2>/dev/null || true
fi

echo ""
echo "=========================================================="
echo "               Installation Complete!                     "
echo "=========================================================="
echo "You can now control Mizzle from any terminal:"
echo ""
echo "  mizzle start        Start Mizzle in background"
echo "  mizzle stop         Stop running Mizzle instance"
echo "  mizzle restart      Restart Mizzle"
echo "  mizzle status       Check running status & logs"
echo "  mizzle logs -f      View real-time log output"
echo ""
echo "Right-click on any dock app icon to Pin/Unpin or Close it!"
echo "Enjoy macOS Tahoe on Linux!"
echo "=========================================================="
