# Sources for WPC-proto module

WPC_PROTO_MODULE = $(SOURCEPREFIX)wpc_proto/

GENERATED_PROTOS_FOLDER := $(BUILDPREFIX)generated_protos/
BACKEND_PROTOS_FOLDER := $(WPC_PROTO_MODULE)deps/backend-apis/gateway_to_backend/protocol_buffers_files/
PROTO_OPTIONS_FOLDER := $(WPC_PROTO_MODULE)proto_options/
INTERNAL_MODULES := $(WPC_PROTO_MODULE)internal_modules/

SOURCES += $(WPC_PROTO_MODULE)wpc_proto.c

CFLAGS += -I$(INTERNAL_MODULES)
SOURCES += $(INTERNAL_MODULES)common.c
SOURCES += $(INTERNAL_MODULES)proto_data.c
SOURCES += $(INTERNAL_MODULES)proto_config.c
SOURCES += $(INTERNAL_MODULES)proto_otap.c

# nanopb: gives NANOPB_DIR, NANOPB_CORE (runtime sources) and PROTOC
include $(NANO_PB_FOLDER)extra/nanopb.mk

CFLAGS += -DPB_ENABLE_MALLOC=1
SOURCES += $(NANOPB_CORE)

# Generate our proto files in the build folder
PROTO_NAMES := config_message data_message error generic_message otap_message wp_global
PROTO_FILES := $(PROTO_NAMES:%=$(GENERATED_PROTOS_FOLDER)%.proto)
PROTO_OPTIONS := $(wildcard $(PROTO_OPTIONS_FOLDER)*.options)
GENERATED_HEADERS := $(PROTO_NAMES:%=$(GENERATED_PROTOS_FOLDER)%.pb.h)
GENERATED_SOURCES := $(PROTO_NAMES:%=$(GENERATED_PROTOS_FOLDER)%.pb.c)

CFLAGS += -I$(GENERATED_PROTOS_FOLDER)
SOURCES += $(GENERATED_SOURCES)

# Prepare the proto files: shorter package name for shorter generated names
$(GENERATED_PROTOS_FOLDER)%.proto: $(BACKEND_PROTOS_FOLDER)%.proto
	mkdir -p $(dir $@)
	sed 's/package wirepas.proto.gateway_api;/package wp;/g' $< > $@

# The generic rule of nanopb.mk cannot be used: the files import each other, and
# the options are in another folder. For the same reason, all are generated again
# if one changes.
# NANOPB_PB2_TEMP_DIR: otherwise, each generator creates the same missing file in the
# sources of nanopb, and one can read it before the end of its creation by another one.
$(GENERATED_PROTOS_FOLDER)%.pb.c $(GENERATED_PROTOS_FOLDER)%.pb.h: $(PROTO_FILES) $(PROTO_OPTIONS)
	echo "  NANOPB $*.proto"
	python3 $(WPC_PROTO_MODULE)tools/check_generator.py > /dev/null
	NANOPB_PB2_TEMP_DIR=$(GENERATED_PROTOS_FOLDER) $(PROTOC) $(PROTOC_OPTS) -I$(GENERATED_PROTOS_FOLDER) \
		--nanopb_opt=-I$(PROTO_OPTIONS_FOLDER) \
		--nanopb_out=$(GENERATED_PROTOS_FOLDER) $(GENERATED_PROTOS_FOLDER)$*.proto

# Do not delete them as intermediate files
.SECONDARY: $(PROTO_FILES) $(GENERATED_HEADERS) $(GENERATED_SOURCES)
