CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
SRCDIR = src
OBJDIR = obj
SOURCES = $(wildcard $(SRCDIR)/*.c) $(wildcard ../shared/api/*.c) $(wildcard $(SRCDIR)/mm/*/*.c) $(wildcard $(SRCDIR)/mm/*.c)
OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o) $(patsubst ../shared/api/%.c,$(OBJDIR)/%.o,$(wildcard ../shared/api/*.c)) $(patsubst $(SRCDIR)/mm/%.c,$(OBJDIR)/mm_%.o,$(wildcard $(SRCDIR)/mm/*/*.c)) $(patsubst $(SRCDIR)/mm/%.c,$(OBJDIR)/mm_%.o,$(wildcard $(SRCDIR)/mm/*.c))
TARGET = grape_backend

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR) $(TARGET)

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/