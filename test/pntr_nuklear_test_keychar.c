/**
 * Overrides PNTR_NUKLEAR_KEY_CHAR() to type a character past ASCII, and checks that it
 * reaches a text field as UTF-8. Drives pntr_app headlessly, as pntr_nuklear_test_input.c does.
 */
#include <stdio.h>

#define PNTR_DISABLE_MATH
#define PNTR_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_APP_IMPLEMENTATION
#define PNTR_APP_CLI
#define PNTR_APP_DISABLE_TERMBOX
#define PNTR_APP_NO_ENTRY
// pntr and pntr_app are dependencies, so their warnings are not this test's to fail on.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wconversion"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wunused-parameter"
    #pragma GCC diagnostic ignored "-Wpedantic"
#elif defined(_MSC_VER)
    #pragma warning(push, 0)
#endif
#include "pntr.h"
#include "pntr_app.h"
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif
#include "pntr_assert.h"

// E types é while Right Alt is held, as in the README, and every other key is US QWERTY.
#define PNTR_NUKLEAR_KEY_CHAR(app, key, shift) \
    (((key) == PNTR_APP_KEY_E && pntr_app_key_down((app), PNTR_APP_KEY_RIGHT_ALT)) \
        ? 0x00E9 : pntr_nuklear_default_key_char((key), (shift)))
#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

/**
 * Push a key event into the app, as a platform would.
 */
static void test_key(pntr_app* app, pntr_app_key key, bool down) {
    pntr_app_event event = {0};
    event.type = down ? PNTR_APP_EVENTTYPE_KEY_DOWN : PNTR_APP_EVENTTYPE_KEY_UP;
    event.key = key;
    pntr_app_process_event(app, &event);
}

/**
 * Run a frame with a text field in it, focusing it when asked.
 */
static void test_edit_frame(struct nk_context* ctx, pntr_app* app, pntr_image* image, bool focus, char* buffer, int* len, int max) {
    app->deltaTime = 0.01f;
    pntr_nuklear_update(ctx, app);
    if (nk_begin(ctx, "Field", nk_rect(0, 0, 300, 100), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 60, 1);
        if (focus) {
            nk_edit_focus(ctx, NK_EDIT_FIELD);
        }
        nk_edit_string(ctx, NK_EDIT_FIELD, buffer, len, max, nk_filter_default);
    }
    nk_end(ctx);
    pntr_draw_nuklear(image, ctx);
    pntr_app_pre_events(app);
}

/**
 * Press and release a key in the text field.
 */
static void test_tap(struct nk_context* ctx, pntr_app* app, pntr_image* image, pntr_app_key key, char* buffer, int* len, int max) {
    test_key(app, key, true);
    test_edit_frame(ctx, app, image, false, buffer, len, max);
    test_key(app, key, false);
    test_edit_frame(ctx, app, image, false, buffer, len, max);
}

int main(void) {
    pntr_font* font = pntr_load_font_default();
    PNTR_ASSERT(font);
    pntr_image* image = pntr_gen_image_color(320, 120, PNTR_BLACK);
    PNTR_ASSERT(image);
    struct nk_context* ctx = pntr_load_nuklear(font);
    PNTR_ASSERT(ctx);

    pntr_app app = {0};
    app.width = image->width;
    app.height = image->height;

    char buffer[64] = "";
    int len = 0;
    int max = (int)sizeof(buffer);
    test_edit_frame(ctx, &app, image, true, buffer, &len, max);

    // Plain E still types e, through the default.
    test_tap(ctx, &app, image, PNTR_APP_KEY_E, buffer, &len, max);
    PNTR_ASSERT(len == 1 && buffer[0] == 'e');

    // Right Alt and E types é, as its two UTF-8 bytes.
    test_key(&app, PNTR_APP_KEY_RIGHT_ALT, true);
    test_tap(ctx, &app, image, PNTR_APP_KEY_E, buffer, &len, max);
    test_key(&app, PNTR_APP_KEY_RIGHT_ALT, false);
    PNTR_ASSERT(len == 3);
    PNTR_ASSERT(buffer[1] == '\xC3' && buffer[2] == '\xA9');

    // Holding it repeats é too.
    test_key(&app, PNTR_APP_KEY_RIGHT_ALT, true);
    test_key(&app, PNTR_APP_KEY_E, true);
    for (int i = 0; i < 60; i++) {
        test_edit_frame(ctx, &app, image, false, buffer, &len, max);
    }
    test_key(&app, PNTR_APP_KEY_E, false);
    test_key(&app, PNTR_APP_KEY_RIGHT_ALT, false);
    test_edit_frame(ctx, &app, image, false, buffer, &len, max);
    PNTR_ASSERT(len >= 9 && len % 2 == 1);
    for (int i = 1; i < len; i += 2) {
        PNTR_ASSERT(buffer[i] == '\xC3' && buffer[i + 1] == '\xA9');
    }

    pntr_unload_nuklear(ctx);
    pntr_unload_image(image);
    pntr_unload_font(font);

    return 0;
}
