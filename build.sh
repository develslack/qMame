#!/usr/bin/env bash
set -e

APP_NAME="qmame"
APP_DISPLAY_NAME="QMame"
APP_VERSION="0.1.0"

BUILD_DIR="build"
DIST_LINUX_DIR="dist/linux"
DIST_WIN_DIR="dist/windows"
LINUX_INSTALL_DIR="/opt/${APP_NAME}"
WIN_INSTALL_DIR="C:\\Program Files\\${APP_NAME}"

# Valores por defecto
DO_CLEAN=false
BUILD_MODE="release"
DO_INSTALL=false
DO_DEPLOY_LINUX=false
DO_DEPLOY_WIN=false
DO_RUN=false
AS_ROOT=false

# Colores para la salida en terminal
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
CYAN='\033[0;36m'
NC='\033[0m'

show_help() {
    cat << EOF
Uso: ./build.sh [OPCIONES]

Script de compilación, instalación, empaquetado y ejecución para ${APP_DISPLAY_NAME} (${APP_NAME}).
Las opciones son combinables entre sí.

Opciones:
  -h, --help               Muestra esta ayuda y sale.
  -c, --clean              Limpia compilaciones previas ('${BUILD_DIR}', Makefiles y cachés de qmake).
  -d, --debug              Compila en modo Debug para desarrollo (salida en '${BUILD_DIR}/${APP_NAME}').
  -r, --release            Compila en modo Release optimizado (por defecto).
  -i, --install            Instala la aplicación en '${LINUX_INSTALL_DIR}/' (Linux).
      --make-deploy-linux  Compila en Release y genera '${DIST_LINUX_DIR}/${APP_NAME}-<arch>.run'.
      --make-deploy-win    Compila en Release y genera '${DIST_WIN_DIR}/${APP_NAME}-<arch>.exe'.
  -x, --run                Ejecuta la aplicación tras compilar (ignorado en modos --make-deploy-*).
      --root               Ejecuta la aplicación como root (implica --run, ignorado en --make-deploy-*).

Variables de entorno opcionales:
  QMAKE      Ruta explícita a qmake para compilación nativa (ej. QMAKE=qmake6 ./build.sh).
  WIN_QMAKE  Ruta explícita a qmake de MinGW/MXE para compilación cruzada a Windows desde Linux.

Ejemplos:
  ./build.sh --clean --debug -x
  ./build.sh --clean --release --install
  ./build.sh --clean --make-deploy-linux
  ./build.sh --clean --make-deploy-win
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -h|--help) show_help; exit 0 ;;
        -c|--clean) DO_CLEAN=true; shift ;;
        -d|--debug) BUILD_MODE="debug"; shift ;;
        -r|--release) BUILD_MODE="release"; shift ;;
        -i|--install) DO_INSTALL=true; shift ;;
        --make-deploy-linux) DO_DEPLOY_LINUX=true; shift ;;
        --make-deploy-win) DO_DEPLOY_WIN=true; shift ;;
        -x|--run) DO_RUN=true; shift ;;
        --root) AS_ROOT=true; DO_RUN=true; shift ;;
        *)
            echo -e "${RED}[Error] Opción desconocida: $1${NC}"
            show_help
            exit 1
            ;;
    esac
done

if [ ! -f "${APP_NAME}.pro" ]; then
    echo -e "${RED}[Error] No se encontró '${APP_NAME}.pro' en el directorio actual.${NC}"
    exit 1
fi

if [ "$DO_DEPLOY_LINUX" = true ] || [ "$DO_DEPLOY_WIN" = true ]; then
    BUILD_MODE="release"
    if [ "$DO_RUN" = true ]; then
        echo -e "${YELLOW}[Aviso] Se omite la ejecución automática porque se solicitó --make-deploy-*.${NC}"
        DO_RUN=false
        AS_ROOT=false
    fi
fi

HOST_OS="$(uname -s)"
IS_WINDOWS_HOST=false
case "${HOST_OS}" in
    MINGW*|MSYS*|CYGWIN*) IS_WINDOWS_HOST=true ;;
