#!/usr/bin/env bash
set -euo pipefail

# Builds Hopper in Release mode, deploys Qt/QML dependencies, and creates a
# Linux Qt Installer Framework (.run) offline installer.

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
SKIP_BUILD=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]
  --qt-dir PATH           Path to Qt 6 kit (e.g. /opt/Qt/6.9.1/gcc_64)
  --qtifw-dir PATH        Path to QtIFW bin directory (containing binarycreator)
  --build-dir PATH        CMake build directory (default: <repo>/build-release)
  --version X.Y.Z         Override version (default: parsed from CMakeLists.txt)
  --update-repo-url URL   Optional remote repository URL (enables --hybrid)
  --skip-build            Skip CMake configure/build and reuse existing binary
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
        elif [[ "$(basename "${dir}")" == "bin" && ( -x "${dir}/qmake" || -x "${dir}/qmake6" ) ]]; then
            dir="$(cd "${dir}/.." && pwd)"
        fi
        echo "${dir}"
        return
    fi

    if command -v qmake6 >/dev/null 2>&1; then
        qmake6 -query QT_INSTALL_PREFIX
        return
    elif command -v qmake >/dev/null 2>&1; then
        qmake -query QT_INSTALL_PREFIX
        return
    fi

    for root in "${HOME}/Qt" "/opt/Qt"; do
        if [[ -d "${root}" ]]; then
            local found
            found="$(find "${root}" -maxdepth 2 -type d -name 'gcc_64' 2>/dev/null | sort -V | tail -n1 || true)"
            if [[ -n "${found}" ]]; then
                echo "${found}"
                return
            fi
        fi
    done

    echo "ERROR: Could not auto-detect Qt 6 installation. Pass --qt-dir or set QT_DIR." >&2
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

    for root in "${HOME}/Qt" "/opt/Qt" "/usr/local"; do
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
BINARYCREATOR="$(resolve_binarycreator "${QTIFW_DIR}")"
REPOGEN="$(dirname "${BINARYCREATOR}")/repogen"
ARCH="$(uname -m)"
case "${ARCH}" in
    x86_64) ARCH_LABEL="x64" ;;
    aarch64|arm64) ARCH_LABEL="arm64" ;;
    *) ARCH_LABEL="${ARCH}" ;;
esac

echo "=== Hopper Linux Installer Build ==="
echo "Version       : ${VERSION}"
echo "Arch          : ${ARCH_LABEL}"
echo "QtDir         : ${QT_DIR}"
echo "binarycreator : ${BINARYCREATOR}"
echo "BuildDir      : ${BUILD_DIR}"

# --- Step 1: Build Release binary ---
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

BUILT_BIN="${BUILD_DIR}/appHopper"
if [[ ! -x "${BUILT_BIN}" ]]; then
    echo "ERROR: Built executable not found at '${BUILT_BIN}'." >&2
    exit 1
fi

# --- Step 2: Stage binary, icon, and Qt/QML runtime ---
echo ""
echo "[2/4] Staging executable and deploying Qt/QML runtime..."
rm -rf "${PACKAGE_DATA_DIR}"
mkdir -p "${PACKAGE_DATA_DIR}"

cp "${BUILT_BIN}" "${PACKAGE_DATA_DIR}/appHopper"
chmod +x "${PACKAGE_DATA_DIR}/appHopper"
cp "${CONFIG_DIR}/hopper-logo.png" "${PACKAGE_DATA_DIR}/hopper.png"

