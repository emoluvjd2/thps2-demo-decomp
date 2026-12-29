#!/bin/bash
# build.sh — Build the demo's executable from the decompiled sources
#
# Usage:
#   bash build.sh              # Compile every C++ unit, assemble every .S unit,
#                              # then link the image with SLINK
#   bash build.sh --compile    # Compile and assemble only (no link)
#   bash build.sh --compile --jobs 8 # Compile with eight TU workers
#   bash build.sh --link       # Link only (assumes TUs already compiled)
#   bash build.sh --clean      # Remove build artifacts
#
# Produces: output/native/rebuilt.bin (raw image at 0x80010000), rebuilt.map
# and rebuilt.sym, and reports how many bytes differ from the demo. Then writes
# the executable file, output/native/SLUS_900.86, and compares it with the demo's.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SRC_DIR="$SCRIPT_DIR/src"
OBJ_DIR="$SCRIPT_DIR/output/obj"
PSYQ_OBJ_DIR="$SCRIPT_DIR/output/psyq_obj"
TMP_DIR="$SCRIPT_DIR/output/tmp"
OUTPUT_DIR="$SCRIPT_DIR/output"
# The canonical toolchain is defined once, by the verifier: EGCS 1.1.1 through
# its pinned wrapper, Sony's ASPSX.EXE and DMPSX.EXE, and SN's SLINK.EXE.
# Their paths are taken from the verifier only after verification.
EGCS_COMPILER_VERIFIER="$SCRIPT_DIR/toolchain/verify_toolchain.py"
CC1=""
ASPSX_EXE=""
DMPSX_EXE=""
COMPILER_IDENTITY=""
ASPSX_ASSEMBLE="$SCRIPT_DIR/tools/aspsx_assemble.py"
PREPARE_FOR_ASPSX="$SCRIPT_DIR/tools/prepare_for_aspsx.py"
CANONICAL_TOOLCHAIN_HELPER="$SCRIPT_DIR/tools/canonical_compiler.py"
GENERATE_SQRTTAB="$SCRIPT_DIR/tools/generate_sqrttab.py"
BUILD_CACHE_HELPER="$SCRIPT_DIR/tools/build_object_cache.sh"
TU_DEPENDENCY_HELPER="$SCRIPT_DIR/tools/list_tu_dependencies.py"
PSYQ_SDK_HEADER_HELPER="$SCRIPT_DIR/tools/psyq_sdk_headers.py"
PSYQ_SDK_HEADER_MANIFEST="$SCRIPT_DIR/tools/psyq_4_6_headers.sha256"
PSYQ_RUNNER_HELPER="$SCRIPT_DIR/tools/psyq_runner.py"
source "$BUILD_CACHE_HELPER"

assembly_pipeline_identity() {
    sha256sum -- \
        "$PREPARE_FOR_ASPSX" \
        "$ASPSX_ASSEMBLE" \
        "$DMPSX_EXE" \
        "$CANONICAL_TOOLCHAIN_HELPER" \
        | sha256sum \
        | awk '{print $1}'
}

# Build options
TU_FLAGS_FILE="$SCRIPT_DIR/tools/tu_compiler_flags.sh"
source "$TU_FLAGS_FILE"
DO_COMPILE=true
DO_LINK=true
BUILD_JOBS="${THPS2_BUILD_JOBS:-4}"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --compile) DO_LINK=false; shift ;;
        --link) DO_COMPILE=false; shift ;;
        --jobs)
            if (( $# < 2 )); then
                echo "Error: --jobs requires a positive integer." >&2
                exit 2
            fi
            BUILD_JOBS="$2"
            shift 2
            ;;
        --jobs=*) BUILD_JOBS="${1#--jobs=}"; shift ;;
        --clean)
            echo "Cleaning build artifacts..."
            rm -rf "$OBJ_DIR"
            rm -rf "$PSYQ_OBJ_DIR"
            rm -rf "$TMP_DIR"
            rm -rf "$OUTPUT_DIR/native"
            exit 0
            ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

if ! $DO_COMPILE && ! $DO_LINK; then
    echo "Error: use --compile or --link, not both. Without either, build.sh does both steps." >&2
    exit 2
