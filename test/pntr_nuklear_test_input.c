/**
 * Drives pntr_nuklear_update() headlessly, through pntr_app's CLI platform with
 * termbox disabled. Key presses are pushed in with pntr_app_process_event(), the
 * way a platform would, and each frame ends with pntr_app_pre_events().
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
 * Feed the app's input into Nuklear for one frame.
 */
static void test_update(struct nk_context* ctx, pntr_app* app, float deltaTime) {
    app->deltaTime = deltaTime;
    pntr_nuklear_update(ctx, app);
}

/**
 * Finish a frame started with test_update(), after the GUI has been built.
 */
static void test_end(struct nk_context* ctx, pntr_app* app, pntr_image* image) {
    pntr_draw_nuklear(image, ctx);
    pntr_app_pre_events(app);
}

/**
 * Whether Nuklear sees the given key as pressed this frame.
 */
static bool test_pressed(struct nk_context* ctx, enum nk_keys key) {
    return nk_input_is_key_pressed(&ctx->input, key) != 0;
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

    // Ctrl+Right moves by a word, without also moving by a character.
    test_key(&app, PNTR_APP_KEY_LEFT_CONTROL, true);
    test_key(&app, PNTR_APP_KEY_RIGHT, true);
    test_update(ctx, &app, 0.016f);
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_TEXT_WORD_RIGHT));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_RIGHT));
    test_end(ctx, &app, image);
    test_key(&app, PNTR_APP_KEY_RIGHT, false);

    // Ctrl+Left
    test_key(&app, PNTR_APP_KEY_LEFT, true);
    test_update(ctx, &app, 0.016f);
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_TEXT_WORD_LEFT));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_LEFT));
    test_end(ctx, &app, image);
    test_key(&app, PNTR_APP_KEY_LEFT, false);

    // Ctrl+Page Up jumps to the start, rather than scrolling up a page.
    test_key(&app, PNTR_APP_KEY_PAGE_UP, true);
    test_update(ctx, &app, 0.016f);
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_SCROLL_START));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_SCROLL_UP));
    test_end(ctx, &app, image);
    test_key(&app, PNTR_APP_KEY_PAGE_UP, false);

    // Ctrl+Page Down
    test_key(&app, PNTR_APP_KEY_PAGE_DOWN, true);
    test_update(ctx, &app, 0.016f);
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_SCROLL_END));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_SCROLL_DOWN));
    test_end(ctx, &app, image);
    test_key(&app, PNTR_APP_KEY_PAGE_DOWN, false);

    // Ctrl+Shift+Z redoes, rather than undoing.
    test_key(&app, PNTR_APP_KEY_LEFT_SHIFT, true);
    test_key(&app, PNTR_APP_KEY_Z, true);
    test_update(ctx, &app, 0.016f);
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_TEXT_REDO));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_TEXT_UNDO));
    test_end(ctx, &app, image);
    test_key(&app, PNTR_APP_KEY_Z, false);
    test_key(&app, PNTR_APP_KEY_LEFT_SHIFT, false);
    test_key(&app, PNTR_APP_KEY_LEFT_CONTROL, false);

    // Without Ctrl, the plain keys come back.
    test_key(&app, PNTR_APP_KEY_RIGHT, true);
    test_key(&app, PNTR_APP_KEY_PAGE_UP, true);
    test_update(ctx, &app, 0.016f);
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_RIGHT));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_TEXT_WORD_RIGHT));
    PNTR_ASSERT(test_pressed(ctx, NK_KEY_SCROLL_UP));
    PNTR_ASSERT(!test_pressed(ctx, NK_KEY_SCROLL_START));
    test_end(ctx, &app, image);
    test_key(&app, PNTR_APP_KEY_RIGHT, false);
    test_key(&app, PNTR_APP_KEY_PAGE_UP, false);
    test_update(ctx, &app, 0.016f);
    test_end(ctx, &app, image);

    pntr_unload_nuklear(ctx);
    pntr_unload_image(image);
    pntr_unload_font(font);

    return 0;
}
