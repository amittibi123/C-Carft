# Items, dropped item entities and inventory

## Type hierarchy

```text
Entity
├── Player
└── ItemEntity  (stores ItemType, amount and a pointer to its model)

Item
└── BlockItem   (adds BlockType)
```

`EntityType` identifies the concrete world entity (`PLAYER`, `ITEM`). `ItemType` identifies the item represented by an item entity or inventory stack (`GRASS_BLOCK`, `DIRT_BLOCK`, etc.). This is deliberate: every dropped item is an `ENTITY_TYPE_ITEM`, while its model is selected by `ItemType`.

## Dispatch and models

- `EntityObject` stores update/physics/draw callbacks by `EntityType`, plus optional default `Model` pointers by `EntityType`.
- `ItemObject` stores item definitions and `use`/`attack` callbacks by `ItemType`, as well as the 2D icon texture and 3D model for each item type.
- `Model` is a collection of cube parts. Each part has a local position, rotation, scale, fallback color and optional texture path. `model_create` loads model textures; `model_draw` draws the parts; `model_destroy` releases them.

`ItemEntity` uses the model selected by its `itemType`, since all dropped items share the same `EntityType`.

## Inventory

`Inventory` has nine hotbar stacks and thirty storage stacks. Each `ItemStack` stores an `ItemType` and an amount, with a maximum stack size of 64. Left-clicking a slot while the inventory is open picks up or swaps the whole stack.

Controls:

- `E`: open/close inventory and release/capture the mouse.
- `1`–`9`: select a hotbar slot.
- Mouse wheel: cycle through hotbar slots.
- Right mouse button: use the selected item.
- Left mouse button: attack; block breaking currently drops the matching item.

## Adding image assets later

There are currently no item image files, so icons and dropped-item models use colored placeholders. When the images are selected, set the paths in `item_icon_paths` and `item_model_paths` near the top of `items/itemObject.c`. Both are indexed by `ItemType` and loaded during `item_object_init`, after the OpenGL context has been created. Missing model images fall back to the configured color; missing icon images use the colored UI placeholder.

The block atlas does not yet contain a sand tile, so `BLOCK_SAND` temporarily uses the dirt atlas tile until a sand texture is added.
