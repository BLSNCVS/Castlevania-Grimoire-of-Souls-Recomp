#!/usr/bin/env bash
# Prepares a native Windows build environment for the scripts of this
# repository (Git for Windows' bash, no WSL): the tool names they call
# (clang-cl-18, lld-link-18, llvm-lipo-18, python3), an xwin-style
# MSVC_SYSROOT made of junctions to the installed MSVC and Windows SDK, the
# header stand-ins, and an env.sh to source.
#
# usage: tools/windows/setup_build_env.sh <env dir> <python.exe>
#   env dir    a new folder whose path has no spaces (the build scripts don't
#              quote every path); also where the work folders can go
#   python.exe a Python 3.10+ with lief, capstone, UnityPy (and unicorn)
# Optional environment:
#   LLVM_DIR   LLVM install (default C:/Program Files/LLVM), clang-cl and lld-link 18 or newer
#   MSVC_DIR   ...\VC\Tools\MSVC\<version> (default: newest Visual Studio 2022 one found)
#   SDK_DIR    Windows Kits\10 (default C:/Program Files (x86)/Windows Kits/10)
#   SDK_VER    SDK version (default: newest)
# Then: . <env dir>/env.sh, set UNITY_IL2CPP, UNITY_WIN64, THIRD_PARTY and
# WORK in it (paths without spaces, or reached through a junction), and
# follow BUILDING.md.
set -euo pipefail
ENV_DIR="${1:?usage: setup_build_env.sh <env dir> <python.exe>}"
PY="${2:?usage: setup_build_env.sh <env dir> <python.exe>}"
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
case "$ENV_DIR" in *" "*) echo "the env dir must not contain spaces"; exit 1 ;; esac

LLVM_DIR="${LLVM_DIR:-/c/Program Files/LLVM}"
[ -x "$LLVM_DIR/bin/clang-cl.exe" ] || { echo "clang-cl not found in $LLVM_DIR/bin"; exit 1; }
if [ -z "${MSVC_DIR:-}" ]; then
    MSVC_DIR=$(ls -d "/c/Program Files/Microsoft Visual Studio/2022/"*/VC/Tools/MSVC/* \
                     "/c/Program Files (x86)/Microsoft Visual Studio/2022/"*/VC/Tools/MSVC/* 2>/dev/null | sort -V | tail -1)
fi
[ -d "$MSVC_DIR/include" ] || { echo "MSVC not found (set MSVC_DIR)"; exit 1; }
SDK_DIR="${SDK_DIR:-/c/Program Files (x86)/Windows Kits/10}"
SDK_VER="${SDK_VER:-$(ls "$SDK_DIR/Include" | sort -V | tail -1)}"
[ -f "$SDK_DIR/Include/$SDK_VER/um/windows.h" ] || { echo "Windows SDK not found (set SDK_DIR/SDK_VER)"; exit 1; }

mkdir -p "$ENV_DIR/bin" "$ENV_DIR/case_aliases"
mkdir -p "$ENV_DIR/sysroot/crt/lib" "$ENV_DIR/sysroot/sdk/include" "$ENV_DIR/sysroot/sdk/lib/um" "$ENV_DIR/sysroot/sdk/lib/ucrt"

# junctions: created by cmd from a batch file (mklink quoting is fragile on a command line)
junction() {  # link, target
    [ -e "$1" ] && return 0
    local bat
    bat="$(mktemp --suffix=.bat)"
    printf '@mklink /J "%s" "%s" >nul\r\n' "$(cygpath -w "$1")" "$(cygpath -w "$2")" > "$bat"
    cmd //c "$(cygpath -w "$bat")"
    rm -f "$bat"
}
S="$ENV_DIR/sysroot"
junction "$S/crt/include" "$MSVC_DIR/include"
junction "$S/crt/lib/x86_64" "$MSVC_DIR/lib/x64"
for d in ucrt um shared winrt; do junction "$S/sdk/include/$d" "$SDK_DIR/Include/$SDK_VER/$d"; done
junction "$S/sdk/lib/um/x86_64" "$SDK_DIR/Lib/$SDK_VER/um/x64"
junction "$S/sdk/lib/ucrt/x86_64" "$SDK_DIR/Lib/$SDK_VER/ucrt/x64"

# zlib's zconf.h wants <unistd.h>
cp "$ROOT/recomp/winbuild/unistd.h" "$ENV_DIR/case_aliases/"

# The build scripts pass MSYS paths (/e/dir/...), alone or after an option
# (/I/e/..., /Fo/e/..., /libpath:/e/...): converted to e:/... for the native tools,
# through a response file: the GameAssembly link line is longer than Windows allows.
for tool in clang-cl lld-link; do
    cat > "$ENV_DIR/bin/$tool-18" <<EOF
#!/usr/bin/env bash
rsp="\$(mktemp /tmp/$tool.XXXXXX.rsp)"
for a in "\$@"; do
    printf '"%s"\n' "\$(printf '%s' "\$a" | sed -E 's#^(/[A-Za-z]+:?|-[A-Za-z]+[:=]?)?/([a-zA-Z])/#\\1\\2:/#')"
done > "\$rsp"
MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL="*" "$LLVM_DIR/bin/$tool.exe" "@\$(cygpath -m "\$rsp")"
r=\$?; rm -f "\$rsp"; exit \$r
EOF
done
cat > "$ENV_DIR/bin/llvm-lipo-18" <<EOF
#!/usr/bin/env bash
# llvm-lipo-18 <in> -thin arm64 -output <out>
exec "$PY" -I "$(cygpath -m "$ROOT/tools/analysis/thin_macho.py")" "\$(cygpath -m "\$1")" "\$(cygpath -m "\$5")"
EOF
cat > "$ENV_DIR/bin/python3" <<EOF
#!/usr/bin/env bash
exec "$PY" "\$@"
EOF
cat > "$ENV_DIR/bin/llvm-objdump" <<EOF
#!/usr/bin/env bash
exec "$LLVM_DIR/bin/llvm-objdump.exe" "\$@"
EOF
chmod +x "$ENV_DIR/bin/"*

cat > "$ENV_DIR/env.sh" <<EOF
# source this before the build scripts
export PATH="$ENV_DIR/bin:$LLVM_DIR/bin:\$PATH"
export MSVC_SYSROOT="$ENV_DIR/sysroot"
export CASE_ALIASES="$ENV_DIR/case_aliases"
export UNITY_IL2CPP="\${UNITY_IL2CPP:-}"   # .../Editor/Data/il2cpp
export UNITY_WIN64="\${UNITY_WIN64:-}"     # .../Variations/win64_nondevelopment_il2cpp
export THIRD_PARTY="\${THIRD_PARTY:-}"     # glslang/ and SPIRV-Cross/
export WORK="\${WORK:-$ENV_DIR/work}"
EOF
echo "MSVC: $MSVC_DIR"
echo "SDK:  $SDK_DIR/Include/$SDK_VER"
echo "wrote $ENV_DIR/env.sh"
