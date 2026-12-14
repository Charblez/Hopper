#!/usr/bin/env bash
set -euo pipefail

# Builds Hopper Release .app bundle on macOS, runs macdeployqt, and creates a
# macOS Qt Installer Framework disk image (.dmg).

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
INSTALLER_DIR="${REPO_ROOT}/installer"
CONFIG_DIR="${INSTALLER_DIR}/config"
PACKAGES_DIR="${INSTALLER_DIR}/packages"
PACKAGE_ROOT="${PACKAGES_DIR}/com.hopper.servermanager"
PACKAGE_META_DIR="${PACKAGE_ROOT}/meta"
PACKAGE_DATA_DIR="${PACKAGE_ROOT}/data"
OUTPUT_DIR="${INSTALLER_DIR}/output"

QT_DIR="${QT_DIR:-${Qt6_DIR:-}}"
QTIFW_DIR="${QTIFW_DIR:-}"
BUILD_DIR="${BUILD_DIR:-${REPO_ROOT}/build-release}"
VERSION="${VERSION:-}"
UPDATE_REPO_URL="${HOPPER_UPDATE_REPO_URL:-}"
CODESIGN_IDENTITY="${CODESIGN_IDENTITY:--}"
SKIP_BUILD=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]
  --qt-dir PATH           Path to Qt 6 macOS kit (e.g. ~/Qt/6.9.1/macos)
  --qtifw-dir PATH        Path to QtIFW bin directory (containing binarycreator)
  --build-dir PATH        CMake build directory (default: <repo>/build-release)
  --version X.Y.Z         Override version (default: parsed from CMakeLists.txt)
  --update-repo-url URL   Optional remote repository URL (enables --hybrid)
  --skip-build            Skip CMake configure/build and reuse existing .app bundle
  -h, --help              Show this help
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --qt-dir) QT_DIR="$2"; shift 2 ;;
        --qtifw-dir) QTIFW_DIR="$2"; shift 2 ;;
        --build-dir) BUILD_DIR="$2"; shift 2 ;;
        --version) VERSION="$2"; shift 2 ;;
        --update-repo-url) UPDATE_REPO_URL="$2"; shift 2 ;;
        --skip-build) SKIP_BUILD=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage; exit 1 ;;
    esac
done

parse_version() {
    local v
    v="$(sed -nE 's/^[[:space:]]*project\([[:space:]]*Hopper[[:space:]]+VERSION[[:space:]]+([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' "${REPO_ROOT}/CMakeLists.txt" | head -n1)"
    if [[ -z "${v}" ]]; then
        echo "ERROR: Could not parse Hopper version from CMakeLists.txt; pass --version." >&2
        exit 1
    fi
    echo "${v}"
}

resolve_qt_dir() {
    local dir="$1"
    if [[ -n "${dir}" ]]; then
        if [[ -f "${dir}/Qt6Config.cmake" ]]; then
            dir="$(cd "${dir}/../../.." && pwd)"
        elif [[ "$(basename "${dir}")" == "bin" && -x "${dir}/macdeployqt" ]]; then
            dir="$(cd "${dir}/.." && pwd)"
        fi
        echo "${dir}"
        return
    fi

    if command -v macdeployqt >/dev/null 2>&1; then
        dirname "$(dirname "$(command -v macdeployqt)")"
        return
    fi

    for root in "${HOME}/Qt" "/opt/Qt" "/usr/local/opt/qt" "/opt/homebrew/opt/qt"; do
        if [[ -x "${root}/bin/macdeployqt" ]]; then
            echo "${root}"
            return
        fi
        if [[ -d "${root}" ]]; then
            local found
            found="$(find "${root}" -maxdepth 2 -type d -name 'macos' 2>/dev/null | sort -V | tail -n1 || true)"
            if [[ -n "${found}" && -x "${found}/bin/macdeployqt" ]]; then
                echo "${found}"
                return
            fi
        fi
    done

    echo "ERROR: Could not auto-detect Qt 6 macOS kit. Pass --qt-dir or set QT_DIR." >&2
    exit 1
}

resolve_binarycreator() {
    local dir="$1"
    if [[ -n "${dir}" ]]; then
        if [[ -x "${dir}/binarycreator" ]]; then
            echo "${dir}/binarycreator"
            return
        elif [[ -x "${dir}/bin/binarycreator" ]]; then
            echo "${dir}/bin/binarycreator"
            return
        fi
        echo "ERROR: binarycreator not found in '${dir}'." >&2
        exit 1
    fi

    if command -v binarycreator >/dev/null 2>&1; then
        command -v binarycreator
        return
    fi

    for root in "${HOME}/Qt" "/opt/Qt" "/Applications/Qt"; do
        if [[ -d "${root}/Tools/QtInstallerFramework" ]]; then
            local found
            found="$(find "${root}/Tools/QtInstallerFramework" -maxdepth 3 -type f -name 'binarycreator' 2>/dev/null | sort -V | tail -n1 || true)"
            if [[ -n "${found}" ]]; then
                echo "${found}"
                return
            fi
        fi
    done

    echo "ERROR: Could not auto-detect QtIFW binarycreator. Pass --qtifw-dir or set QTIFW_DIR." >&2
    exit 1
}