esac

CORES=$(nproc 2>/dev/null || echo 2)

detect_native_qmake() {
    if [ -n "${QMAKE:-}" ] && command -v "${QMAKE}" &> /dev/null; then
        echo "${QMAKE}"
    elif command -v qmake-qt5 &> /dev/null; then
        echo "qmake-qt5"
    elif command -v qmake &> /dev/null; then
        echo "qmake"
    elif command -v qmake6 &> /dev/null; then
        echo "qmake6"
    else
        echo ""
    fi
}

detect_win_qmake() {
    if [ -n "${WIN_QMAKE:-}" ] && command -v "${WIN_QMAKE}" &> /dev/null; then
        echo "${WIN_QMAKE}"
        return
    fi

    if [ "$IS_WINDOWS_HOST" = true ]; then
        detect_native_qmake
        return
    fi

    for candidate in \
        x86_64-w64-mingw32.shared-qmake-qt5 \
        x86_64-w64-mingw32.shared-qmake-qt6 \
        mingw64-qmake-qt5 \
        mingw64-qmake-qt6; do
        if command -v "${candidate}" &> /dev/null; then
            echo "${candidate}"
            return
        fi
    done
    echo ""
}

copy_project_assets() {
    local dest_root="$1"
    mkdir -p "${dest_root}/icons"

    if [ -d "resources/icons" ] && [ "$(ls -A resources/icons 2>/dev/null)" ]; then
        cp -r resources/icons/. "${dest_root}/icons/"
    fi
}

generate_desktop_file() {
    local dest_file="$1"
    local icon_value="applications-games"

    if [ -f "resources/icons/${APP_NAME}.svg" ]; then
        icon_value="${LINUX_INSTALL_DIR}/icons/${APP_NAME}.svg"
    elif [ -f "resources/icons/${APP_NAME}.png" ]; then
        icon_value="${LINUX_INSTALL_DIR}/icons/${APP_NAME}.png"
    fi

    cat > "${dest_file}" << EOF
[Desktop Entry]
Version=${APP_VERSION}
Type=Application
Name=${APP_DISPLAY_NAME}
GenericName=Frontend Arcade MAME
Comment=Interfaz gráfica moderna en Qt/C++ para gestionar y ejecutar ROMs de MAME
Exec=${LINUX_INSTALL_DIR}/bin/${APP_NAME}
Icon=${icon_value}
Terminal=false
Categories=Game;Emulator;Qt;
StartupNotify=true
EOF
}

compile_project() {
    local qmake_bin="$1"
    local out_dir="$2"
    local mode="$3"
    local prefix="$4"
    local make_cmd="make"

    if [ "$IS_WINDOWS_HOST" = true ] && command -v mingw32-make &> /dev/null; then
        make_cmd="mingw32-make"
    fi

    mkdir -p "${out_dir}"
    local qt_ver
    qt_ver=$("${qmake_bin}" -query QT_VERSION 2>/dev/null || echo "desconocida")

    echo -e "${GREEN}==> Configurando ${APP_NAME} con ${qmake_bin} (Qt ${qt_ver} | Modo: ${mode})...${NC}"
    "${qmake_bin}" "${APP_NAME}.pro" \
        "CONFIG+=${mode}" \
        "PREFIX=${prefix}" \
        "DESTDIR=$(realpath -m "${out_dir}")" \
        -o "${out_dir}/Makefile"

    echo -e "${GREEN}==> Compilando con ${CORES} hilos...${NC}"
    "${make_cmd}" -C "${out_dir}" -j"${CORES}"
}

if [ "$DO_CLEAN" = true ]; then
    echo -e "${YELLOW}==> Limpiando archivos de compilación previos...${NC}"
    rm -rf "${BUILD_DIR}" Makefile Makefile.Debug Makefile.Release .qmake.stash
fi

mkdir -p "${BUILD_DIR}"

