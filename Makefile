CC = cc

UNAME_S := $(shell uname -s)

CFLAGS = -D_XOPEN_SOURCE=700 -Wall -Wextra -g -MMD -MP \
         -I. -Ientities -Iitems -Imodel -Iinventory -Iutils -Icraft -Iblocks -Iblocks/usable \
         $(shell sdl2-config --cflags)

LDFLAGS = $(shell sdl2-config --libs) -lSDL2_image -lm -pthread

ifeq ($(UNAME_S),Darwin)
    CFLAGS += -I/opt/homebrew/include -DGL_SILENCE_DEPRECATION
    LDFLAGS += -framework OpenGL
else
    LDFLAGS += -lGL
endif

TARGET = game
BUILD_DIR = build

SRCS = \
    block.c \
    camera.c \
    chank.c \
    entities/entity.c \
    entities/entityObject.c \
    entities/player.c \
    items/item.c \
    items/itemObject.c \
    items/itemIcon.c \
    items/blockItem.c \
    items/itemEntity.c \
    model/model.c \
    inventory/inventory.c \
    utils/list.c \
    utils/hashmap.c \
    main.c \
    manu.c \
    savegame.c\
    world.c \
    textures.c \
    structures.c \
    breaking.c \
    items/tools/tool.c \
    items/tools/toolObject.c \
    $(wildcard craft/*.c) \
    $(wildcard blocks/*.c) \
    $(wildcard blocks/usable/*.c)

OBJS = $(SRCS:%.c=$(BUILD_DIR)/%.o)
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
	rm -r saves

.PHONY: all run clean
