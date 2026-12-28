/**
 * Drives pntr_nuklear_update() headlessly, through pntr_app's CLI platform with
 * termbox disabled. Key presses are pushed in with pntr_app_process_event(), the
 * way a platform would, and each frame ends with pntr_app_pre_events().
 */
#include <stdio.h>
#include <stdbool.h>

struct pntr_app;
static bool test_show_mouse(struct pntr_app* app, bool show);
#define PNTR_APP_SHOW_MOUSE test_show_mouse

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

/** Whether the mouse is showing, as pntr_app_show_mouse() last left it. */
static bool test_mouse_shown = true;

/**
 * Stands in for the platform's pntr_app_show_mouse(), which the CLI platform does not
 * have. Hiding the mouse centers it, as raylib's does.
 */
static bool test_show_mouse(struct pntr_app* app, bool show) {
    test_mouse_shown = show;
    if (!show) {
        app->mouseX = (float)(app->width / 2);
        app->mouseY = (float)(app->height / 2);
    }
    return true;
}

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
 * Move the mouse, as a platform would.
 */
static void test_move(pntr_app* app, float x, float y) {
    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
    event.mouseX = x;
    event.mouseY = y;
    pntr_app_process_event(app, &event);
}

/**
 * Move the mouse and press or release the left button, as a platform would.
 */
static void test_mouse(pntr_app* app, float x, float y, bool down) {
    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
    event.mouseX = x;
    event.mouseY = y;
    pntr_app_process_event(app, &event);

    event = (pntr_app_event){0};
    event.type = down ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
    event.mouseButton = PNTR_APP_MOUSE_BUTTON_LEFT;
    pntr_app_process_event(app, &event);
}

/**
 * Turn the mouse wheel, as a platform would. Positive is up.
 */
static void test_wheel(pntr_app* app, int wheel) {
    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
    event.mouseWheel = wheel;
    pntr_app_process_event(app, &event);
}

/**
 * An application's own clipboard callback.
 */