if [ "$DO_DEPLOY_LINUX" = true ]; then
    if [ "$IS_WINDOWS_HOST" = true ]; then
        echo -e "${RED}[Error] --make-deploy-linux debe ejecutarse en un entorno Linux.${NC}"
        exit 1
    fi

    QMAKE_BIN=$(detect_native_qmake)
    [ -z "${QMAKE_BIN}" ] && echo -e "${RED}[Error] No se encontró qmake.${NC}" && exit 1

    compile_project "${QMAKE_BIN}" "${BUILD_DIR}" "release" "${LINUX_INSTALL_DIR}"

    BIN_PATH="${BUILD_DIR}/${APP_NAME}"
    [ ! -f "${BIN_PATH}" ] && echo -e "${RED}[Error] No se encontró '${BIN_PATH}'.${NC}" && exit 1

    ARCH=$(uname -m)
    STAGE_DIR="${BUILD_DIR}/deploy_stage_linux"
    mkdir -p "${DIST_LINUX_DIR}"
    RUN_OUTPUT="${DIST_LINUX_DIR}/${APP_NAME}-${ARCH}.run"

    echo -e "${CYAN}==> Preparando paquete autocontenido Linux (${ARCH})...${NC}"
    rm -rf "${STAGE_DIR}"
    mkdir -p "${STAGE_DIR}/bin" "${STAGE_DIR}/libs" "${STAGE_DIR}/plugins"

    cp "${BIN_PATH}" "${STAGE_DIR}/bin/${APP_NAME}"
    strip --strip-unneeded "${STAGE_DIR}/bin/${APP_NAME}" 2>/dev/null || true
    copy_project_assets "${STAGE_DIR}"

    cat > "${STAGE_DIR}/bin/qt.conf" << EOF
[Paths]
Prefix = ..
Plugins = plugins
Libraries = libs
EOF

    QT_LIBS=$(ldd "${BIN_PATH}" | awk '/=> \// {print $3}' | grep -E '/lib(Qt[56]|icu)' || true)
    for lib in ${QT_LIBS}; do
        [ -f "${lib}" ] && cp -Ln "${lib}" "${STAGE_DIR}/libs/"
    done

    QT_PLUGINS_DIR=$("${QMAKE_BIN}" -query QT_INSTALL_PLUGINS)
    for plugin_subdir in iconengines imageformats platforms platformthemes xcbglintegrations; do
        [ -d "${QT_PLUGINS_DIR}/${plugin_subdir}" ] && cp -r "${QT_PLUGINS_DIR}/${plugin_subdir}" "${STAGE_DIR}/plugins/"
    done

    PLUGIN_LIBS=$(find "${STAGE_DIR}/plugins" -name "*.so" -exec ldd {} + 2>/dev/null \
        | awk '/=> \// {print $3}' | grep -E '/lib(Qt[56]|icu)' | sort -u || true)
    for plib in ${PLUGIN_LIBS}; do
        [ -f "${plib}" ] && cp -Ln "${plib}" "${STAGE_DIR}/libs/"
    done

    if command -v patchelf &> /dev/null; then
        patchelf --set-rpath '$ORIGIN/../libs' "${STAGE_DIR}/bin/${APP_NAME}" 2>/dev/null || true
        find "${STAGE_DIR}/libs" -type f -name "*.so*" -exec patchelf --set-rpath '$ORIGIN' {} + 2>/dev/null || true
        find "${STAGE_DIR}/plugins" -type f -name "*.so" -exec patchelf --set-rpath '$ORIGIN/../../libs' {} + 2>/dev/null || true
    fi

    find "${STAGE_DIR}/libs" "${STAGE_DIR}/plugins" -type f -name "*.so*" -exec strip --strip-unneeded {} + 2>/dev/null || true
    generate_desktop_file "${STAGE_DIR}/${APP_NAME}.desktop"

    PAYLOAD_TAR="${BUILD_DIR}/payload_linux.tar.gz"
    tar -czf "${PAYLOAD_TAR}" -C "${STAGE_DIR}" .

    cat > "${RUN_OUTPUT}" << 'EOF'
