set(INTERNAL_MODULES ${CMAKE_CURRENT_LIST_DIR}/internal_modules)
set(NANO_PB_FOLDER ${CMAKE_CURRENT_LIST_DIR}/deps/nanopb)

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

# Generate the code in the build folder. gen/generated_protos is only for the makefiles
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