static void test_clipboard_copy(nk_handle userdata, const char* text, int len) {
    (void)userdata;
    (void)text;
    (void)len;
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

/**
 * Run a frame with a window wider and taller than it shows, and return how far it is scrolled.
 * The scroll Nuklear was given this frame goes into delta.
 */
static struct nk_vec2 test_scroll_frame(struct nk_context* ctx, pntr_app* app, pntr_image* image, struct nk_vec2* delta) {
    nk_uint x = 0;
    nk_uint y = 0;
    test_update(ctx, app, 0.016f);
    *delta = ctx->input.mouse.scroll_delta;
    if (nk_begin(ctx, "Scroll", nk_rect(0, 0, 100, 80), 0)) {
        for (int i = 0; i < 10; i++) {
            nk_layout_row_static(ctx, 20, 400, 1);
            nk_label(ctx, "Scroll", NK_TEXT_LEFT);
        }
        nk_window_get_scroll(ctx, &x, &y);
    }
    nk_end(ctx);
    test_end(ctx, app, image);
    return nk_vec2((float)x, (float)y);
}

/**
 * Run a frame with a property to drag, and give back where it is.
 */
static struct nk_rect test_property_frame(struct nk_context* ctx, pntr_app* app, pntr_image* image, int* value) {
    struct nk_rect bounds = nk_rect(0, 0, 0, 0);
    test_update(ctx, app, 0.016f);
    if (nk_begin(ctx, "Property", nk_rect(0, 0, 300, 100), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 30, 1);
        bounds = nk_widget_bounds(ctx);
        nk_property_int(ctx, "#Value", 0, value, 1000, 1, 1.0f);
    }
    nk_end(ctx);
    test_end(ctx, app, image);
    return bounds;
}

/**
 * Click the left mouse button at the given spot, and return whether Nuklear saw it as a
 * double click. The press comes the given seconds after the last frame, and the release
 * a moment later.
 */
static bool test_click(struct nk_context* ctx, pntr_app* app, pntr_image* image, float x, float y, float deltaTime) {
    test_mouse(app, x, y, true);
    test_update(ctx, app, deltaTime);
    bool doubleClick = ctx->input.mouse.buttons[NK_BUTTON_DOUBLE].down != 0;
    test_end(ctx, app, image);
    test_mouse(app, x, y, false);
    test_update(ctx, app, 0.01f);
    test_end(ctx, app, image);
    return doubleClick;
}

/**
 * Run a frame with a single button in it, and return whether it was clicked.
 */
static bool test_button_frame(struct nk_context* ctx, pntr_app* app, pntr_image* image) {
    bool clicked = false;
    test_update(ctx, app, 0.016f);
    if (nk_begin(ctx, "Button", nk_rect(0, 0, 300, 100), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 60, 1);
        clicked = nk_button_label(ctx, "Click") != 0;
    }
    nk_end(ctx);
    test_end(ctx, app, image);
    return clicked;
}

/**
 * Run a frame with a single text field in it, focusing it when asked. Each kind of
 * field gets its own window, so one's edit mode doesn't carry over to the other.
 */
static void test_edit_frame(struct nk_context* ctx, pntr_app* app, pntr_image* image, float deltaTime, nk_flags flags, bool focus, char* buffer, int* len, int max) {
    test_update(ctx, app, deltaTime);
    if (nk_begin(ctx, (flags & NK_EDIT_ALWAYS_INSERT_MODE) ? "Field" : "Editor", nk_rect(0, 0, 300, 100), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 60, 1);
        if (focus) {
            nk_edit_focus(ctx, flags);
        }
        nk_edit_string(ctx, flags, buffer, len, max, nk_filter_default);
    }
    nk_end(ctx);
    test_end(ctx, app, image);
}

/**
 * Press and release a key, with a text field focused by test_edit_frame() in place.
 */
static void test_edit_tap(struct nk_context* ctx, pntr_app* app, pntr_image* image, pntr_app_key key, char* buffer, int* len, int max) {
    test_key(app, key, true);
    test_edit_frame(ctx, app, image, 0.01f, NK_EDIT_FIELD, false, buffer, len, max);
    test_key(app, key, false);
    test_edit_frame(ctx, app, image, 0.01f, NK_EDIT_FIELD, false, buffer, len, max);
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

    // Holding Backspace deletes once, then repeats after PNTR_NUKLEAR_KEY_REPEAT_DELAY.
    {
        char buffer[64] = "abcdefghijklmnopqrstuvwxyz";
        int len = 26;
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, true, buffer, &len, (int)sizeof(buffer));

        // Move to the end.
        test_key(&app, PNTR_APP_KEY_END, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        test_key(&app, PNTR_APP_KEY_END, false);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));

        test_key(&app, PNTR_APP_KEY_BACKSPACE, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        PNTR_ASSERT(len == 25);

        // Still inside the delay.
        for (int i = 0; i < 40; i++) {
            test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        }
        PNTR_ASSERT(len == 25);

        // 0.6 seconds held: past the delay, so a couple of repeats have come through.
        for (int i = 0; i < 20; i++) {
            test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        }
        PNTR_ASSERT(len >= 22 && len <= 24);

        // Letting go stops it.
        test_key(&app, PNTR_APP_KEY_BACKSPACE, false);
        int released = len;
        for (int i = 0; i < 100; i++) {
            test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        }
        PNTR_ASSERT(len == released);

        // Holding a letter types it, then repeats it.
        test_key(&app, PNTR_APP_KEY_Q, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        PNTR_ASSERT(len == released + 1);
        PNTR_ASSERT(buffer[len - 1] == 'q');
        for (int i = 0; i < 60; i++) {
            test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        }
        PNTR_ASSERT(len >= released + 3 && len <= released + 4);
        PNTR_ASSERT(buffer[len - 1] == 'q' && buffer[len - 2] == 'q');
        test_key(&app, PNTR_APP_KEY_Q, false);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));

        // A long frame still only repeats once.
        test_key(&app, PNTR_APP_KEY_BACKSPACE, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        int before = len;
        test_edit_frame(ctx, &app, image, 2.0f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
        PNTR_ASSERT(len == before - 1);
        test_key(&app, PNTR_APP_KEY_BACKSPACE, false);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, false, buffer, &len, (int)sizeof(buffer));
    }

    // NK_EDIT_EDITOR starts out in view mode, and Insert lets it be typed into.
    {
        char buffer[64] = "";
        int len = 0;
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, true, buffer, &len, (int)sizeof(buffer));

        test_key(&app, PNTR_APP_KEY_Q, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, false, buffer, &len, (int)sizeof(buffer));
        test_key(&app, PNTR_APP_KEY_Q, false);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, false, buffer, &len, (int)sizeof(buffer));
        PNTR_ASSERT(len == 0);

        test_key(&app, PNTR_APP_KEY_INSERT, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, false, buffer, &len, (int)sizeof(buffer));
        test_key(&app, PNTR_APP_KEY_INSERT, false);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, false, buffer, &len, (int)sizeof(buffer));

        test_key(&app, PNTR_APP_KEY_Q, true);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, false, buffer, &len, (int)sizeof(buffer));
        test_key(&app, PNTR_APP_KEY_Q, false);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_EDITOR, false, buffer, &len, (int)sizeof(buffer));
        PNTR_ASSERT(len == 1 && buffer[0] == 'q');
    }

    // Caps Lock types the letters uppercase, and Shift lowercase while it's on, but leaves
    // the other keys alone. Pressing it again turns it off.
    {
        char buffer[64] = "";
        int len = 0;
        int max = (int)sizeof(buffer);
        test_edit_frame(ctx, &app, image, 0.01f, NK_EDIT_FIELD, true, buffer, &len, max);

        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_CAPS_LOCK, buffer, &len, max);
        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_Q, buffer, &len, max);
        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_1, buffer, &len, max);
        test_key(&app, PNTR_APP_KEY_LEFT_SHIFT, true);
        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_Q, buffer, &len, max);
        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_1, buffer, &len, max);
        test_key(&app, PNTR_APP_KEY_LEFT_SHIFT, false);
        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_CAPS_LOCK, buffer, &len, max);
        test_edit_tap(ctx, &app, image, PNTR_APP_KEY_Q, buffer, &len, max);
        PNTR_ASSERT(len == 5);
        PNTR_ASSERT(buffer[0] == 'Q' && buffer[1] == '1' && buffer[2] == 'q' && buffer[3] == '!' && buffer[4] == 'q');
    }

    // Two quick left clicks in the same spot make a double click, and the next one starts over.
    PNTR_ASSERT(!test_click(ctx, &app, image, 50, 50, 0.05f));
    PNTR_ASSERT(test_click(ctx, &app, image, 50, 50, 0.05f));
    PNTR_ASSERT(!test_click(ctx, &app, image, 50, 50, 0.05f));

    // Too slow is not a double click.
    PNTR_ASSERT(!test_click(ctx, &app, image, 50, 50, 1.0f));

    // Two quick clicks that are close by still count, but far apart do not.
    PNTR_ASSERT(!test_click(ctx, &app, image, 50, 50, 1.0f));
    PNTR_ASSERT(test_click(ctx, &app, image, 53, 52, 0.05f));
    PNTR_ASSERT(!test_click(ctx, &app, image, 50, 50, 1.0f));
    PNTR_ASSERT(!test_click(ctx, &app, image, 50 + PNTR_NUKLEAR_DOUBLE_CLICK_DISTANCE + 20, 50, 0.05f));

    // Each context times its own double clicks, so a click in one, then quickly in another,
    // is not a double click in the second.
    {
        struct nk_context* other = pntr_load_nuklear(font);
        PNTR_ASSERT(other);
        pntr_app otherApp = {0};
        otherApp.width = image->width;
        otherApp.height = image->height;

        PNTR_ASSERT(!test_click(ctx, &app, image, 50, 50, 1.0f));
        PNTR_ASSERT(!test_click(other, &otherApp, image, 50, 50, 0.05f));
        PNTR_ASSERT(test_click(other, &otherApp, image, 50, 50, 0.05f));

        pntr_unload_nuklear(other);
    }

    // A click or key that comes and goes between two frames is down for one, then up again.
    {
        struct nk_context* quick = pntr_load_nuklear(font);
        PNTR_ASSERT(quick);
        test_move(&app, 100, 40);
        PNTR_ASSERT(!test_button_frame(quick, &app, image));
        test_mouse(&app, 100, 40, true);
        test_mouse(&app, 100, 40, false);
        int clicks = 0;
        for (int i = 0; i < 4; i++) {
            clicks += test_button_frame(quick, &app, image) ? 1 : 0;
        }
        PNTR_ASSERT(clicks == 1);

        // Two of them soon after each other are a double click.
        test_update(quick, &app, 1.0f);
        test_end(quick, &app, image);
        for (int i = 0; i < 2; i++) {
            test_mouse(&app, 100, 40, true);
            test_mouse(&app, 100, 40, false);
            test_update(quick, &app, 0.05f);
            PNTR_ASSERT((quick->input.mouse.buttons[NK_BUTTON_DOUBLE].down != 0) == (i == 1));
            test_end(quick, &app, image);
            test_update(quick, &app, 0.05f);
            PNTR_ASSERT(quick->input.mouse.buttons[NK_BUTTON_DOUBLE].down == 0);
            test_end(quick, &app, image);
        }

        test_key(&app, PNTR_APP_KEY_BACKSPACE, true);
        test_key(&app, PNTR_APP_KEY_BACKSPACE, false);
        test_update(quick, &app, 0.016f);
        PNTR_ASSERT(test_pressed(quick, NK_KEY_BACKSPACE));
        test_end(quick, &app, image);
        test_update(quick, &app, 0.016f);
        PNTR_ASSERT(!test_pressed(quick, NK_KEY_BACKSPACE));
        PNTR_ASSERT(!quick->input.keyboard.keys[NK_KEY_BACKSPACE].down);
        test_end(quick, &app, image);
        pntr_unload_nuklear(quick);
    }

    // The mouse wheel scrolls down, and with Shift held, scrolls right instead.
    {
        struct nk_vec2 delta;
        test_mouse(&app, 40, 40, false);
        test_scroll_frame(ctx, &app, image, &delta);
        struct nk_vec2 scroll = test_scroll_frame(ctx, &app, image, &delta);
        PNTR_ASSERT(scroll.x == 0 && scroll.y == 0);

        // Nuklear scrolls the window as it ends, so the scroll shows in the frame after.
        test_wheel(&app, -1);
        test_scroll_frame(ctx, &app, image, &delta);
        PNTR_ASSERT(delta.x == 0 && delta.y == -1);
        scroll = test_scroll_frame(ctx, &app, image, &delta);
        PNTR_ASSERT(scroll.x == 0 && scroll.y > 0);

        test_key(&app, PNTR_APP_KEY_LEFT_SHIFT, true);
        test_wheel(&app, -1);
        test_scroll_frame(ctx, &app, image, &delta);
        PNTR_ASSERT(delta.x == -1 && delta.y == 0);
        float scrollY = scroll.y;
        scroll = test_scroll_frame(ctx, &app, image, &delta);
        PNTR_ASSERT(scroll.x > 0 && scroll.y == scrollY);
        test_key(&app, PNTR_APP_KEY_LEFT_SHIFT, false);
    }

    // The clipboard is pntr_app's, unless the application set its own, even without any userdata.
    {
        PNTR_ASSERT(ctx->clip.copy == pntr_nuklear_clipboard_copy);
        PNTR_ASSERT(ctx->clip.paste == pntr_nuklear_clipboard_paste);
        PNTR_ASSERT(ctx->clip.userdata.ptr == &app);

        struct nk_context* other = pntr_load_nuklear(font);
        PNTR_ASSERT(other);
        other->clip.copy = test_clipboard_copy;
        test_update(other, &app, 0.016f);
        PNTR_ASSERT(other->clip.copy == test_clipboard_copy);
        PNTR_ASSERT(other->clip.userdata.ptr == NULL);
        pntr_unload_nuklear(other);
    }

    // Dragging a property hides the mouse, and keeps Nuklear's mouse where the drag started
    // while the value follows how far the mouse moves, leaving out the jump to the center
    // from hiding it. Letting go shows the mouse again.
    {
        int value = 100;
        test_move(&app, 0, 0);
        struct nk_rect bounds = test_property_frame(ctx, &app, image, &value);
        float x = bounds.x + bounds.w / 2;
        float y = bounds.y + bounds.h / 2;

        test_mouse(&app, x, y, true);
        test_property_frame(ctx, &app, image, &value);
        PNTR_ASSERT(ctx->input.mouse.grabbed);
        PNTR_ASSERT(test_mouse_shown);

        test_move(&app, x + 20, y);
        test_property_frame(ctx, &app, image, &value);
        PNTR_ASSERT(!test_mouse_shown);
        PNTR_ASSERT(app.mouseX == (float)(app.width / 2));
        PNTR_ASSERT(value == 120);
        PNTR_ASSERT(ctx->input.mouse.pos.x == (float)(int)x);

        test_move(&app, app.mouseX + 5, app.mouseY + 5);
        test_property_frame(ctx, &app, image, &value);
        PNTR_ASSERT(!test_mouse_shown);
        PNTR_ASSERT(value == 125);
        PNTR_ASSERT(ctx->input.mouse.pos.x == (float)(int)x && ctx->input.mouse.pos.y == (float)(int)y);

        test_mouse(&app, app.mouseX, app.mouseY, false);
        test_property_frame(ctx, &app, image, &value);
        PNTR_ASSERT(!ctx->input.mouse.grabbed);
        test_property_frame(ctx, &app, image, &value);
        PNTR_ASSERT(test_mouse_shown);
        PNTR_ASSERT(value == 125);
        PNTR_ASSERT(ctx->input.mouse.pos.x == (float)(int)app.mouseX);
    }

    pntr_unload_nuklear(ctx);
    pntr_unload_image(image);
    pntr_unload_font(font);

    return 0;
}
