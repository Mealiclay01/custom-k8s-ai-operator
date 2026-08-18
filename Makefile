CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS += -Iinclude
LDFLAGS +=
LDLIBS += -lcurl -lpthread

TARGET = local_llm_operator
SRCDIR = src
OBJDIR = build

SOURCES = $(SRCDIR)/main.c \
          $(SRCDIR)/config.c \
          $(SRCDIR)/logging.c \
          $(SRCDIR)/k8s_client.c \
          $(SRCDIR)/crd_parser.c \
          $(SRCDIR)/model_cache.c \
          $(SRCDIR)/scheduler.c \
          $(SRCDIR)/reconciler.c \
          $(SRCDIR)/service_builder.c \
          $(SRCDIR)/status.c \
          $(SRCDIR)/controller.c \
          $(SRCDIR)/model_downloader.c \
          $(SRCDIR)/pvc_manager.c \
          $(SRCDIR)/serving_builder.c \
          $(SRCDIR)/cJSON.c

OBJECTS = $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(SOURCES))

all: $(TARGET)

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) $(LDLIBS) -o $@

TEST_SOURCES = $(wildcard tests/*.c) \
               $(filter-out $(SRCDIR)/main.c, $(SOURCES))

test: $(TARGET)
	$(CC) $(TEST_SOURCES) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(LDLIBS) -o operator_tests && ./operator_tests

clean:
	rm -rf $(OBJDIR) $(TARGET) operator_tests

.PHONY: all clean test
