# pntr_nuklear Documentation

## Scaling

Use `pntr_nuklear_set_scale()` to draw the GUI bigger or smaller. Nuklear keeps working in unscaled coordinates, so lay out windows as if the screen were its size divided by the scale. `pntr_nuklear_update()` divides the mouse position by the scale for you; when feeding input yourself, do the same.

``` c
pntr_nuklear_set_scale(ctx, 2.0f);
```

Fonts are rasterized at a fixed size, so scaled text is drawn with a copy of the font that is scaled and tinted to the text's color, rather than at a higher resolution. These copies are cached by the font's address and the text color, so the `pntr_font` behind any font given to `nk_style_set_font()` or `nk_style_push_font()` must outlive the context too.

## Images

Use `pntr_image_nk()` to hand a `pntr_image` to Nuklear:

``` c
nk_image(ctx, pntr_image_nk(app->image));
```

Nuklear's own `nk_image_ptr()` works too, and draws the whole image:

``` c
nk_image(ctx, nk_image_ptr(app->image));
```

Images drawn smaller than they are average all of their pixels, every frame. To show a small version of a large image, such as a photo's thumbnail, resize it once with `pntr_image_resize()` instead.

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

## Tcl

Use [nuklear_tcl](https://github.com/RobLoach/nuklear_tcl) to build windows with [Tcl](https://www.tcl-lang.org/) scripts, alongside [pntr_tcl](https://github.com/RobLoach/pntr_tcl). Widgets keep their values in the script's variables:

``` tcl
set volume 50
proc update {} {
    global volume
    nk window "Options" 20 20 240 120 {
        nk row 30
        nk slider volume 0 100
        if {[nk button "Mute"]} { set volume 0 }
    }
}
```

``` c
#define PNTR_TCL_IMPLEMENTATION
#include "pntr_tcl.h"

#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

#define NK_TCL_IMPLEMENTATION
#include "nuklear_tcl.h"

// Once
nk_tcl_add_commands(ctx, tcl->tcl);
pntr_tcl_eval_file(tcl, "options.tcl");

// Every frame, between pntr_nuklear_update() and pntr_draw_nuklear()
const char* update[] = {"update"};
pntr_tcl_call(tcl, 1, update);
```

See [`pntr_nuklear_tcl.c`](../examples/pntr_nuklear_tcl.c) for an example.
