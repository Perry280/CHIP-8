CC := gcc
CFLAGS := --std=c23 -g -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion -fsanitize=address,undefined
DEPFLAGS := -MMD -MP
LDFLAGS := -lSDL3

HARDWARE :=

OBJS_DIR := .objs
DEPS_DIR := .deps

BINS := CHIP-8_main
SRCS := CHIP-8_main.c CHIP-8.c CHIP-8_GUI.c
OBJS := $(addprefix $(OBJS_DIR)/, $(SRCS:.c=.o))
DEPS := $(addprefix $(DEPS_DIR)/, $(SRCS:.c=.d))

.PHONY: all clean

all: $(BINS)

$(BINS): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $@

$(OBJS_DIR)/%.o: %.c | $(OBJS_DIR) $(DEPS_DIR)
	$(CC) $(CFLAGS) $(DEPFLAGS) -MF $(DEPS_DIR)/$*.d $(HARDWARE) -c $< -o $@

$(OBJS_DIR) $(DEPS_DIR):
	mkdir -p $@

clean:
	rm -rf $(BINS) $(OBJS_DIR) $(DEPS_DIR)

-include $(DEPS)