deploy_qt_runtime_manual() {
    local qt_lib_dir="${QT_DIR}/lib"
    local qt_plugins_dir="${QT_DIR}/plugins"
    local qt_qml_dir="${QT_DIR}/qml"

    mkdir -p "${PACKAGE_DATA_DIR}/lib" "${PACKAGE_DATA_DIR}/plugins" "${PACKAGE_DATA_DIR}/qml"

    # Copy core Qt plugin categories needed by Hopper (Quick, Widgets, SQL, SVG, Network/TLS)
    for plugin_cat in platforms platforminputcontexts xcbglintegrations wayland-decoration-client \
                      wayland-graphics-integration-client wayland-shell-integration \
                      iconengines imageformats networkinformation sqldrivers tls generic; do
        if [[ -d "${qt_plugins_dir}/${plugin_cat}" ]]; then
            cp -a "${qt_plugins_dir}/${plugin_cat}" "${PACKAGE_DATA_DIR}/plugins/"
        fi
    done

    # Copy QML modules used by Hopper
    for qml_mod in QML QtCore QtQml QtQuick Qt; do
        if [[ -d "${qt_qml_dir}/${qml_mod}" ]]; then
            cp -a "${qt_qml_dir}/${qml_mod}" "${PACKAGE_DATA_DIR}/qml/"
        fi
    done

    # Collect transitive Qt/ICU shared libraries referenced by binary, plugins, and QML modules
    copy_qt_deps() {
        local target="$1"
        LD_LIBRARY_PATH="${qt_lib_dir}:${LD_LIBRARY_PATH:-}" ldd "${target}" 2>/dev/null \
            | awk '/=>/ {print $3}' \
            | grep -E "^${qt_lib_dir}/" || true
    }

    declare -A COPIED_LIBS=()
    local queue=()
    queue+=("${PACKAGE_DATA_DIR}/appHopper")
    while IFS= read -r -d '' sofile; do
        queue+=("${sofile}")
    done < <(find "${PACKAGE_DATA_DIR}/plugins" "${PACKAGE_DATA_DIR}/qml" -type f -name '*.so*' -print0)

    local idx=0
    while [[ ${idx} -lt ${#queue[@]} ]]; do
        local current="${queue[${idx}]}"
        idx=$((idx + 1))
        while IFS= read -r libpath; do
            [[ -z "${libpath}" || ! -e "${libpath}" ]] && continue
            local base
            base="$(basename "${libpath}")"
            if [[ -z "${COPIED_LIBS[${base}]:-}" ]]; then
                COPIED_LIBS["${base}"]=1
                local real_lib
                real_lib="$(readlink -f "${libpath}")"
                local real_base
                real_base="$(basename "${real_lib}")"
                cp -a "${real_lib}" "${PACKAGE_DATA_DIR}/lib/${real_base}"
                if [[ "${base}" != "${real_base}" ]]; then
                    ln -sf "${real_base}" "${PACKAGE_DATA_DIR}/lib/${base}"
                fi
                queue+=("${PACKAGE_DATA_DIR}/lib/${real_base}")
            fi
        done < <(copy_qt_deps "${current}")
    done

    # Write qt.conf so Qt locates bundled plugins and QML modules relative to appHopper
    cat > "${PACKAGE_DATA_DIR}/qt.conf" <<'QTCNF'
[Paths]
Prefix = .
Libraries = lib
Plugins = plugins
Imports = qml
Qml2Imports = qml
QTCNF

    # Patch RPATH so appHopper and bundled Qt libraries resolve from $ORIGIN/lib without LD_LIBRARY_PATH
    if command -v patchelf >/dev/null 2>&1; then
        patchelf --set-rpath '$ORIGIN/lib' "${PACKAGE_DATA_DIR}/appHopper"
        find "${PACKAGE_DATA_DIR}/lib" -maxdepth 1 -type f -name '*.so*' -exec patchelf --set-rpath '$ORIGIN' {} \; 2>/dev/null || true
    else
        echo "WARNING: patchelf not found; appHopper will rely on embedded RPATH or LD_LIBRARY_PATH." >&2
    fi
}

LINUXDEPLOYQT_BIN="${LINUXDEPLOYQT:-$(command -v linuxdeployqt || true)}"
if [[ -n "${LINUXDEPLOYQT_BIN}" && -x "${LINUXDEPLOYQT_BIN}" ]]; then
    echo "Using linuxdeployqt: ${LINUXDEPLOYQT_BIN}"
    export PATH="${QT_DIR}/bin:${PATH}"
    export LD_LIBRARY_PATH="${QT_DIR}/lib:${LD_LIBRARY_PATH:-}"
    "${LINUXDEPLOYQT_BIN}" "${PACKAGE_DATA_DIR}/appHopper" \
        -qmldir="${REPO_ROOT}/qml" \
        -bundle-non-qt-libs \
        -no-translations \
        -unsupported-allow-new-glibc
else
    echo "linuxdeployqt not found; bundling Qt 6 runtime libraries, plugins, and QML modules..."
    deploy_qt_runtime_manual
fi

# --- Verify deployed Qt plugins and every imported QML module ---
python3 - "${REPO_ROOT}/qml" "${PACKAGE_DATA_DIR}" <<'PYEOF'
import os, re, sys
qml_src_root, data_dir = sys.argv[1:3]
qml_deploy_root = os.path.join(data_dir, "qml")
plugins_root = os.path.join(data_dir, "plugins")

for cat in ("platforms", "sqldrivers", "imageformats", "tls"):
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

# --- Step 3: Render QtIFW config & sync package metadata ---
echo ""
echo "[3/4] Rendering QtIFW configuration..."
GENERATED_CONFIG="${CONFIG_DIR}/config.generated.xml"
ADMIN_TARGET_DIR_LINE="    <AdminTargetDir>/opt/Hopper</AdminTargetDir>"
REMOTE_REPOS_BLOCK=""
if [[ -n "${UPDATE_REPO_URL}" ]]; then
    REMOTE_REPOS_BLOCK=$'\n    <RemoteRepositories>\n        <Repository>\n            <Url>'"${UPDATE_REPO_URL}"$'</Url>\n        </Repository>\n    </RemoteRepositories>\n'
fi

python3 - "${CONFIG_DIR}/config.xml.in" "${GENERATED_CONFIG}" "${VERSION}" "${ADMIN_TARGET_DIR_LINE}" "${REMOTE_REPOS_BLOCK}" <<'PYEOF'
import sys
tmpl_path, out_path, version, admin_dir, remote_repos = sys.argv[1:6]
with open(tmpl_path, "r", encoding="utf-8") as f:
    text = f.read()
text = (
    text.replace("@VERSION@", version)
    .replace("@TARGET_DIR@", "@HomeDir@/Hopper")
    .replace("@ADMIN_TARGET_DIR@", admin_dir)
    .replace("@RUN_PROGRAM@", "@TargetDir@/appHopper")
    .replace("@REMOTE_REPOSITORIES@", remote_repos)
)
with open(out_path, "w", encoding="utf-8", newline="\n") as f:
    f.write(text)
PYEOF

PACKAGE_XML="${PACKAGE_META_DIR}/package.xml"
ORIGINAL_PACKAGE_XML="$(cat "${PACKAGE_XML}")"
cleanup_package_xml() {
    printf '%s\n' "${ORIGINAL_PACKAGE_XML}" > "${PACKAGE_XML}"
}
trap cleanup_package_xml EXIT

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

# --- Step 4: Build offline installer ---
echo ""
echo "[4/4] Building offline installer with binarycreator..."
mkdir -p "${OUTPUT_DIR}"
INSTALLER_OUT="${OUTPUT_DIR}/Hopper-Setup-${VERSION}-linux-${ARCH_LABEL}.run"
rm -f "${INSTALLER_OUT}"

if [[ -n "${UPDATE_REPO_URL}" ]]; then
    REPO_DIR="${INSTALLER_DIR}/repository"
    rm -rf "${REPO_DIR}"
    "${REPOGEN}" -p "${PACKAGES_DIR}" "${REPO_DIR}"
    BC_ARGS=(--hybrid -c "${GENERATED_CONFIG}" -p "${PACKAGES_DIR}" "${INSTALLER_OUT}")
else
    BC_ARGS=(--offline-only -c "${GENERATED_CONFIG}" -p "${PACKAGES_DIR}" "${INSTALLER_OUT}")
fi

"${BINARYCREATOR}" "${BC_ARGS[@]}"
chmod +x "${INSTALLER_OUT}"

if [[ ! -s "${INSTALLER_OUT}" ]]; then
    echo "ERROR: Generated installer is missing or empty: ${INSTALLER_OUT}" >&2
    exit 1
fi

SIZE_BYTES="$(stat -c%s "${INSTALLER_OUT}")"
echo ""
echo "SUCCESS: Built Linux installer:"
echo "  Path : ${INSTALLER_OUT}"
echo "  Size : ${SIZE_BYTES} bytes"
