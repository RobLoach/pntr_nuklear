#include <stdio.h>

#define PNTR_DISABLE_MATH
#define PNTR_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
// pntr is a dependency, so its warnings are not this test's to fail on.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Weverything"
#elif defined(_MSC_VER)
    #pragma warning(push, 0)
#endif
#include "pntr.h"
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif
#include "pntr_assert.h"

#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

/**
 * Build the example GUI. Called once per pntr_draw_nuklear(), since
 * pntr_draw_nuklear() clears the command queue when it is done with it.
 */
static void pntr_nuklear_test_gui(struct nk_context* ctx) {
    enum {EASY, HARD};
    static int op = EASY;
    static float value = 0.6f;

    if (nk_begin(ctx, "pntr_nuklear Example", nk_rect(10, 10, 300, 200),
        NK_WINDOW_BORDER|NK_WINDOW_MOVABLE|NK_WINDOW_CLOSABLE)) {
        nk_layout_row_static(ctx, 30, 80, 1);
        if (nk_button_label(ctx, "Button")) {
            printf("Button Pressed!\n");
        }

        // Fixed widget window ratio width
        nk_layout_row_dynamic(ctx, 30, 2);
        if (nk_option_label(ctx, "Easy", op == EASY)) op = EASY;
        if (nk_option_label(ctx, "Hard", op == HARD)) op = HARD;

        // Custom widget pixel width
        nk_layout_row_begin(ctx, NK_STATIC, 30, 2);
        {
            nk_layout_row_push(ctx, 80);
            nk_label(ctx, "Volume:", NK_TEXT_LEFT);
            nk_layout_row_push(ctx, 110);
            nk_slider_float(ctx, 0, &value, 1.0f, 0.1f);
        }
        nk_layout_row_end(ctx);
    }
    nk_end(ctx);
}

/**
 * Save the image to the build dir, and assert it matches the tracked golden pixel for pixel.
 * To regenerate a golden, copy the build dir's file over the one in test/.
 */
static void pntr_nuklear_test_golden(pntr_image* image, const char* fileName, const char* expectedPath) {
    PNTR_ASSERT(pntr_save_image(image, fileName));
    pntr_image* expected = pntr_load_image(expectedPath);
    PNTR_ASSERT(expected);
    PNTR_ASSERT(expected->width == image->width);
    PNTR_ASSERT(expected->height == image->height);
    for (int y = 0; y < image->height; y++) {
        for (int x = 0; x < image->width; x++) {
            if (pntr_image_get_color(image, x, y).value != pntr_image_get_color(expected, x, y).value) {
                fprintf(stderr, "%s differs from %s at (%d, %d)\n", fileName, expectedPath, x, y);
            }
            PNTR_ASSERT(pntr_image_get_color(image, x, y).value == pntr_image_get_color(expected, x, y).value);
        }
    }
    pntr_unload_image(expected);
}

/**
 * nk_push_custom() callback that fills its bounds on the given canvas.
 */
static void pntr_nuklear_test_custom(void* canvas, short x, short y, unsigned short w, unsigned short h, nk_handle data) {
    pntr_draw_rectangle_fill((pntr_image*)canvas, x, y, w, h, *(pntr_color*)data.ptr);
}