#!/usr/bin/env bash
set -e

APP_NAME="qmame"
APP_DISPLAY_NAME="QMame"
INSTALL_DIR="/opt/${APP_NAME}"

if [ "$(id -u)" -ne 0 ]; then
    echo "==> Se requieren permisos de root para instalar ${APP_DISPLAY_NAME} en ${INSTALL_DIR}..."
    if command -v sudo &> /dev/null; then
        exec sudo bash "$0" "$@"
    elif command -v pkexec &> /dev/null; then
        exec pkexec bash "$0" "$@"
    else
        exec su -c "bash '$0' $*"
    fi
fi

echo "==> Instalando ${APP_DISPLAY_NAME} en ${INSTALL_DIR}..."
rm -rf "${INSTALL_DIR}"
mkdir -p "${INSTALL_DIR}"

ARCHIVE_LINE=$(awk '/^__ARCHIVE_BELOW__/ {print NR + 1; exit 0;}' "$0")
tail -n+"${ARCHIVE_LINE}" "$0" | tar -xzf - -C "${INSTALL_DIR}"

chmod 755 "${INSTALL_DIR}/bin/${APP_NAME}"
ln -sf "${INSTALL_DIR}/bin/${APP_NAME}" "/usr/local/bin/${APP_NAME}"

if [ -f "${INSTALL_DIR}/${APP_NAME}.desktop" ]; then
    mkdir -p /usr/share/applications
    cp "${INSTALL_DIR}/${APP_NAME}.desktop" "/usr/share/applications/${APP_NAME}.desktop"
fi

echo "==> ${APP_DISPLAY_NAME} instalado correctamente en ${INSTALL_DIR}."
exit 0

__ARCHIVE_BELOW__
EOF

    cat "${PAYLOAD_TAR}" >> "${RUN_OUTPUT}"
    chmod +x "${RUN_OUTPUT}"
    rm -rf "${STAGE_DIR}" "${PAYLOAD_TAR}"
    echo -e "${GREEN}==> Instalador Linux generado: ${RUN_OUTPUT}${NC}"
fi

if [ "$DO_DEPLOY_WIN" = true ]; then
    WIN_QMAKE_BIN=$(detect_win_qmake)
    [ -z "${WIN_QMAKE_BIN}" ] && echo -e "${RED}[Error] No se encontró toolchain Qt/MinGW para Windows.${NC}" && exit 1

    WIN_BUILD_DIR="${BUILD_DIR}/win_release"
    compile_project "${WIN_QMAKE_BIN}" "${WIN_BUILD_DIR}" "release" "${WIN_INSTALL_DIR}"

    WIN_BIN_PATH=""
    for candidate in "${WIN_BUILD_DIR}/${APP_NAME}.exe" "${WIN_BUILD_DIR}/release/${APP_NAME}.exe"; do
        [ -f "${candidate}" ] && WIN_BIN_PATH="${candidate}" && break
    done
    [ -z "${WIN_BIN_PATH}" ] && echo -e "${RED}[Error] No se encontró '${APP_NAME}.exe'.${NC}" && exit 1

    STAGE_WIN_DIR="${BUILD_DIR}/deploy_stage_win"
    mkdir -p "${DIST_WIN_DIR}"
    EXE_OUTPUT="${DIST_WIN_DIR}/${APP_NAME}-x86_64.exe"

    rm -rf "${STAGE_WIN_DIR}"
    mkdir -p "${STAGE_WIN_DIR}/bin" "${STAGE_WIN_DIR}/libs" "${STAGE_WIN_DIR}/plugins"
    cp "${WIN_BIN_PATH}" "${STAGE_WIN_DIR}/bin/${APP_NAME}.exe"
    copy_project_assets "${STAGE_WIN_DIR}"

    cat > "${STAGE_WIN_DIR}/bin/qt.conf" << EOF
