include ../test_defines.mk

TARGET = run_test
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

WRAP_FUNC=-Wl,--wrap=
MOCK_WRAP = amxm_execute_function \
            amxm_get_so \
            amxm_so_open \
            amxb_call \
            mkdir \
            stat \
            remove \
            fopen \
            ftx_request_send \
            ftx_request_set_data \
            ftx_request_set_target_file \
            ftx_request_set_http_multipart_form_data

LDFLAGS += -g $(addprefix $(WRAP_FUNC),$(MOCK_WRAP))

include ../test_targets.mk
