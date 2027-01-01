#!/usr/bin/env bash
# Tests of the makefiles and of the CMake files of the library. They work on a
# copy of the sources. Google Test must be installed (libgtest-dev), and the Python
# packages of the nanopb generator:
#   pip install -r lib/wpc_proto/tools/requirements.txt

set -u

SOURCE_FOLDER=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
WORK_FOLDER=$(mktemp -d)
trap 'rm -rf "${WORK_FOLDER}"' EXIT

LOG=${WORK_FOLDER}/log
FAILED=0

# check <name> <command>: run the command and print its log if it fails
check()
{
    local name=$1
    shift
    if "$@" > "${LOG}" 2>&1
    then
        echo "OK   ${name}"
    else
        echo "FAIL ${name}"
        tail -n 20 "${LOG}"
        FAILED=1
    fi
}

# copy_sources <folder>: without any file already built or generated
copy_sources()
{
    mkdir -p "$1"
    tar cf - -C "${SOURCE_FOLDER}" --exclude=.git --exclude=build --exclude=cbuild \
        --exclude=nanopb/tests --exclude=nanopb/examples --exclude='*_pb2.py' \
        lib example test | tar xf - -C "$1"
}

same_as_committed()
{
    local file
    for file in "${SOURCE_FOLDER}"/lib/wpc_proto/gen/generated_protos/*
    do
        diff --strip-trailing-cr "${file}" "$1/$(basename "${file}")" || return 1
    done
}

# The size of sink_id is part of the sizes of the messages of the other files
change_options()
{
    sed -i 's/^\(wp.ResponseHeader.sink_id max_size:\)16/\124/' \
        "$1/lib/wpc_proto/proto_options/wp_global.options"
}

config_size()
{
    sed -n 's/^#define wp_SetConfigResp_size *//p' "$1/config_message.pb.h"
}

size_changed()
{
    echo "before: $1, after: $2"
    [ -n "$1" ] && [ -n "$2" ] && [ "$1" != "$2" ]
}

## make
ROOT=${WORK_FOLDER}/make
GENERATED=${ROOT}/lib/build/generated_protos
copy_sources "${ROOT}"

check "make: parallel build from new sources" \
    make -j8 -C "${ROOT}/lib" proto_api_support=yes
check "make: same generated code as gen/generated_protos" same_as_committed "${GENERATED}"
check "make: nothing generated in the sources" \
    test ! -e "${ROOT}/lib/wpc_proto/deps/nanopb/generator/proto/nanopb_pb2.py"

SIZE=$(config_size "${GENERATED}")
change_options "${ROOT}"
check "make: build after a change of the options" \
    make -j8 -C "${ROOT}/lib" proto_api_support=yes
check "make: all the files are generated again" \
    size_changed "${SIZE}" "$(config_size "${GENERATED}")"

# The tests must use the current sources of the library
library_error_is_detected()
{
    echo '#error "Changed source"' >> "${ROOT}/lib/wpc/slip.c"
    # Not any error: it must be the one added above
    make -C "${ROOT}/test" build/meshAPIunitTest 2>&1 | tee "${WORK_FOLDER}/error"
    grep -q "Changed source" "${WORK_FOLDER}/error"
}
check "make: build of the unit tests" make -C "${ROOT}/test" build/meshAPIunitTest
check "make: library built again for the unit tests" library_error_is_detected

## CMake, with a space in the path
ROOT="${WORK_FOLDER}/with space"
BUILD=${ROOT}/build
GENERATED=${BUILD}/_deps/wpc-lib-build/wpc_proto
copy_sources "${ROOT}"

check "CMake: configuration" cmake -S "${ROOT}/example/linux/proto-api" -B "${BUILD}"
check "CMake: build with a space in the path" cmake --build "${BUILD}" -j 4
check "CMake: same generated code as gen/generated_protos" same_as_committed "${GENERATED}"

SIZE=$(config_size "${GENERATED}")
change_options "${ROOT}"
check "CMake: build after a change of the options" cmake --build "${BUILD}" -j 4
check "CMake: all the files are generated again" \
    size_changed "${SIZE}" "$(config_size "${GENERATED}")"

## Missing Python packages: must stop before the build, with the command to install them
mkdir "${WORK_FOLDER}/fake"
echo 'raise ImportError("hidden by the test")' > "${WORK_FOLDER}/fake/pkg_resources.py"

requirements_are_reported()
{
    ! PYTHONPATH=${WORK_FOLDER}/fake "$@" > "${WORK_FOLDER}/missing" 2>&1 \
        && cat "${WORK_FOLDER}/missing" \
        && grep -q "pip install -r" "${WORK_FOLDER}/missing"
}
check "CMake: missing package reported" requirements_are_reported \
    cmake -S "${ROOT}/example/linux/proto-api" -B "${WORK_FOLDER}/missing_build"
make -C "${WORK_FOLDER}/make/lib" clean > /dev/null
check "make: missing package reported" requirements_are_reported \
    make -C "${WORK_FOLDER}/make/lib" proto_api_support=yes

exit "${FAILED}"