if [[ -z "${VERSION}" ]]; then
    VERSION="$(parse_version)"
fi
VERSION="${VERSION#v}"

QT_DIR="$(resolve_qt_dir "${QT_DIR}")"
MACDEPLOYQT="${QT_DIR}/bin/macdeployqt"
BINARYCREATOR="$(resolve_binarycreator "${QTIFW_DIR}")"
REPOGEN="$(dirname "${BINARYCREATOR}")/repogen"

echo "=== Hopper macOS Installer Build ==="
echo "Version       : ${VERSION}"
echo "QtDir         : ${QT_DIR}"
echo "macdeployqt   : ${MACDEPLOYQT}"
echo "binarycreator : ${BINARYCREATOR}"
echo "BuildDir      : ${BUILD_DIR}"

# --- Step 1: Build Release .app bundle ---
if [[ "${SKIP_BUILD}" -eq 0 ]]; then
    echo ""
    echo "[1/4] Configuring and building Hopper (Release)..."
    GENERATOR_ARGS=()
    if command -v ninja >/dev/null 2>&1; then
        GENERATOR_ARGS=(-G Ninja)
    fi
    cmake -S "${REPO_ROOT}" -B "${BUILD_DIR}" \
        "${GENERATOR_ARGS[@]}" \
        -DCMAKE_BUILD_TYPE=Release \
        -DHOPPER_BUILD_TESTS=OFF \
        -DCMAKE_PREFIX_PATH="${QT_DIR}"
    cmake --build "${BUILD_DIR}" --target appHopper --parallel
else
    echo ""
    echo "[1/4] Skipping CMake build (--skip-build specified)."
fi

BUILT_APP="${BUILD_DIR}/appHopper.app"
if [[ ! -d "${BUILT_APP}" ]]; then
    echo "ERROR: Built application bundle not found at '${BUILT_APP}'." >&2
    exit 1
fi

# --- Step 2: Stage .app bundle & run macdeployqt ---
echo ""
echo "[2/4] Staging appHopper.app and running macdeployqt..."
rm -rf "${PACKAGE_DATA_DIR}"
mkdir -p "${PACKAGE_DATA_DIR}"

STAGED_APP="${PACKAGE_DATA_DIR}/appHopper.app"
cp -R "${BUILT_APP}" "${STAGED_APP}"

# Ensure Hopper icon is embedded in the .app bundle Resources & Info.plist
mkdir -p "${STAGED_APP}/Contents/Resources"
cp "${CONFIG_DIR}/hopper.icns" "${STAGED_APP}/Contents/Resources/hopper.icns"
if [[ -x "/usr/libexec/PlistBuddy" && -f "${STAGED_APP}/Contents/Info.plist" ]]; then
    /usr/libexec/PlistBuddy -c "Set :CFBundleIconFile hopper.icns" "${STAGED_APP}/Contents/Info.plist" 2>/dev/null \
        || /usr/libexec/PlistBuddy -c "Add :CFBundleIconFile string hopper.icns" "${STAGED_APP}/Contents/Info.plist"
fi

"${MACDEPLOYQT}" "${STAGED_APP}" -qmldir="${REPO_ROOT}/qml" -always-overwrite

# --- Verify deployed Qt plugins and every imported QML module ---
python3 - "${REPO_ROOT}/qml" "${STAGED_APP}" <<'PYEOF'
import os, re, sys
qml_src_root, app_bundle = sys.argv[1:3]
qml_deploy_root = os.path.join(app_bundle, "Contents", "Resources", "qml")
plugins_root = os.path.join(app_bundle, "Contents", "PlugIns")

for cat in ("platforms", "sqldrivers", "imageformats"):
    p = os.path.join(plugins_root, cat)
    if not os.path.isdir(p) or not any(os.scandir(p)):
        sys.exit(f"ERROR: Deployment verification failed: missing Qt plugin category '{cat}' in {plugins_root}")

modules = set()
pat = re.compile(r"^\s*import\s+([A-Za-z][A-Za-z0-9_.]*)")
for root, _, files in os.walk(qml_src_root):
    for fn in files:
        if fn.endswith(".qml"):
            with open(os.path.join(root, fn), "r", encoding="utf-8") as f:
                for line in f:
                    m = pat.match(line)
                    if m and m.group(1) not in ("Hopper", "QML"):
                        modules.add(m.group(1))

missing = [mod for mod in sorted(modules) if not os.path.isfile(os.path.join(qml_deploy_root, *mod.split("."), "qmldir"))]
if missing:
    sys.exit(f"ERROR: Deployment verification failed: missing QML module(s) in {qml_deploy_root}: {', '.join(missing)}")
print(f"Verified {len(modules)} QML module(s) and core Qt plugins.")
PYEOF

