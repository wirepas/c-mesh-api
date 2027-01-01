set(INTERNAL_MODULES ${CMAKE_CURRENT_LIST_DIR}/internal_modules)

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

