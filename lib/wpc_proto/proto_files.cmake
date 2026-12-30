# Prepare the proto files for the nanopb generator, as tools/generate_proto_code.sh:
# shorter package name, and .options files in the same folder as the .proto files.

set(WPC_PROTO_FOLDER ${CMAKE_CURRENT_LIST_DIR})

# wpc_proto_prepare_files(<output-folder> <proto-files-variable>)
#   output-folder        = Folder (in the build tree) where the files are written
#   proto-files-variable = Variable to define with the list of the prepared .proto files
function(wpc_proto_prepare_files OUTPUT_FOLDER PROTO_FILES)
    set(BACKEND_PROTOS
        ${WPC_PROTO_FOLDER}/deps/backend-apis/gateway_to_backend/protocol_buffers_files)
    set(PREPARED_FILES)

    foreach(NAME config_message data_message error generic_message otap_message wp_global)
        set(PROTO ${BACKEND_PROTOS}/${NAME}.proto)
        set(OPTIONS ${WPC_PROTO_FOLDER}/proto_options/${NAME}.options)

        # Prepare the files again when the original ones change
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PROTO})

        file(READ ${PROTO} CONTENT)
        string(REPLACE "package wirepas.proto.gateway_api;" "package wp;" CONTENT "${CONTENT}")
        # Unlike file(WRITE), does not touch the file if the content is the same
        file(CONFIGURE OUTPUT ${OUTPUT_FOLDER}/${NAME}.proto CONTENT "${CONTENT}" @ONLY)

        if(EXISTS ${OPTIONS})
            configure_file(${OPTIONS} ${OUTPUT_FOLDER}/${NAME}.options COPYONLY)
        endif()

        list(APPEND PREPARED_FILES ${OUTPUT_FOLDER}/${NAME}.proto)
    endforeach()

    set(${PROTO_FILES} ${PREPARED_FILES} PARENT_SCOPE)
endfunction()
