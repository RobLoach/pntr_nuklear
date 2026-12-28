# Input

## Mouse

When there is something under the GUI, such as a game, use `nk_item_is_any_active()` to ignore the clicks that are for the GUI:

``` c
if (!nk_item_is_any_active(ctx) && pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
    // The click isn't on a window.
}
```

## Undo

Nuklear only keeps the undo history of text fields made with `nk_edit_buffer()`, so Ctrl+Z does nothing in `nk_edit_string()`:

``` c
// Once
static char memory[256];
static struct nk_text_edit edit;
nk_textedit_init_fixed(&edit, memory, sizeof(memory));

// Every frame, in a window
nk_edit_buffer(ctx, NK_EDIT_FIELD, &edit, nk_filter_default);
```
