#!/usr/bin/env bash
set -euo pipefail

PKG_NAME="justoptimize"
VERSION="2.0.0"
ARCH="$(dpkg --print-architecture)"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
DIST_DIR="${ROOT_DIR}/dist"
STAGE_DIR="${ROOT_DIR}/build/deb-stage/${PKG_NAME}_${VERSION}_${ARCH}"

echo "==> Đang build ${PKG_NAME} v${VERSION} (${ARCH})..."
cmake -S "${ROOT_DIR}" -B "${ROOT_DIR}/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "${ROOT_DIR}/build" -j

rm -rf "${STAGE_DIR}"
mkdir -p \
    "${STAGE_DIR}/DEBIAN" \
    "${STAGE_DIR}/usr/bin" \
    "${STAGE_DIR}/usr/share/${PKG_NAME}/assets/icons" \
    "${STAGE_DIR}/usr/share/icons/hicolor/scalable/apps" \
    "${STAGE_DIR}/usr/share/applications" \
    "${DIST_DIR}"

install -m 0755 "${ROOT_DIR}/build/cleanup-tool" "${STAGE_DIR}/usr/bin/${PKG_NAME}"
install -m 0644 "${ROOT_DIR}/assets/icons/"*.svg "${STAGE_DIR}/usr/share/${PKG_NAME}/assets/icons/"
install -m 0644 "${ROOT_DIR}/assets/icons/logo.svg" "${STAGE_DIR}/usr/share/icons/hicolor/scalable/apps/${PKG_NAME}.svg"

cat > "${STAGE_DIR}/usr/share/applications/${PKG_NAME}.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=JustOptimize
Comment=Dọn dẹp, tối ưu và phân tích hệ thống Linux (C++20 / GTK3)
Exec=/usr/bin/${PKG_NAME}
Icon=${PKG_NAME}
Terminal=false
Categories=System;Utility;
Keywords=justoptimize;cleanup;cache;optimize;trash;disk;
StartupWMClass=justoptimize
EOF

cat > "${STAGE_DIR}/DEBIAN/control" <<EOF
Package: ${PKG_NAME}
Version: ${VERSION}
Section: utils
Priority: optional
Architecture: ${ARCH}
Depends: libgtk-3-0t64 | libgtk-3-0, libgdk-pixbuf-2.0-0, librsvg2-common
Maintainer: LoPhong Corporation <lophongcorporation.teamos@gmail.com>
Description: JustOptimize - Linux Cleanup & Optimization Tool (C++20 / GTK3)
 A lightweight industrial-dark native Linux cleanup and optimization desktop
 app featuring cache/trash cleaning, large file & duplicate finders,
 RAM/autostart optimization, Dark/Light themes, and custom SVG icons.
 License: GNU GPL-3.0.
EOF

OUT_DEB="${DIST_DIR}/${PKG_NAME}_${VERSION}_${ARCH}.deb"
dpkg-deb --build --root-owner-group "${STAGE_DIR}" "${OUT_DEB}"

echo ""
echo "Đã tạo gói .deb thành công:"
echo "  ${OUT_DEB}"
echo "Cài đặt bằng: sudo dpkg -i \"${OUT_DEB}\""
