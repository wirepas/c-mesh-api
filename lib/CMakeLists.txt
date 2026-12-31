cmake_minimum_required(VERSION 3.18)

project(c-mesh-api LANGUAGES C)

set(WPC_PLATFORM "linux" CACHE STRING "Platform implementation")
option(WPC_BUILD_PROTO_API "Build wpc_proto library" OFF)

# nanopb: pb.h is used for the packed structures, even without the proto API
set(NANO_PB_FOLDER ${CMAKE_CURRENT_LIST_DIR}/wpc_proto/deps/nanopb)
include_directories(${NANO_PB_FOLDER})

add_subdirectory(wpc)

if(${WPC_PLATFORM} STREQUAL "linux")
    add_subdirectory(platform/${WPC_PLATFORM})
    target_link_libraries(wpc wpc_platform)
endif()

if(WPC_BUILD_PROTO_API)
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

    add_subdirectory(wpc_proto)
    target_link_libraries(wpc_proto wpc)
endif()

