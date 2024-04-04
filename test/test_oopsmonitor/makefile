include ../test_defines.mk

TARGET = run_test
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

WRAP_FUNC=-Wl,--wrap=amxm_execute_function -Wl,--wrap=amxm_so_open

LDFLAGS += -g $(WRAP_FUNC)

include ../test_targets.mk