[Paths]
Prefix = ..
Plugins = plugins
Libraries = libs
EOF
    echo -e "${GREEN}==> Estructura de despliegue Windows preparada en ${STAGE_WIN_DIR}${NC}"
fi

if [ "$DO_DEPLOY_LINUX" = false ] && [ "$DO_DEPLOY_WIN" = false ]; then
    QMAKE_BIN=$(detect_native_qmake)
    [ -z "${QMAKE_BIN}" ] && echo -e "${RED}[Error] No se encontró qmake en el sistema.${NC}" && exit 1

    compile_project "${QMAKE_BIN}" "${BUILD_DIR}" "${BUILD_MODE}" "${LINUX_INSTALL_DIR}"

    if [ "$IS_WINDOWS_HOST" = true ]; then
        BIN_PATH="${BUILD_DIR}/${APP_NAME}.exe"
    else
        BIN_PATH="${BUILD_DIR}/${APP_NAME}"
    fi

    echo -e "${GREEN}==> Compilación exitosa: ${BIN_PATH}${NC}"

    if [ "$DO_INSTALL" = true ] && [ "$IS_WINDOWS_HOST" = false ]; then
        echo -e "${YELLOW}==> Instalando ${APP_DISPLAY_NAME} en ${LINUX_INSTALL_DIR}/...${NC}"
        TMP_DESKTOP="${BUILD_DIR}/${APP_NAME}.desktop"
        generate_desktop_file "${TMP_DESKTOP}"

        INSTALL_CMD="mkdir -p '${LINUX_INSTALL_DIR}/bin' '${LINUX_INSTALL_DIR}/icons' && \
                     cp '${BIN_PATH}' '${LINUX_INSTALL_DIR}/bin/${APP_NAME}' && \
                     chmod 755 '${LINUX_INSTALL_DIR}/bin/${APP_NAME}' && \
                     ln -sf '${LINUX_INSTALL_DIR}/bin/${APP_NAME}' '/usr/local/bin/${APP_NAME}' && \
                     cp '${TMP_DESKTOP}' '/usr/share/applications/${APP_NAME}.desktop'"

        if [ -d "resources/icons" ] && [ "$(ls -A resources/icons 2>/dev/null)" ]; then
            INSTALL_CMD="${INSTALL_CMD} && cp -r resources/icons/. '${LINUX_INSTALL_DIR}/icons/'"
        fi

        if [ "$(id -u)" -eq 0 ]; then
            eval "${INSTALL_CMD}"
        elif command -v sudo &> /dev/null; then
            sudo bash -c "${INSTALL_CMD}"
        elif command -v pkexec &> /dev/null; then
            pkexec bash -c "${INSTALL_CMD}"
        else
            su -c "${INSTALL_CMD}"
        fi
        rm -f "${TMP_DESKTOP}"
        echo -e "${GREEN}==> Instalación completada en ${LINUX_INSTALL_DIR}/bin/${APP_NAME}${NC}"
    fi

    if [ "$DO_RUN" = true ]; then
        if [ "$DO_INSTALL" = true ] && [ "$IS_WINDOWS_HOST" = false ]; then
            EXEC_TARGET="${LINUX_INSTALL_DIR}/bin/${APP_NAME}"
        else
            EXEC_TARGET="./${BIN_PATH}"
        fi

        if [ "$AS_ROOT" = true ] && [ "$IS_WINDOWS_HOST" = false ]; then
            if [ "$(id -u)" -eq 0 ]; then
                "${EXEC_TARGET}"
            elif command -v pkexec &> /dev/null; then
                pkexec env DISPLAY="$DISPLAY" XAUTHORITY="$XAUTHORITY" "$(realpath "${EXEC_TARGET}")"
            elif command -v sudo &> /dev/null; then
                sudo -E "${EXEC_TARGET}"
            else
                su -c "${EXEC_TARGET}"
            fi
        else
            "${EXEC_TARGET}"
        fi
    fi
fi