# Re-sign bundle (ad-hoc by default) so Apple Silicon runs cleanly after macdeployqt edits frameworks
if command -v codesign >/dev/null 2>&1; then
    codesign --force --deep --sign "${CODESIGN_IDENTITY}" "${STAGED_APP}"
fi

# --- Step 3: Render QtIFW config & sync package metadata ---
echo ""
echo "[3/4] Rendering QtIFW configuration..."
GENERATED_CONFIG="${CONFIG_DIR}/config.generated.xml"
REMOTE_REPOS_BLOCK=""
if [[ -n "${UPDATE_REPO_URL}" ]]; then
    REMOTE_REPOS_BLOCK=$'\n    <RemoteRepositories>\n        <Repository>\n            <Url>'"${UPDATE_REPO_URL}"$'</Url>\n        </Repository>\n    </RemoteRepositories>\n'
fi

python3 - "${CONFIG_DIR}/config.xml.in" "${GENERATED_CONFIG}" "${VERSION}" "${REMOTE_REPOS_BLOCK}" <<'PYEOF'
import sys
tmpl_path, out_path, version, remote_repos = sys.argv[1:5]
with open(tmpl_path, "r", encoding="utf-8") as f:
    text = f.read()
text = (
    text.replace("@VERSION@", version)
    .replace("@TARGET_DIR@", "@ApplicationsDir@/Hopper")
    .replace("@ADMIN_TARGET_DIR@\n", "")
    .replace("@ADMIN_TARGET_DIR@", "")
    .replace("@RUN_PROGRAM@", "@TargetDir@/appHopper.app/Contents/MacOS/appHopper")
    .replace("@REMOTE_REPOSITORIES@", remote_repos)
)
with open(out_path, "w", encoding="utf-8", newline="\n") as f:
    f.write(text)
PYEOF

PACKAGE_XML="${PACKAGE_META_DIR}/package.xml"
ORIGINAL_PACKAGE_XML="$(cat "${PACKAGE_XML}")"
TMP_DMG_DIR="$(mktemp -d)"
cleanup() {
    printf '%s\n' "${ORIGINAL_PACKAGE_XML}" > "${PACKAGE_XML}"
    rm -rf "${TMP_DMG_DIR}"
}
trap cleanup EXIT

TODAY_DATE="$(date +%Y-%m-%d)"
python3 - "${PACKAGE_XML}" "${VERSION}" "${TODAY_DATE}" <<'PYEOF'
import re, sys
pkg_path, version, release_date = sys.argv[1:4]
with open(pkg_path, "r", encoding="utf-8") as f:
    text = f.read()
text = re.sub(r"<Version>[^<]+</Version>", f"<Version>{version}</Version>", text)
text = re.sub(r"<ReleaseDate>[^<]+</ReleaseDate>", f"<ReleaseDate>{release_date}</ReleaseDate>", text)
with open(pkg_path, "w", encoding="utf-8", newline="\n") as f:
    f.write(text)
PYEOF

# --- Step 4: Build QtIFW installer .app and wrap in .dmg ---
echo ""
echo "[4/4] Building offline installer with binarycreator and packaging .dmg..."
mkdir -p "${OUTPUT_DIR}"
INSTALLER_APP="${TMP_DMG_DIR}/Hopper-Setup-${VERSION}.app"
INSTALLER_DMG="${OUTPUT_DIR}/Hopper-Setup-${VERSION}-macos.dmg"
rm -f "${INSTALLER_DMG}"

if [[ -n "${UPDATE_REPO_URL}" ]]; then
    REPO_DIR="${INSTALLER_DIR}/repository"
    rm -rf "${REPO_DIR}"
    "${REPOGEN}" -p "${PACKAGES_DIR}" "${REPO_DIR}"
    BC_ARGS=(--hybrid -c "${GENERATED_CONFIG}" -p "${PACKAGES_DIR}" "${INSTALLER_APP}")
else
    BC_ARGS=(--offline-only -c "${GENERATED_CONFIG}" -p "${PACKAGES_DIR}" "${INSTALLER_APP}")
fi

"${BINARYCREATOR}" "${BC_ARGS[@]}"

if command -v codesign >/dev/null 2>&1; then
    codesign --force --deep --sign "${CODESIGN_IDENTITY}" "${INSTALLER_APP}"
fi

hdiutil create \
    -volname "Hopper ${VERSION} Installer" \
    -srcfolder "${TMP_DMG_DIR}" \
    -ov \
    -format UDZO \
    "${INSTALLER_DMG}"

if [[ ! -s "${INSTALLER_DMG}" ]]; then
    echo "ERROR: Generated installer DMG is missing or empty: ${INSTALLER_DMG}" >&2
    exit 1
fi

SIZE_BYTES="$(stat -f%z "${INSTALLER_DMG}")"
echo ""
echo "SUCCESS: Built macOS installer:"
echo "  Path : ${INSTALLER_DMG}"
echo "  Size : ${SIZE_BYTES} bytes"