int main(void) {
    pntr_font* font = pntr_load_font_default();
    PNTR_ASSERT(font);

    struct nk_context* ctx = pntr_load_nuklear(font);
    PNTR_ASSERT(ctx);

    // Nuklear asks for the width of zero-length text, and expects 0 rather than the whole string.
    {
        const struct nk_user_font* userFont = ctx->style.font;
        PNTR_ASSERT(userFont->width(userFont->userdata, userFont->height, "abc", 0) == 0.0f);
        PNTR_ASSERT(userFont->width(userFont->userdata, userFont->height, "abc", 3) > 0.0f);
    }

    pntr_nuklear_test_gui(ctx);

    // Build a screen
    pntr_image* image = pntr_gen_image_color(320, 220, PNTR_RAYWHITE);
    PNTR_ASSERT(image);

    // Render to the image
    pntr_draw_nuklear(image, ctx);

    // Compare it with the tracked golden.
    pntr_nuklear_test_golden(image, "pntr_nuklear_test.png", PNTR_NUKLEAR_TEST_EXPECTED);

    // pntr_draw_nuklear() must leave the clip region alone, so that whatever the
    // caller draws afterwards is not silently cropped to a Nuklear window.
    {
        pntr_rectangle clip = pntr_image_get_clip(image);
        PNTR_ASSERT(clip.x == 0);
        PNTR_ASSERT(clip.y == 0);
        PNTR_ASSERT(clip.width == image->width);
        PNTR_ASSERT(clip.height == image->height);

        // The Nuklear window is at (10, 10, 300, 200), so the bottom-right corner
        // of the 320x220 image is outside of it and must still be drawable.
        pntr_draw_rectangle_fill(image, 0, 0, image->width, image->height, PNTR_BLUE);
        PNTR_ASSERT(pntr_image_get_color(image, image->width - 1, image->height - 1).value == PNTR_BLUE.value);
        PNTR_ASSERT(pntr_image_get_color(image, 0, 0).value == PNTR_BLUE.value);
    }

    // A clip the caller set themselves must be given back, rather than reset to
    // the whole image.
    {
        pntr_image* clipped = pntr_gen_image_color(320, 220, PNTR_RAYWHITE);
        PNTR_ASSERT(clipped);

        pntr_image_set_clip(clipped, 40, 50, 60, 70);
        pntr_nuklear_test_gui(ctx);
        pntr_draw_nuklear(clipped, ctx);

        pntr_rectangle clip = pntr_image_get_clip(clipped);
        PNTR_ASSERT(clip.x == 40);
        PNTR_ASSERT(clip.y == 50);
        PNTR_ASSERT(clip.width == 60);
        PNTR_ASSERT(clip.height == 70);

        pntr_unload_image(clipped);
    }

    // nk_image_ptr() zeroes the image region, so pntr_draw_nuklear() has to fall
    // back to the source image's own dimensions rather than scaling by zero.
    {
        pntr_image* source = pntr_gen_image_color(4, 4, PNTR_RED);
        PNTR_ASSERT(source);

        pntr_image* target = pntr_gen_image_color(320, 220, PNTR_BLACK);
        PNTR_ASSERT(target);

        struct nk_rect bounds = nk_rect(0, 0, 0, 0);
        if (nk_begin(ctx, "Image", nk_rect(0, 0, 200, 200), NK_WINDOW_BORDER)) {
            nk_layout_row_static(ctx, 32, 32, 1);
            bounds = nk_widget_bounds(ctx);
            nk_image(ctx, nk_image_ptr(source));
        }
        nk_end(ctx);

        pntr_draw_nuklear(target, ctx);

        PNTR_ASSERT(bounds.w > 0.0f);
        PNTR_ASSERT(bounds.h > 0.0f);
        PNTR_ASSERT(pntr_image_get_color(target,
            (int)(bounds.x + bounds.w / 2.0f),
            (int)(bounds.y + bounds.h / 2.0f)).value == PNTR_RED.value);

        pntr_unload_image(target);
        pntr_unload_image(source);
    }

    // A clip the caller set has to be honoured while drawing too, not just handed
    // back afterwards, so a GUI cannot paint outside of the viewport it was given.
    {
        pntr_image* viewport = pntr_gen_image_color(320, 220, PNTR_RAYWHITE);
        PNTR_ASSERT(viewport);

        pntr_image_set_clip(viewport, 100, 10, 80, 60);

        // A window wider and taller than the clip, with a button that spans the whole
        // row, so that both the widget and the window border overflow the clip.
        if (nk_begin(ctx, "Clipped", nk_rect(10, 10, 300, 200), NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 30, 1);
            nk_button_label(ctx, "Clipped");
        }
        nk_end(ctx);

        pntr_draw_nuklear(viewport, ctx);

        // Inside the clip, the GUI was drawn.
        PNTR_ASSERT(pntr_image_get_color(viewport, 140, 25).value != PNTR_RAYWHITE.value);
        PNTR_ASSERT(pntr_image_get_color(viewport, 120, 60).value != PNTR_RAYWHITE.value);

        // Outside of it, in every direction, nothing was touched. The button row is
        // drawn after Nuklear's scissor, and the window border after the nk_null_rect
        // that follows it, so both have to end up restricted to the clip.
        PNTR_ASSERT(pntr_image_get_color(viewport, 50, 25).value == PNTR_RAYWHITE.value);
        PNTR_ASSERT(pntr_image_get_color(viewport, 250, 25).value == PNTR_RAYWHITE.value);
        PNTR_ASSERT(pntr_image_get_color(viewport, 140, 80).value == PNTR_RAYWHITE.value);
        PNTR_ASSERT(pntr_image_get_color(viewport, 140, 5).value == PNTR_RAYWHITE.value);
        PNTR_ASSERT(pntr_image_get_color(viewport, 10, 150).value == PNTR_RAYWHITE.value);
        PNTR_ASSERT(pntr_image_get_color(viewport, 200, 209).value == PNTR_RAYWHITE.value);

        // And the caller's clip is still what it was.
        pntr_rectangle clip = pntr_image_get_clip(viewport);
        PNTR_ASSERT(clip.x == 100);
        PNTR_ASSERT(clip.y == 10);
        PNTR_ASSERT(clip.width == 80);
        PNTR_ASSERT(clip.height == 60);

        pntr_unload_image(viewport);
    }

    // A GUI entirely outside of the caller's clip has to clip to nothing, rather
    // than to an empty rectangle that pntr_image_set_clip() would have ignored.
    {
        pntr_image* viewport = pntr_gen_image_color(320, 220, PNTR_RAYWHITE);
        PNTR_ASSERT(viewport);

        pntr_image_set_clip(viewport, 200, 150, 50, 50);

        if (nk_begin(ctx, "Outside", nk_rect(0, 0, 100, 100), NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 30, 1);
            nk_button_label(ctx, "Outside");
        }
        nk_end(ctx);

        pntr_draw_nuklear(viewport, ctx);

        for (int y = 0; y < viewport->height; y++) {
            for (int x = 0; x < viewport->width; x++) {
                PNTR_ASSERT(pntr_image_get_color(viewport, x, y).value == PNTR_RAYWHITE.value);
            }
        }

        pntr_rectangle clip = pntr_image_get_clip(viewport);
        PNTR_ASSERT(clip.x == 200);
        PNTR_ASSERT(clip.y == 150);
        PNTR_ASSERT(clip.width == 50);
        PNTR_ASSERT(clip.height == 50);

        pntr_unload_image(viewport);
    }

    // Custom commands are handed the destination image as their canvas.
    {
        pntr_image* target = pntr_gen_image_color(320, 220, PNTR_BLACK);
        PNTR_ASSERT(target);
        pntr_color color = PNTR_GREEN;

        if (nk_begin(ctx, "Custom", nk_rect(0, 0, 200, 200), NK_WINDOW_NO_SCROLLBAR)) {
            struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
            nk_push_custom(canvas, nk_rect(20, 30, 40, 50), pntr_nuklear_test_custom, nk_handle_ptr(&color));
            nk_push_custom(canvas, nk_rect(0, 0, 10, 10), NULL, nk_handle_ptr(&color));
        }
        nk_end(ctx);

        pntr_draw_nuklear(target, ctx);

        PNTR_ASSERT(pntr_image_get_color(target, 40, 55).value == PNTR_GREEN.value);

        pntr_unload_image(target);
    }

    // Scaling defaults to 1, ignores nonsense, and draws everything bigger.
    {
        PNTR_ASSERT(pntr_nuklear_get_scale(ctx) == 1.0f);
        PNTR_ASSERT(pntr_nuklear_get_scale(NULL) == 1.0f);
        pntr_nuklear_set_scale(NULL, 2.0f);
        pntr_nuklear_set_scale(ctx, 0.0f);
        PNTR_ASSERT(pntr_nuklear_get_scale(ctx) == 1.0f);
        pntr_nuklear_set_scale(ctx, -1.0f);
        PNTR_ASSERT(pntr_nuklear_get_scale(ctx) == 1.0f);

        pntr_nuklear_set_scale(ctx, 2.0f);
        PNTR_ASSERT(pntr_nuklear_get_scale(ctx) == 2.0f);

        pntr_image* source = pntr_gen_image_color(4, 4, PNTR_RED);
        PNTR_ASSERT(source);
        pntr_image* target = pntr_gen_image_color(320, 220, PNTR_BLACK);
        PNTR_ASSERT(target);
        pntr_color color = PNTR_GREEN;

        struct nk_rect bounds = nk_rect(0, 0, 0, 0);
        if (nk_begin(ctx, "Scaled", nk_rect(0, 0, 150, 100), NK_WINDOW_NO_SCROLLBAR)) {
            nk_layout_row_static(ctx, 32, 32, 1);
            bounds = nk_widget_bounds(ctx);
            nk_image(ctx, nk_image_ptr(source));
            nk_layout_row_dynamic(ctx, 20, 1);
            nk_label(ctx, "Scaled", NK_TEXT_LEFT);
            nk_push_custom(nk_window_get_canvas(ctx), nk_rect(100, 60, 10, 10), pntr_nuklear_test_custom, nk_handle_ptr(&color));
        }
        nk_end(ctx);

        pntr_draw_nuklear(target, ctx);

        // The image's far corner, past its unscaled bounds, is now covered.
        PNTR_ASSERT(bounds.w > 0.0f);
        PNTR_ASSERT(pntr_image_get_color(target,
            (int)((bounds.x + bounds.w) * 2.0f) - 2,
            (int)((bounds.y + bounds.h) * 2.0f) - 2).value == PNTR_RED.value);

        // Custom commands get scaled bounds: (100, 60, 10, 10) becomes (200, 120, 20, 20).
        PNTR_ASSERT(pntr_image_get_color(target, 218, 138).value == PNTR_GREEN.value);
        PNTR_ASSERT(pntr_image_get_color(target, 198, 118).value != PNTR_GREEN.value);

        // The window fills twice its unscaled size, and no further.
        PNTR_ASSERT(pntr_image_get_color(target, 290, 190).value != PNTR_BLACK.value);
        PNTR_ASSERT(pntr_image_get_color(target, 310, 210).value == PNTR_BLACK.value);

        pntr_nuklear_set_scale(ctx, 1.0f);
        pntr_unload_image(target);
        pntr_unload_image(source);
    }

    // An image drawn smaller averages all of its pixels, so black and white columns turn gray.
    {
        pntr_image* source = pntr_gen_image_color(64, 64, PNTR_WHITE);
        PNTR_ASSERT(source);
        for (int x = 0; x < 64; x += 4) {
            pntr_draw_line_vertical(source, x, 0, 64, PNTR_BLACK);
        }
        pntr_image* target = pntr_gen_image_color(320, 220, PNTR_RED);
        PNTR_ASSERT(target);

        struct nk_rect bounds = nk_rect(0, 0, 0, 0);
        if (nk_begin(ctx, "Shrunk", nk_rect(0, 0, 150, 100), NK_WINDOW_NO_SCROLLBAR)) {
            nk_layout_row_static(ctx, 16, 16, 1);
            bounds = nk_widget_bounds(ctx);
            nk_image(ctx, pntr_image_nk(source));
        }
        nk_end(ctx);
        pntr_draw_nuklear(target, ctx);

        // Each pixel covers one black column, and three white ones.
        PNTR_ASSERT(bounds.w == 16.0f && bounds.h == 16.0f);
        for (int x = 0; x < 16; x++) {
            pntr_color color = pntr_image_get_color(target, (int)bounds.x + x, (int)bounds.y + 8);
            PNTR_ASSERT(pntr_color_r(color) >= 180 && pntr_color_r(color) <= 200);
        }

        pntr_unload_image(target);
        pntr_unload_image(source);
    }

    // Text scaled down keeps every part of its letters: a font of one glyph, that is white only
    // where nearest neighbour does not look, still has some of it left.
    {
        pntr_image* atlas = pntr_gen_image_color(4, 4, PNTR_BLANK);
        PNTR_ASSERT(atlas);
        for (int y = 0; y < 4; y++) {
            pntr_draw_point(atlas, 1, y, PNTR_WHITE);
            pntr_draw_point(atlas, 3, y, PNTR_WHITE);
        }
        pntr_font* lines = pntr_load_font_tty_from_image(atlas, 4, 4, "A");
        PNTR_ASSERT(lines);
        pntr_font* small = _pntr_nuklear_scaled_font_get((_pntr_nuklear_context*)ctx, lines, 0.5f, PNTR_WHITE);
        PNTR_ASSERT(small != NULL);
        PNTR_ASSERT(pntr_color_a(pntr_image_get_color(small->atlas, 0, 0)) > 100);
        _pntr_nuklear_clear_scaled_fonts((_pntr_nuklear_context*)ctx);
        pntr_unload_font(lines);
    }

    // Circles, ellipses and arcs stay inside of the bounds Nuklear gave them, and arcs
    // reach the end of their sweep, both unscaled and once scaled up.
    {
        const float scales[] = {1.0f, 1.5f, 2.0f};
        for (int s = 0; s < 3; s++) {
            float scale = scales[s];
            pntr_nuklear_set_scale(ctx, scale);
            pntr_image* target = pntr_gen_image_color((int)(320 * scale), (int)(220 * scale), PNTR_BLACK);
            PNTR_ASSERT(target);
            struct nk_style_item background = ctx->style.window.fixed_background;
            ctx->style.window.fixed_background = nk_style_item_color(nk_rgb(0, 0, 0));

            if (nk_begin(ctx, "Shapes", nk_rect(0, 0, 320, 220), NK_WINDOW_NO_SCROLLBAR)) {
                struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
                nk_fill_circle(canvas, nk_rect(20, 20, 21, 21), pntr_color_to_nk_color(PNTR_RED));
                nk_stroke_circle(canvas, nk_rect(60, 20, 20, 20), 1, pntr_color_to_nk_color(PNTR_RED));
                nk_fill_circle(canvas, nk_rect(100, 20, 30, 20), pntr_color_to_nk_color(PNTR_RED));
                // Thick outlines grow both ways from their radius, and must still fit.
                nk_stroke_circle(canvas, nk_rect(140, 20, 20, 20), 3, pntr_color_to_nk_color(PNTR_RED));
                // Long enough to be capped at PNTR_MAX_ARC_SEGMENTS.
                nk_fill_arc(canvas, 160, 60, 150, 0.0f, NK_PI, pntr_color_to_nk_color(PNTR_GREEN));
            }
            nk_end(ctx);
            pntr_draw_nuklear(target, ctx);
            ctx->style.window.fixed_background = background;

            // Each shape touches the edges of its scaled bounds, and nothing outside of them,
            // except that filled shapes of an even size round up, 1px past the right and bottom.
            struct { int x, y, w, h; bool filled; } bounds[] = {{20, 20, 21, 21, true}, {60, 20, 20, 20, false}, {100, 20, 30, 20, true}, {140, 20, 20, 20, false}};
            for (int i = 0; i < 4; i++) {
                int bx = (int)((float)bounds[i].x * scale);
                int by = (int)((float)bounds[i].y * scale);
                int bw = (int)((float)(bounds[i].x + bounds[i].w) * scale) - bx;
                int bh = (int)((float)(bounds[i].y + bounds[i].h) * scale) - by;
                int spillX = (bounds[i].filled && bw % 2 == 0) ? 1 : 0;
                int spillY = (bounds[i].filled && bh % 2 == 0) ? 1 : 0;
                int minX = 9999, minY = 9999, maxX = -1, maxY = -1;
                for (int y = by - 3; y < by + bh + 3; y++) {
                    for (int x = bx - 3; x < bx + bw + 3; x++) {
                        if (pntr_image_get_color(target, x, y).value == PNTR_RED.value) {
                            if (x < minX) minX = x;
                            if (y < minY) minY = y;
                            if (x > maxX) maxX = x;
                            if (y > maxY) maxY = y;
                        }
                    }
                }
                PNTR_ASSERT(minX == bx);
                PNTR_ASSERT(minY == by);
                PNTR_ASSERT(maxX <= bx + bw - 1 + spillX);
                PNTR_ASSERT(maxY <= by + bh - 1 + spillY);
                PNTR_ASSERT(maxX >= bx + bw - 2 + spillX);
                PNTR_ASSERT(maxY >= by + bh - 2 + spillY);
            }

            // The half circle runs from 0 to PI, so it is filled right up to its left end.
            PNTR_ASSERT(pntr_image_get_color(target, (int)(14 * scale), (int)(61 * scale)).value == PNTR_GREEN.value);

            pntr_unload_image(target);
        }
        pntr_nuklear_set_scale(ctx, 1.0f);
    }

    // Scaled text is drawn with a cached, scaled copy of the font, which looks the same as
    // scaling the rendered text did, and is reused rather than made again every frame.
    {
        struct nk_context* scaled = pntr_load_nuklear(font);
        PNTR_ASSERT(scaled);
        _pntr_nuklear_context* state = (_pntr_nuklear_context*)scaled;
        for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
            PNTR_ASSERT(state->scaledFonts[i].source == NULL);
        }

        pntr_nuklear_set_scale(scaled, 2.0f);
        pntr_image* target = pntr_gen_image_color(640, 440, PNTR_RAYWHITE);
        PNTR_ASSERT(target);
        pntr_nuklear_test_gui(scaled);
        pntr_draw_nuklear(target, scaled);
        pntr_nuklear_test_golden(target, "pntr_nuklear_test_scale2.png", PNTR_NUKLEAR_TEST_EXPECTED_SCALE2);

        // Each text color the GUI used took a slot of its own, all for the one font.
        pntr_font* cached[PNTR_NUKLEAR_FONT_CACHE_SIZE];
        int used = 0;
        for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
            cached[i] = state->scaledFonts[i].scaled;
            if (state->scaledFonts[i].source != NULL) {
                PNTR_ASSERT(state->scaledFonts[i].source == font);
                PNTR_ASSERT(state->scaledFonts[i].scale == 2.0f);
                PNTR_ASSERT(cached[i] != NULL);
                used++;
            }
        }
        PNTR_ASSERT(used > 0);
        PNTR_ASSERT(state->scaledFontsNext == 0);

        // Drawing again at the same scale reuses them, without making or evicting any.
        pntr_nuklear_test_gui(scaled);
        pntr_draw_nuklear(target, scaled);
        pntr_nuklear_test_golden(target, "pntr_nuklear_test_scale2.png", PNTR_NUKLEAR_TEST_EXPECTED_SCALE2);
        for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
            PNTR_ASSERT(state->scaledFonts[i].scaled == cached[i]);
        }
        PNTR_ASSERT(state->scaledFontsNext == 0);

        // The same font and scale in two colors takes two slots, and each is found again.
        pntr_nuklear_set_scale(scaled, 1.5f);
        pntr_font* red = _pntr_nuklear_scaled_font_get(state, font, 1.5f, PNTR_RED);
        pntr_font* green = _pntr_nuklear_scaled_font_get(state, font, 1.5f, PNTR_GREEN);
        PNTR_ASSERT(red != NULL && green != NULL && red != green);
        PNTR_ASSERT(state->scaledFonts[0].scaled == red);
        PNTR_ASSERT(state->scaledFonts[1].scaled == green);
        PNTR_ASSERT(_pntr_nuklear_scaled_font_get(state, font, 1.5f, PNTR_RED) == red);
        PNTR_ASSERT(_pntr_nuklear_scaled_font_get(state, font, 1.5f, PNTR_GREEN) == green);

        // More fonts than there are slots evict the oldest in turn, rather than growing.
        #define PNTR_NUKLEAR_TEST_FONTS (PNTR_NUKLEAR_FONT_CACHE_SIZE + 2)
        pntr_font* fonts[PNTR_NUKLEAR_TEST_FONTS];
        for (int i = 0; i < PNTR_NUKLEAR_TEST_FONTS; i++) {
            fonts[i] = pntr_font_copy(font);
            PNTR_ASSERT(fonts[i]);
            PNTR_ASSERT(_pntr_nuklear_scaled_font_get(state, fonts[i], 1.5f, PNTR_RED) != NULL);
        }
        for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
            // The red and green fonts were in slots 0 and 1, then fonts[0] and fonts[1]
            // went in slots 2 and 3, so those four were the ones evicted.
            pntr_font* source = state->scaledFonts[i].source;
            PNTR_ASSERT(source != NULL && source != font && source != fonts[0] && source != fonts[1]);
            PNTR_ASSERT(state->scaledFonts[i].scaled != NULL);
        }
        PNTR_ASSERT(state->scaledFonts[0].source == fonts[PNTR_NUKLEAR_FONT_CACHE_SIZE - 2]);
        PNTR_ASSERT(state->scaledFonts[3].source == fonts[PNTR_NUKLEAR_FONT_CACHE_SIZE + 1]);
        PNTR_ASSERT(state->scaledFontsNext == 4);

        // Changing the scale leaves every cached font stale, so they are all unloaded.
        pntr_nuklear_set_scale(scaled, 3.0f);
        for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
            PNTR_ASSERT(state->scaledFonts[i].source == NULL);
            PNTR_ASSERT(state->scaledFonts[i].scaled == NULL);
        }

        // Unloading the context unloads whatever it still has cached.
        pntr_nuklear_test_gui(scaled);
        pntr_draw_nuklear(target, scaled);
        PNTR_ASSERT(state->scaledFonts[0].source == font);
        PNTR_ASSERT(state->scaledFonts[0].scale == 3.0f);
        pntr_unload_nuklear(scaled);

        for (int i = 0; i < PNTR_NUKLEAR_TEST_FONTS; i++) {
            pntr_unload_font(fonts[i]);
        }
        pntr_unload_image(target);
    }

    // A font set with nk_style_set_font() belongs to the caller, so unloading the
    // context must not free it.
    {
        struct nk_context* other = pntr_load_nuklear(font);
        PNTR_ASSERT(other);
        struct nk_user_font userFont = *other->style.font;
        nk_style_set_font(other, &userFont);
        PNTR_ASSERT(other->style.font == &userFont);
        pntr_unload_nuklear(other);
    }

    // Unload
    pntr_unload_font(font);
    pntr_unload_image(image);
    pntr_unload_nuklear(ctx);

    return 0;
}
