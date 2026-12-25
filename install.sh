#!/usr/bin/env bash
set -euo pipefail

APP_ID="linux-cleanup-tool"
BIN_NAME="cleanup-tool"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

MODE="user"
for arg in "$@"; do
    case "$arg" in
        --system) MODE="system" ;;
        --uninstall) MODE="uninstall" ;;
        -h|--help)
            echo "Cách dùng: ./install.sh [--system | --uninstall]"
            echo "  (mặc định)  Cài cho người dùng hiện tại (~/.local), không cần sudo"
            echo "  --system    Cài toàn hệ thống (/usr/local), cần chạy với sudo"
            echo "  --uninstall Gỡ cài đặt khỏi ~/.local (hoặc thêm --system để gỡ /usr/local)"
            exit 0
            ;;
    esac
done

if [[ "$MODE" == "system" ]]; then
    PREFIX="/usr/local"
else
    PREFIX="${HOME}/.local"
fi

BIN_DIR="${PREFIX}/bin"
DATA_DIR="${PREFIX}/share/cleanup-tool"
ICON_DIR="${PREFIX}/share/icons/hicolor/scalable/apps"
APPS_DIR="${PREFIX}/share/applications"

if [[ "$MODE" == "uninstall" ]]; then
    echo "Đang gỡ cài đặt ${APP_ID} từ ${PREFIX}..."
    rm -f "${BIN_DIR}/${BIN_NAME}"
    rm -rf "${DATA_DIR}"
    rm -f "${ICON_DIR}/${APP_ID}.svg"
    rm -f "${APPS_DIR}/${APP_ID}.desktop"
    command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "${APPS_DIR}" >/dev/null 2>&1 || true
    echo "Đã gỡ cài đặt xong."
    exit 0
fi

echo "==> Đang build ${BIN_NAME} (Release)..."
cmake -S "${SCRIPT_DIR}" -B "${SCRIPT_DIR}/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "${SCRIPT_DIR}/build" -j

echo "==> Đang cài đặt vào ${PREFIX}..."
install -d "${BIN_DIR}" "${DATA_DIR}/assets/icons" "${ICON_DIR}" "${APPS_DIR}"
install -m 0755 "${SCRIPT_DIR}/build/${BIN_NAME}" "${BIN_DIR}/${BIN_NAME}"
install -m 0644 "${SCRIPT_DIR}/assets/icons/"*.svg "${DATA_DIR}/assets/icons/"
install -m 0644 "${SCRIPT_DIR}/assets/icons/logo.svg" "${ICON_DIR}/${APP_ID}.svg"

cat > "${APPS_DIR}/${APP_ID}.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Linux Cleanup Tool
Comment=Dọn dẹp, tối ưu và phân tích hệ thống Linux (C++20 / GTK3)
Exec=${BIN_DIR}/${BIN_NAME}
Icon=${ICON_DIR}/${APP_ID}.svg
Terminal=false
Categories=System;Utility;
Keywords=cleanup;cache;optimize;trash;disk;
StartupWMClass=cleanup-tool
EOF

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "${APPS_DIR}" >/dev/null 2>&1 || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -f -t "${PREFIX}/share/icons/hicolor" >/dev/null 2>&1 || true

echo ""
echo "Cài đặt hoàn tất!"
echo "  - Binary: ${BIN_DIR}/${BIN_NAME}"
echo "  - Menu ứng dụng: ${APPS_DIR}/${APP_ID}.desktop"
echo "  - Gỡ cài đặt: ./install.sh --uninstall"