fi
if [[ ! "$BUILD_JOBS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: --jobs requires a positive integer (got '$BUILD_JOBS')." >&2
    exit 2
fi

PYTHON_BIN="$(command -v python3)"
PSYQ_INCLUDE_ROOT=""
ASSEMBLY_PIPELINE_START_IDENTITY=""
canonical_compiler_identity() {
    "$PYTHON_BIN" "$EGCS_COMPILER_VERIFIER" --check --print identity
}

if $DO_COMPILE; then
    if ! CANONICAL_COMPILER_DETAILS="$("$PYTHON_BIN" "$EGCS_COMPILER_VERIFIER" \
            --check --print cxx --print aspsx --print dmpsx --print identity)"; then
        echo "Canonical stock compiler validation failed; refusing compilation." >&2
        exit 1
    fi
    {
        IFS= read -r CC1
        IFS= read -r ASPSX_EXE
        IFS= read -r DMPSX_EXE
        IFS= read -r COMPILER_IDENTITY
    } <<< "$CANONICAL_COMPILER_DETAILS"
    if [ -z "$CC1" ] || [ -z "$ASPSX_EXE" ] || [ -z "$DMPSX_EXE" ] \
            || [ -z "$COMPILER_IDENTITY" ]; then
        echo "Canonical stock compiler validation returned no compiler; refusing compilation." >&2
        exit 1
    fi
    if ! PSYQ_INCLUDE_ROOT="$("$PYTHON_BIN" "$PSYQ_SDK_HEADER_HELPER" \
            --check --print-include-root)"; then
        echo "Psy-Q 4.6 SDK header validation failed; refusing compilation." >&2
        exit 1
    fi
    if ! ASSEMBLY_PIPELINE_START_IDENTITY="$(assembly_pipeline_identity)"; then
        echo "Assembly-pipeline validation failed; refusing compilation." >&2
        exit 1
    fi
fi

mkdir -p "$OBJ_DIR" "$PSYQ_OBJ_DIR" "$TMP_DIR"

# ===========================================================================
# Phase 1: Compile all TUs to .o files
# ===========================================================================
if $DO_COMPILE; then
    echo "=== Phase 1: Compiling TUs ==="

    # A cached object is valid only when every source-level and toolchain input
    # which can affect it is older. Each TU gets its actual transitive project
    # headers below; unrelated headers no longer invalidate the entire build.
    # The preprocessor's command has one definition, in canonical_compiler.py.
    # The language of a unit decides which names are defined for it.
    if ! CPP_COMMAND_LINES="$("$PYTHON_BIN" "$CANONICAL_TOOLCHAIN_HELPER" \
            --preprocessor UNIT.cpp)" \
        || ! ASM_CPP_COMMAND_LINES="$("$PYTHON_BIN" "$CANONICAL_TOOLCHAIN_HELPER" \
            --preprocessor UNIT.S)"; then
        echo "The preprocessor's command is not available; refusing compilation." >&2
        exit 1
    fi
    mapfile -t CPP_COMMAND <<< "$CPP_COMMAND_LINES"
    mapfile -t ASM_CPP_COMMAND <<< "$ASM_CPP_COMMAND_LINES"
    CPP_BIN="${CPP_COMMAND[0]}"

    # The checked-in SQRTTAB initializer is a reproducible source artifact.
    # Refuse to compile a hand-edited or stale table.
    "$PYTHON_BIN" "$GENERATE_SQRTTAB" --check

    # Cache the complete runner selection identity as well as the resolved host
    # executable. This invalidates objects when an override switches between
    # wibo and Wine, without making Wine a mandatory dependency for wibo users.
    RUNNER_QUERY_FILE="$TMP_DIR/psyq_runner.query.$$"
    if ! "$PYTHON_BIN" - "$SCRIPT_DIR/tools" > "$RUNNER_QUERY_FILE" <<'PY'
import json
import os
import shutil
import sys
from pathlib import Path

sys.path.insert(0, sys.argv[1])
from psyq_runner import select_psyq_runner

runner = select_psyq_runner()
resolved = []
for index, token in enumerate(runner.command):
    candidate = Path(token).expanduser()
    path = None
    if candidate.is_file():
        path = candidate.resolve()
    elif index == 0 or (not token.startswith("-") and "=" not in token):
        found = shutil.which(token)
        if found:
            path = Path(found).resolve()
    if path is not None and path not in resolved:
        resolved.append(path)

if not resolved:
    raise SystemExit(
        f"selected Psy-Q runner executable was not found: {runner.command[0]}"
    )

identity = json.dumps(
    {
        "command": runner.command,
        "resolved": [os.fspath(path) for path in resolved],
        "source": runner.source,
    },
    sort_keys=True,
    separators=(",", ":"),
)
items = [identity, *(os.fspath(path) for path in resolved)]
sys.stdout.buffer.write(b"\0".join(item.encode() for item in items) + b"\0")
PY
    then
        rm -f "$RUNNER_QUERY_FILE"
        echo "Unable to resolve the selected Psy-Q runner." >&2
        exit 1
    fi
    mapfile -d '' -t PSYQ_RUNNER_DETAILS < "$RUNNER_QUERY_FILE"
    rm -f "$RUNNER_QUERY_FILE"
    PSYQ_RUNNER_IDENTITY="${PSYQ_RUNNER_DETAILS[0]}"
    PSYQ_RUNNER_DEPENDENCIES=("${PSYQ_RUNNER_DETAILS[@]:1}")
    PSYQ_RUNNER_STAMP="$TMP_DIR/psyq_runner.selection"
    update_dependency_stamp "$PSYQ_RUNNER_STAMP" "$PSYQ_RUNNER_IDENTITY"

    # Key every TU object to the verified compiler identity (every pinned
    # compiler input and its SHA-256).  Compiler files keep their original
    # mtimes, so an mtime comparison alone could reuse an object built by a
    # different compiler; this stamp is rewritten whenever the identity changes.
    COMPILER_IDENTITY_STAMP="$TMP_DIR/canonical_compiler.identity"
    update_dependency_stamp "$COMPILER_IDENTITY_STAMP" "$COMPILER_IDENTITY"

    TU_PIPELINE_DEPENDENCIES=(
        "$SCRIPT_DIR/build.sh"
        "$BUILD_CACHE_HELPER"
        "$TU_DEPENDENCY_HELPER"
        "$PSYQ_SDK_HEADER_HELPER"
        "$PSYQ_SDK_HEADER_MANIFEST"
        "$PSYQ_INCLUDE_ROOT/.psyq-sdk-header-view"
        "$PSYQ_RUNNER_HELPER"
        "$TU_FLAGS_FILE"
        "$ASPSX_ASSEMBLE"
        "$CANONICAL_TOOLCHAIN_HELPER"
        "$PREPARE_FOR_ASPSX"
        "$DMPSX_EXE"
        "$GENERATE_SQRTTAB"
        "$EGCS_COMPILER_VERIFIER"
        "$COMPILER_IDENTITY_STAMP"
        "$CC1"
        "$ASPSX_EXE"
        "$CPP_BIN"
        "$PYTHON_BIN"
        "$PSYQ_RUNNER_STAMP"
        "${PSYQ_RUNNER_DEPENDENCIES[@]}"
    )
    for DEPENDENCY in "${TU_PIPELINE_DEPENDENCIES[@]}"; do
        if [ ! -f "$DEPENDENCY" ]; then
            echo "Missing object-build dependency: $DEPENDENCY" >&2
            exit 1
        fi
    done

    mapfile -d '' -t TUS < <(
        find "$SRC_DIR" -maxdepth 1 -type f \( -name '*.cpp' -o -name '*.S' \) -print0 \
            | LC_ALL=C sort -z
    )
    TOTAL=${#TUS[@]}
    echo "  Workers: $BUILD_JOBS"
    TU_DEPENDENCY_DIR="$TMP_DIR/tu_dependencies"
    mkdir -p "$TU_DEPENDENCY_DIR"

    # The name of a unit: its source file without the directory and the suffix.
    unit_name() {
        local NAME="${1##*/}"
        printf '%s\n' "${NAME%.*}"
    }

    compile_translation_unit() {
        local TU="$1"
        local BASENAME
        BASENAME="$(unit_name "$TU")"
        local OBJ_FILE="$OBJ_DIR/$BASENAME.o"
        local OBJ_SIDECAR_FILE="${OBJ_FILE}.psyq.json"
        local PSYQ_OBJ_FILE="$PSYQ_OBJ_DIR/$BASENAME.obj"
        local -a CANONICAL_OUTPUTS=(
            "$OBJ_FILE"
            "$OBJ_SIDECAR_FILE"
            "$PSYQ_OBJ_FILE"
        )

        local DEPENDENCY_LIST="$TU_DEPENDENCY_DIR/$BASENAME.list"
        local DEPENDENCY_TEMP="$TU_DEPENDENCY_DIR/$BASENAME.list.tmp"
        local DEPENDENCY_LOG="$TU_DEPENDENCY_DIR/$BASENAME.log"
        local -a TU_PROJECT_DEPENDENCIES=()
        local DEPENDENCY_LIST_CURRENT=false
        if [ -f "$DEPENDENCY_LIST" ]; then
            mapfile -d '' -t TU_PROJECT_DEPENDENCIES < "$DEPENDENCY_LIST"
            local SOURCE_IS_LISTED=false
            local PROJECT_DEPENDENCY
            for PROJECT_DEPENDENCY in "${TU_PROJECT_DEPENDENCIES[@]}"; do
                if [ "$PROJECT_DEPENDENCY" = "$TU" ]; then
                    SOURCE_IS_LISTED=true
                    break
                fi
            done
            if $SOURCE_IS_LISTED \
                && object_is_newer_than_all "$DEPENDENCY_LIST" \
                    "$SCRIPT_DIR/build.sh" "$TU_DEPENDENCY_HELPER" \
                    "$PSYQ_SDK_HEADER_HELPER" "$PSYQ_SDK_HEADER_MANIFEST" \
                    "$PSYQ_INCLUDE_ROOT/.psyq-sdk-header-view" \
                    "$CANONICAL_TOOLCHAIN_HELPER" "$CPP_BIN" "${TU_PROJECT_DEPENDENCIES[@]}"; then
                DEPENDENCY_LIST_CURRENT=true
            fi
        fi

        if ! $DEPENDENCY_LIST_CURRENT; then
            rm -f "$DEPENDENCY_TEMP"
            if ! "$PYTHON_BIN" "$TU_DEPENDENCY_HELPER" \
                    --src-dir "$SRC_DIR" --null "$TU" \
                    > "$DEPENDENCY_TEMP" 2> "$DEPENDENCY_LOG"; then
                echo "  FAIL: $BASENAME (dependency scan returned nonzero; see $DEPENDENCY_LOG)"
                rm -f "$DEPENDENCY_TEMP"
                rm -f "${CANONICAL_OUTPUTS[@]}"
                return 1
            fi
            mv -f "$DEPENDENCY_TEMP" "$DEPENDENCY_LIST"
            TU_PROJECT_DEPENDENCIES=()
            mapfile -d '' -t TU_PROJECT_DEPENDENCIES < "$DEPENDENCY_LIST"
        fi
        rm -f "$DEPENDENCY_LOG"
        local -a TU_DEPENDENCIES=(
            "${TU_PIPELINE_DEPENDENCIES[@]}"
            "${TU_PROJECT_DEPENDENCIES[@]}"
        )

        # Both formats come from the same ASPSX invocation.  The native LNK v2
        # object is what SLINK links; the ELF object and its sidecar are for
        # tools that compare objects.
        if object_set_is_newer_than_all \
                "${CANONICAL_OUTPUTS[@]}" -- "${TU_DEPENDENCIES[@]}"; then
            return 0
        fi

        # Never accept preprocessing, assembly, or objects left by an earlier
        # failed attempt for a TU which the dependency audit marked stale.
        rm -f "$TMP_DIR/$BASENAME.i" "$TMP_DIR/$BASENAME.s"
        rm -f "${CANONICAL_OUTPUTS[@]}"

        # Step 1: Preprocess. An assembly unit is ready for the assembler then.
        local ASSEMBLY_UNIT=false
        local PREPROCESSED="$TMP_DIR/$BASENAME.i"
        local -a PREPROCESS=("${CPP_COMMAND[@]}")
        if [[ "$TU" == *.S ]]; then
            ASSEMBLY_UNIT=true
            PREPROCESSED="$TMP_DIR/$BASENAME.s"
            PREPROCESS=("${ASM_CPP_COMMAND[@]}")
        fi
        local CPP_LOG="$TMP_DIR/$BASENAME.cpp.log"
        if ! "${PREPROCESS[@]}" "-I$SRC_DIR" "-I$PSYQ_INCLUDE_ROOT" "$TU" \
                -o "$PREPROCESSED" 2>"$CPP_LOG"; then
            echo "  FAIL: $BASENAME (preprocessor returned nonzero; see $CPP_LOG)"
            rm -f "$TMP_DIR/$BASENAME.i" "$TMP_DIR/$BASENAME.s"
            rm -f "${CANONICAL_OUTPUTS[@]}"
            return 1
        fi
        rm -f "$CPP_LOG"

        # Step 2: Compile
        local TU_GP_SIZE="$THPS2_GP_SIZE"
        if ! $ASSEMBLY_UNIT; then
            local -a TU_FLAGS=()
            read -r -a TU_FLAGS <<< "$THPS2_COMPILER_FLAGS"
            local CC1_LOG="$TMP_DIR/$BASENAME.cc1.log"
            if ! "$CC1" -quiet "${TU_FLAGS[@]}" -G"$TU_GP_SIZE" \
                    -msoft-float -mno-abicalls \
                    "$TMP_DIR/$BASENAME.i" -o "$TMP_DIR/$BASENAME.s" 2>"$CC1_LOG"; then
                echo "  FAIL: $BASENAME (compiler returned nonzero; see $CC1_LOG)"
                rm -f "$TMP_DIR/$BASENAME.s"
                rm -f "${CANONICAL_OUTPUTS[@]}"
                return 1
            fi

            if [ ! -s "$TMP_DIR/$BASENAME.s" ]; then
                echo "  FAIL: $BASENAME (no output)"
                rm -f "${CANONICAL_OUTPUTS[@]}"
                return 1
            fi
            rm -f "$CC1_LOG"
        fi

        # Step 3: Assemble via ASPSX.EXE (real PSY-Q assembler). In C++,
        # INLINE_C.H leaves marks where GTE commands belong, and Sony's
        # DMPSX.EXE writes the commands there; assembly has the commands itself.
        local -a GTE_MARKS=(--gte-marks)
        if $ASSEMBLY_UNIT; then
            GTE_MARKS=()
        fi

        local ASPSX_LOG="$TMP_DIR/$BASENAME.aspsx.log"
        if ! "$PYTHON_BIN" "$ASPSX_ASSEMBLE" \
                "$TMP_DIR/$BASENAME.s" "$OBJ_FILE" --gp "$TU_GP_SIZE" \
                "${GTE_MARKS[@]}" --psyq-obj "$PSYQ_OBJ_FILE" 2>"$ASPSX_LOG"; then
            echo "  FAIL: $BASENAME (assembly returned nonzero; see $ASPSX_LOG)"
            rm -f "${CANONICAL_OUTPUTS[@]}"
            return 1
        fi
        rm -f "$ASPSX_LOG"

        if [ -f "$OBJ_FILE" ] \
            && [ -f "$OBJ_SIDECAR_FILE" ] \
            && [ -f "$PSYQ_OBJ_FILE" ]; then
            return 0
        else
            echo "  FAIL: $BASENAME (assembly outputs incomplete)"
            rm -f "${CANONICAL_OUTPUTS[@]}"
            return 1
        fi
    }

    BUILD_STATUS_DIR="$(mktemp -d "$TMP_DIR/build-status.XXXXXX")"
    JOB_PIDS=()
    for TU in "${TUS[@]}"; do
        BASENAME="$(unit_name "$TU")"
        (
            STATUS=0
            compile_translation_unit "$TU" \
                > "$BUILD_STATUS_DIR/$BASENAME.log" 2>&1 || STATUS=$?
            printf '%s\n' "$STATUS" > "$BUILD_STATUS_DIR/$BASENAME.status"
        ) &
        JOB_PIDS+=("$!")

        if (( ${#JOB_PIDS[@]} >= BUILD_JOBS )); then
            wait "${JOB_PIDS[0]}" || true
            JOB_PIDS=("${JOB_PIDS[@]:1}")
        fi
    done
    for JOB_PID in "${JOB_PIDS[@]}"; do
        wait "$JOB_PID" || true
    done

    COMPILED=0
    FAILED=0
    for TU in "${TUS[@]}"; do
        BASENAME="$(unit_name "$TU")"
        STATUS_FILE="$BUILD_STATUS_DIR/$BASENAME.status"
        STATUS=1
        if [ -f "$STATUS_FILE" ]; then
            IFS= read -r STATUS < "$STATUS_FILE" || STATUS=1
        fi
        if [ "$STATUS" = 0 ]; then
            COMPILED=$((COMPILED + 1))
        else
            FAILED=$((FAILED + 1))
            if [ -s "$BUILD_STATUS_DIR/$BASENAME.log" ]; then
                cat "$BUILD_STATUS_DIR/$BASENAME.log"
            else
                echo "  FAIL: $BASENAME (worker produced no status log)"
            fi
        fi
    done
    rm -rf "$BUILD_STATUS_DIR"

    if ! COMPILER_CHECK_IDENTITY="$(canonical_compiler_identity)" \
            || [ "$COMPILER_CHECK_IDENTITY" != "$COMPILER_IDENTITY" ]; then
        echo "Canonical compiler identity changed during compilation; refusing success." >&2
        exit 1
    fi
    if ! "$PYTHON_BIN" "$PSYQ_SDK_HEADER_HELPER" --check >/dev/null; then
        echo "Psy-Q 4.6 SDK headers changed during compilation; refusing success." >&2
        exit 1
    fi
    if ! ASSEMBLY_PIPELINE_CHECK_IDENTITY="$(assembly_pipeline_identity)"; then
        echo "Assembly-pipeline validation failed during compilation." >&2
        exit 1
    fi
    if [ "$ASSEMBLY_PIPELINE_CHECK_IDENTITY" != "$ASSEMBLY_PIPELINE_START_IDENTITY" ]; then
        echo "Assembly pipeline changed during compilation; refusing stale objects." >&2
        exit 1
    fi

    echo "  Compiled: $COMPILED / $TOTAL TUs ($FAILED failures)"
    if (( FAILED > 0 )); then
        echo "Compilation failed; refusing to link stale objects."
        exit 1
    fi
fi

# ===========================================================================
# Phase 2: The link: SN SLINK, the linker the demo was built with
# ===========================================================================
if $DO_LINK; then
    echo ""
    echo "=== Phase 2: SLINK link ==="
    NATIVE_DIR="$OUTPUT_DIR/native"
    NATIVE_ORDER_FILE="$TMP_DIR/native_object_order.txt"
    # A gate below that stops before the link must not leave an earlier
    # link's image, map, symbol file or executable looking current.
    rm -f "$NATIVE_DIR/rebuilt.bin" "$NATIVE_DIR/rebuilt.map" "$NATIVE_DIR/rebuilt.sym" \
        "$NATIVE_DIR/rebuilt.lnk" "$NATIVE_DIR/rebuilt.slink.log" \
        "$NATIVE_DIR/SLUS_900.86"
    mkdir -p "$NATIVE_DIR"
    python3 "$SCRIPT_DIR/tools/link_order.py" > "$NATIVE_ORDER_FILE"

    # SLINK takes the objects as the compiler and assembler wrote them and
    # the Psy-Q 4.5 libraries, and removes what nothing reaches, as the
    # original link did. tools/slink_link.py then compares the whole image
    # with the demo byte for byte, which covers every section.
    python3 "$SCRIPT_DIR/tools/slink_link.py" \
        --objects-file "$NATIVE_ORDER_FILE" \
        --image-origin 0x80010000 \
        --reference "$SCRIPT_DIR/original/SLUS_900.86" \
        --output "$NATIVE_DIR/rebuilt.bin"
    # The executable file: the image behind a PS-X EXE header, as CPE2X wrote it.
    python3 "$SCRIPT_DIR/tools/psx_exe.py" \
        --image "$NATIVE_DIR/rebuilt.bin" \
        --map "$NATIVE_DIR/rebuilt.map" \
        --reference "$SCRIPT_DIR/original/SLUS_900.86" \
        --output "$NATIVE_DIR/SLUS_900.86"
fi

if $DO_COMPILE; then
    if ! COMPILER_FINAL_IDENTITY="$(canonical_compiler_identity)" \
            || [ "$COMPILER_FINAL_IDENTITY" != "$COMPILER_IDENTITY" ]; then
        echo "Canonical compiler identity changed during build; refusing success." >&2
        exit 1
    fi
    if ! ASSEMBLY_PIPELINE_FINAL_IDENTITY="$(assembly_pipeline_identity)"; then
        echo "Assembly-pipeline validation failed after compilation." >&2
        exit 1
    fi
    if [ "$ASSEMBLY_PIPELINE_FINAL_IDENTITY" != "$ASSEMBLY_PIPELINE_START_IDENTITY" ]; then
        echo "Assembly pipeline changed during compilation; refusing success." >&2
        exit 1
    fi
fi

echo ""
echo "Done."
