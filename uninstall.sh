#!/usr/bin/env bash
set -euo pipefail

# Mizzle Uninstallation Script
# Completely uninstalls Mizzle binaries, shaders, configs, desktop entries, and cache

echo "=========================================================="
echo "          Uninstalling Mizzle from your PC...             "
echo "=========================================================="

# 1. Stop any running instances of Mizzle
echo "-> Stopping Mizzle processes..."
if command -v mizzle >/dev/null 2>&1; then
    mizzle stop >/dev/null 2>&1 || true
fi
pkill -x liquid-glass-ui >/dev/null 2>&1 || true

# 2. Remove binaries
echo "-> Removing executables..."
rm -f "${HOME}/.local/bin/mizzle"
rm -f "${HOME}/.local/bin/liquid-glass-ui"

if [[ -w "/usr/local/bin" ]]; then
    rm -f "/usr/local/bin/mizzle"
    rm -f "/usr/local/bin/liquid-glass-ui"
elif [[ "${EUID}" -eq 0 ]]; then
    rm -f "/usr/local/bin/mizzle"
    rm -f "/usr/local/bin/liquid-glass-ui"
fi

# 3. Remove shared assets (shaders, desktop entries)
echo "-> Removing assets and shaders..."
rm -rf "${HOME}/.local/share/mizzle"
rm -f "${HOME}/.local/share/applications/mizzle.desktop"
rm -f "${HOME}/.config/autostart/mizzle.desktop"
rm -f "${HOME}/.config/systemd/user/mizzle.service"

if [[ -w "/usr/local/share" ]]; then
    rm -rf "/usr/local/share/mizzle"
    rm -f "/usr/local/share/applications/mizzle.desktop"
elif [[ "${EUID}" -eq 0 ]]; then
    rm -rf "/usr/local/share/mizzle"
    rm -f "/usr/local/share/applications/mizzle.desktop"
fi

# 4. Remove runtime caches and logs
echo "-> Cleaning cache and logs..."
CACHE_DIR="${XDG_CACHE_HOME:-$HOME/.cache}/mizzle"
rm -rf "${CACHE_DIR}"
rm -f /tmp/mizzle* 2>/dev/null || true

# 5. Remove user configuration (dock apps, settings)
echo "-> Removing user configuration..."
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/mizzle"
rm -rf "${CONFIG_DIR}"

# 6. Update desktop database
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "${HOME}/.local/share/applications" 2>/dev/null || true
fi

echo ""
echo "=========================================================="
echo "         Mizzle Completely Uninstalled                    "
echo "=========================================================="
echo "All Mizzle binaries, shaders, configs, desktop entries,"
echo "and cache files have been completely removed from your PC."
echo "=========================================================="
