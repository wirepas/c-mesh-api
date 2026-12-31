set(INTERNAL_MODULES ${CMAKE_CURRENT_LIST_DIR}/internal_modules)
set(NANO_PB_FOLDER ${CMAKE_CURRENT_LIST_DIR}/deps/nanopb)

# The generator needs a python protobuf package which still has reflection.MakeClass().
# Use the python found in the PATH, as the scripts of nanopb do.
if(CMAKE_HOST_WIN32)
    set(NANOPB_PYTHON python)
else()
    set(NANOPB_PYTHON python3)
endif()
execute_process(
    COMMAND ${NANOPB_PYTHON} -c "import google.protobuf as p; print(p.__version__); from google.protobuf import reflection; reflection.MakeClass"
    RESULT_VARIABLE PROTOBUF_CHECK_RESULT
    OUTPUT_VARIABLE PROTOBUF_PY_VERSION
    ERROR_VARIABLE PROTOBUF_CHECK_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT PROTOBUF_CHECK_RESULT EQUAL 0)
    if(PROTOBUF_PY_VERSION)
        set(PROTOBUF_CHECK_REASON "python protobuf ${PROTOBUF_PY_VERSION} is not compatible with this version of nanopb")
    else()
        set(PROTOBUF_CHECK_REASON "the python protobuf package cannot be used")
    endif()
    message(FATAL_ERROR
        "Cannot generate the proto code: ${PROTOBUF_CHECK_REASON}.\n"
        "Install the versions used by the CI, for example in a virtual environment:\n"
        "  pip install protobuf==3.20.3 grpcio-tools==1.48.2\n"
        "then delete the build folder and configure again.\n"
        "${NANOPB_PYTHON}: ${PROTOBUF_CHECK_RESULT}\n${PROTOBUF_CHECK_ERROR}")
endif()
message(STATUS "Found python protobuf: ${PROTOBUF_PY_VERSION}")

# Generator: gives nanopb_generate_cpp()
list(APPEND CMAKE_MODULE_PATH ${NANO_PB_FOLDER}/extra)
find_package(Nanopb REQUIRED)

# Runtime: gives protobuf-nanopb-static
set(nanopb_BUILD_GENERATOR OFF)
set(nanopb_PROTOC_PATH ${PROTOBUF_PROTOC_EXECUTABLE} CACHE FILEPATH "protoc compiler")
add_subdirectory(${NANO_PB_FOLDER} nanopb EXCLUDE_FROM_ALL)

# PUBLIC: without it, pb_release() does nothing in the files which include pb_decode.h
target_compile_definitions(protobuf-nanopb-static PUBLIC
    PB_ENABLE_MALLOC=1
)

# Generate the code in the build folder
include(${CMAKE_CURRENT_LIST_DIR}/proto_files.cmake)
wpc_proto_prepare_files(${CMAKE_CURRENT_BINARY_DIR}/proto_files PROTO_FILES)
set(NANOPB_GENERATE_CPP_STANDALONE OFF)
nanopb_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})

add_library(wpc_proto STATIC
    ${CMAKE_CURRENT_LIST_DIR}/wpc_proto.c
    ${INTERNAL_MODULES}/common.c
    ${INTERNAL_MODULES}/proto_data.c
    ${INTERNAL_MODULES}/proto_config.c
    ${INTERNAL_MODULES}/proto_otap.c
    ${PROTO_SRCS}
    ${PROTO_HDRS}
)

# TODO the following warnings should be checked
target_compile_options(wpc_proto PRIVATE
    -Wno-stringop-truncation
    -Wno-implicit-fallthrough
)

target_link_libraries(wpc_proto
    protobuf-nanopb-static
)

target_include_directories(wpc_proto PUBLIC
    ${PROJECT_SOURCE_DIR}/api
)

target_include_directories(wpc_proto PRIVATE
    ${PROJECT_SOURCE_DIR}/platform
    ${PROJECT_SOURCE_DIR}/wpc/include
    ${INTERNAL_MODULES}
    ${CMAKE_CURRENT_BINARY_DIR}
)

