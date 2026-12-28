/**********************************************************************************************
*
*   pntr_nuklear - Nuklear immediate-mode graphical user interface for pntr.
*
*   Copyright 2026 Rob Loach (@RobLoach)
*
*   DEPENDENCIES:
*       pntr https://github.com/robloach/pntr
*       nuklear https://github.com/Immediate-Mode-UI/Nuklear
*
*   CONFIGURATION:
*       Define these before including pntr_nuklear.h. See README.md for the full list.
*
*       PNTR_NUKLEAR_KEY_CHAR(app, key, shift)  Turns a pressed pntr_app key into a typed Unicode codepoint. US QWERTY by default.
*       PNTR_NUKLEAR_DOUBLE_CLICK_TIME          Seconds between two clicks for a double click. Default: 0.3f
*       PNTR_NUKLEAR_DOUBLE_CLICK_DISTANCE      Pixels apart two clicks can be for a double click. Default: 6
*       PNTR_NUKLEAR_KEY_REPEAT_DELAY           Seconds a key is held before it repeats. Default: 0.5f
*       PNTR_NUKLEAR_KEY_REPEAT_RATE            Seconds between repeats of a held key. Default: 0.05f
*       PNTR_NUKLEAR_FONT_CACHE_SIZE            Scaled, tinted fonts kept for drawing text when scaled. Default: 8
*
*   LICENSE: zlib/libpng
*
*   pntr-nuklear is licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software:
*
*   This software is provided "as-is", without any express or implied warranty. In no event
*   will the authors be held liable for any damages arising from the use of this software.
*
*   Permission is granted to anyone to use this software for any purpose, including commercial
*   applications, and to alter it and redistribute it freely, subject to the following restrictions:
*
*     1. The origin of this software must not be misrepresented; you must not claim that you
*     wrote the original software. If you use this software in a product, an acknowledgment
*     in the product documentation would be appreciated but is not required.
*
*     2. Altered source versions must be plainly marked as such, and must not be misrepresented
*     as being the original software.
*
*     3. This notice may not be removed or altered from any source distribution.
*
**********************************************************************************************/

#ifndef PNTR_NUKLEAR_H_
#define PNTR_NUKLEAR_H_

// Set up the nuklear configuration. Each can be overridden by defining it first.
#ifndef NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_STANDARD_VARARGS
#endif
#ifndef NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_FIXED_TYPES
#endif
#ifndef NK_VSNPRINTF
#define NK_VSNPRINTF(s, n, f, a) vsnprintf(s, n, f, a)
#endif
#ifndef NK_INCLUDE_COMMAND_USERDATA
#define NK_INCLUDE_COMMAND_USERDATA
#endif
#ifndef NK_INCLUDE_STANDARD_BOOL
#define NK_INCLUDE_STANDARD_BOOL
#endif
#ifndef NK_MEMSET
#define NK_MEMSET PNTR_MEMSET
#endif
#ifndef NK_MEMCPY
#define NK_MEMCPY PNTR_MEMCPY
#endif
#ifndef NK_SIN
#define NK_SIN PNTR_SINF
#endif
#ifndef NK_COS
#define NK_COS PNTR_COSF
#endif
#ifndef NK_SQRT
#define NK_SQRT PNTR_SQRTF
#endif
#ifndef NK_BUTTON_TRIGGER_ON_RELEASE
#define NK_BUTTON_TRIGGER_ON_RELEASE
#endif

// Include Nuklear
#ifndef PNTR_NUKLEAR_NUKLEAR_H
#define PNTR_NUKLEAR_NUKLEAR_H "nuklear.h"
#endif
// Nuklear is third-party code, so keep its warnings out of the user's build.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Weverything"
#elif defined(_MSC_VER)
    #pragma warning(push, 0)
#endif
#include PNTR_NUKLEAR_NUKLEAR_H
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PNTR_NUKLEAR_API
    #define PNTR_NUKLEAR_API PNTR_API
#endif

#ifdef PNTR_APP_API
#define PNTR_APP_TYPE pntr_app
#else
#define PNTR_APP_TYPE void
#endif

/**
 * Initialize the nuklear pntr context.
 *
 * @param font The font to use when rendering text. Required. It is not copied and stays
 *             owned by the caller: it must outlive the context, and pntr_unload_nuklear()
 *             does not unload it. The same goes for the pntr_font behind any font given to
 *             nk_style_set_font() or nk_style_push_font(), since scaled copies of them are
 *             cached by their address.
 *
 * @return The new nuklear context, or NULL on failure.
 *
 * @see pntr_unload_nuklear()
 */
PNTR_NUKLEAR_API struct nk_context* pntr_load_nuklear(pntr_font* font);

/**
 * Unloads the given nuklear context.
 *
 * @param ctx The context to unload.
 *
 * @see pntr_load_nuklear()
 */
PNTR_NUKLEAR_API void pntr_unload_nuklear(struct nk_context* ctx);

/**
 * Update the Nuklear state based on the given pntr_app.
 *
 * The pntr_app integration is optional, and only used if pntr_app is included before pntr_nuklear.
 *
 * While a property is dragged, the mouse is hidden with pntr_app_show_mouse(), and shown again after.
 *
 * @see https://github.com/robloach/pntr_app
 *
 * @param ctx The nuklear context to handle the event.
 * @param app The pntr_app structure to process.
 */
PNTR_NUKLEAR_API void pntr_nuklear_update(struct nk_context* ctx, PNTR_APP_TYPE* app);

/**
 * Draws the given nuklear context on the destination image.
 *
 * @param dst The destination image to render to.
 * @param ctx The nuklear context to render.
 */
PNTR_NUKLEAR_API void pntr_draw_nuklear(pntr_image* dst, struct nk_context* ctx);

/**
 * Set how much to scale the GUI by when it is drawn.
 *
 * Nuklear keeps working in unscaled coordinates, so lay out windows as if the
 * screen were its size divided by the scale. pntr_draw_nuklear() multiplies
 * everything it draws by the scale, and pntr_nuklear_update() divides the mouse
 * position by it. When feeding input yourself, divide the mouse position by the
 * scale too.
 *
 * @param ctx The nuklear context, as created by pntr_load_nuklear().
 * @param scale How much to scale the GUI by. Defaults to 1.0f. Values of zero or
 *   less are ignored.
 *
 * @see pntr_nuklear_get_scale()
 */
PNTR_NUKLEAR_API void pntr_nuklear_set_scale(struct nk_context* ctx, float scale);

/**
 * Get how much the GUI is scaled by when it is drawn.
 *
 * @param ctx The nuklear context, as created by pntr_load_nuklear().
 *
 * @return The scale, or 1.0f when ctx is NULL.
 *
 * @see pntr_nuklear_set_scale()
 */
PNTR_NUKLEAR_API float pntr_nuklear_get_scale(struct nk_context* ctx);

PNTR_NUKLEAR_API struct nk_rect pntr_rectangle_to_nk_rect(pntr_rectangle rectangle);
PNTR_NUKLEAR_API pntr_color pntr_nk_color_to_color(struct nk_color color);
PNTR_NUKLEAR_API struct nk_color pntr_color_to_nk_color(pntr_color color);
PNTR_NUKLEAR_API pntr_vector pntr_nk_vec2i_to_vector(struct nk_vec2i vector);
PNTR_NUKLEAR_API pntr_color pntr_nk_colorf_to_color(struct nk_colorf color);

/**
 * Converts the given pntr_color to a Nuklear floating point color.
 *
 * @param color The color to convert.
 *
 * @return The equivalent struct nk_colorf.
 *
 * @see pntr_nk_colorf_to_color()
 */
PNTR_NUKLEAR_API struct nk_colorf pntr_color_to_nk_colorf(pntr_color color);

/**
 * Creates a Nuklear reference to the given pntr_image for use in nk_image().
 *
 * @code
 * nk_image(ctx, pntr_image_nk(app->image));
 * @endcode
 *
 * @see nk_image()
 * @see pntr_load_image()
 */
PNTR_NUKLEAR_API struct nk_image pntr_image_nk(pntr_image* image);

/**
 * Draw a filled polygon from an array of Nuklear points.
 *
 * @param dst The destination image to draw to.
 * @param pnts The points making up the polygon.
 * @param count How many points are in the given array. At most
 *   PNTR_NUKLEAR_MAX_POLYGON_POINTS points are drawn.
 * @param col The color to fill the polygon with.
 */
PNTR_NUKLEAR_API void pntr_nuklear_draw_polygon_fill(pntr_image* dst, const struct nk_vec2i *pnts, int count, pntr_color col);

#ifdef __cplusplus
}
#endif

#endif  // PNTR_NUKLEAR_H_

#ifdef PNTR_NUKLEAR_IMPLEMENTATION
#ifndef PNTR_NUKLEAR_IMPLEMENTATION_ONCE
#define PNTR_NUKLEAR_IMPLEMENTATION_ONCE

// When PNTR_ENABLE_FONT is used, it will use its own STB Truetype and STB Rect Pack.
#ifdef STB_RECT_PACK_IMPLEMENTATION
#undef STB_RECT_PACK_IMPLEMENTATION
#endif
#ifdef STB_TRUETYPE_IMPLEMENTATION
#undef STB_TRUETYPE_IMPLEMENTATION
#endif
#define STB_INCLUDE_STB_RECT_PACK_H

// Add pntr_app configurations if needed.
#ifdef PNTR_APP_API
#define NK_KEYSTATE_BASED_INPUT
#endif

#define NK_IMPLEMENTATION

// MSVC reports possibly uninitialized variables while generating code, after any
// pragma pop, so these stay disabled for Nuklear's implementation.
#ifdef _MSC_VER
    #pragma warning(disable: 4701 4703)
#endif
// Nuklear is third-party code, so keep its warnings out of the user's build.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Weverything"
#elif defined(_MSC_VER)
    #pragma warning(push, 0)
#endif
#include PNTR_NUKLEAR_NUKLEAR_H
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Nuklear callback to calculate the width of the given text.
 *
 * @internal
 * @private
 */
static float _pntr_nuklear_text_width(nk_handle font, float height, const char* text, int len) {
    NK_UNUSED(height);
    // pntr measures the whole string when given a length of 0, but Nuklear expects 0.
    if (text == NULL || len <= 0) {
        return 0.0f;
    }
    pntr_font* pntrFont = (pntr_font*)font.ptr;

    // Nuklear gives a length in bytes, while pntr counts characters when
    // PNTR_ENABLE_UTF8 is on, so count the UTF-8 lead bytes in the given bytes.
    #ifdef PNTR_ENABLE_UTF8
    int characters = 0;
    for (int i = 0; i < len; i++) {
        if (((unsigned char)text[i] & 0xC0) != 0x80) {
            characters++;
        }
    }
    if (characters == 0) {
        return 0.0f;
    }
    len = characters;
    #endif

    return (float)pntr_measure_text_ex(pntrFont, text, len).x;
}

static void* pntr_nuklear_alloc(nk_handle handle, void *old, nk_size size) {
    NK_UNUSED(handle);
    NK_UNUSED(old);
    return pntr_load_memory((size_t)size);
}

static void pntr_nuklear_free(nk_handle handle, void *old) {
    NK_UNUSED(handle);
    if (old != NULL) {
        pntr_unload_memory(old);
        (void)nk_inv_sqrt;
    }
}

#ifndef PNTR_NUKLEAR_FONT_CACHE_SIZE
#define PNTR_NUKLEAR_FONT_CACHE_SIZE 8
#endif

/**
 * A copy of a pntr_font scaled up for drawing text at the context's scale, and tinted
 * to the text's color, so it can be drawn without tinting every pixel again.
 *
 * @internal
 */
typedef struct _pntr_nuklear_scaled_font {
    /** The caller's font that was scaled, or NULL when the slot is empty. */
    pntr_font* source;
    float scale;
    pntr_color color;
    pntr_font* scaled;
} _pntr_nuklear_scaled_font;

/**
 * The memory behind every context made by pntr_load_nuklear(). The context comes
 * first, so a struct nk_context* can be cast back to it.
 *
 * @internal
 */
typedef struct _pntr_nuklear_context {
    struct nk_context ctx;
    float scale;

    /** Wraps the caller's pntr_font. Owned by the context, so nk_style_set_font() can swap it out freely. */
    struct nk_user_font font;

    /** The pntr_app_key being held down that repeats, or 0 when there is none. */
    int repeatKey;

    /** How many seconds repeatKey has been held down for, less the repeats already sent. */
    float repeatTime;

    /**
     * Whether Caps Lock is on. pntr_app only reports the key going up and down, so this
     * flips on each press, assuming Caps Lock was off when the context was made.
     */
    bool capsLock;

    /** Whether the mouse was hidden while Nuklear grabs it to drag a property. */
    bool mouseHidden;

    /** Where the app's mouse was at the last update, to measure how far a drag moves it. */
    float mouseX;
    float mouseY;

    /** Seconds since the last left click that could start a double click. */
    float doubleClickTime;

    /** Where that left click was, in Nuklear's unscaled coordinates. */
    int doubleClickX;
    int doubleClickY;

    /** Scaled fonts, so scaled text is not rendered to a new image every frame. */
    _pntr_nuklear_scaled_font scaledFonts[PNTR_NUKLEAR_FONT_CACHE_SIZE];

    /** The slot to evict next when the cache is full. */
    int scaledFontsNext;
} _pntr_nuklear_context;

/**
 * Unload every scaled font that the context has cached.
 *
 * @internal
 */
static void _pntr_nuklear_clear_scaled_fonts(_pntr_nuklear_context* state) {
    for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
        if (state->scaledFonts[i].source != NULL) {
            pntr_unload_font(state->scaledFonts[i].scaled);
        }
        state->scaledFonts[i].source = NULL;
        state->scaledFonts[i].scale = 0.0f;
        state->scaledFonts[i].color.value = 0;
        state->scaledFonts[i].scaled = NULL;
    }
    state->scaledFontsNext = 0;
}

/**
 * Find the given font scaled to the given scale and tinted to the given color, making and
 * caching it when it is not cached yet. Once full, the cache evicts its slots in turn.
 *
 * @internal
 *
 * @return The scaled font, owned by the cache, or NULL if it could not be scaled.
 */
static pntr_font* _pntr_nuklear_scaled_font_get(_pntr_nuklear_context* state, pntr_font* font, float scale, pntr_color color) {
    for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
        if (state->scaledFonts[i].source == font && state->scaledFonts[i].scale == scale && state->scaledFonts[i].color.value == color.value) {
            return state->scaledFonts[i].scaled;
        }
    }

    // Nearest neighbour keeps pixel fonts crisp, but would skip parts of the letters when scaling down.
    pntr_filter filter = (scale < 1.0f) ? PNTR_FILTER_BOX : PNTR_FILTER_NEARESTNEIGHBOR;
    pntr_font* scaled = pntr_font_scale(font, scale, scale, filter);
    if (scaled == NULL) {
        return NULL;
    }

    // Tinting the atlas once gives the same pixels as tinting each one as it is drawn.
    pntr_image_color_tint(scaled->atlas, color);

    // Take an empty slot, or evict the next one in turn.
    int slot = -1;
    for (int i = 0; i < PNTR_NUKLEAR_FONT_CACHE_SIZE; i++) {
        if (state->scaledFonts[i].source == NULL) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = state->scaledFontsNext;
        state->scaledFontsNext = (slot + 1) % PNTR_NUKLEAR_FONT_CACHE_SIZE;
        pntr_unload_font(state->scaledFonts[slot].scaled);
    }

    state->scaledFonts[slot].source = font;
    state->scaledFonts[slot].scale = scale;
    state->scaledFonts[slot].color = color;
    state->scaledFonts[slot].scaled = scaled;
    return scaled;
}

#ifdef PNTR_APP_API
/**
 * Nuklear callback; Paste the current clipboard.
 *
 * @internal
 */
static void
pntr_nuklear_clipboard_paste(nk_handle usr, struct nk_text_edit *edit)
{
    const char* text = pntr_app_clipboard((pntr_app*)usr.ptr);
    if (text != NULL) {
        // Nuklear wants the length in bytes. PNTR_STRLEN counts characters when
        // PNTR_ENABLE_UTF8 is on, so count the bytes here.
        int len = 0;
        while (text[len] != '\0') {
            len++;
        }
        nk_textedit_paste(edit, text, len);
    }
}

/**
 * Nuklear callback; Copy the given text.
 *
 * @internal
 */
static void
pntr_nuklear_clipboard_copy(nk_handle usr, const char *text, int len)
{
    pntr_app_set_clipboard((pntr_app*)usr.ptr, text, len);
}

/**
 * Fallback translation from a pntr_app key press to a printable character, assuming a US QWERTY layout.
 *
 * Override `PNTR_NUKLEAR_KEY_CHAR(app, key, shift)` before including pntr_nuklear.h to
 * delegate to a layout-aware platform API (AZERTY, QWERTZ, Dvorak, etc.). `shift` is
 * whether Shift is held, flipped by Caps Lock for PNTR_APP_KEY_A to PNTR_APP_KEY_Z.
 * It gives the Unicode codepoint to type, such as 0x00E9 for é, which is cast to an
 * nk_rune, so ASCII chars work too. A plain char above 127 does not, as it may be signed.
 * Returns 0 when the key does not produce a printable character.
 *
 * @internal
 */
static nk_rune pntr_nuklear_default_key_char(pntr_app_key key, bool shift) {
    if (key >= PNTR_APP_KEY_A && key <= PNTR_APP_KEY_Z) {
        return shift ? (nk_rune)key : (nk_rune)(key + 32);
    }
    if (key >= PNTR_APP_KEY_KP_0 && key <= PNTR_APP_KEY_KP_9) {
        return (nk_rune)(key - PNTR_APP_KEY_KP_0 + '0');
    }
    switch (key) {
        case PNTR_APP_KEY_SPACE:         return ' ';
        case PNTR_APP_KEY_APOSTROPHE:    return shift ? '"' : '\'';
        case PNTR_APP_KEY_COMMA:         return shift ? '<' : ',';
        case PNTR_APP_KEY_MINUS:         return shift ? '_' : '-';
        case PNTR_APP_KEY_PERIOD:        return shift ? '>' : '.';
        case PNTR_APP_KEY_SLASH:         return shift ? '?' : '/';
        case PNTR_APP_KEY_0:             return shift ? ')' : '0';
        case PNTR_APP_KEY_1:             return shift ? '!' : '1';
        case PNTR_APP_KEY_2:             return shift ? '@' : '2';
        case PNTR_APP_KEY_3:             return shift ? '#' : '3';
        case PNTR_APP_KEY_4:             return shift ? '$' : '4';
        case PNTR_APP_KEY_5:             return shift ? '%' : '5';
        case PNTR_APP_KEY_6:             return shift ? '^' : '6';
        case PNTR_APP_KEY_7:             return shift ? '&' : '7';
        case PNTR_APP_KEY_8:             return shift ? '*' : '8';
        case PNTR_APP_KEY_9:             return shift ? '(' : '9';
        case PNTR_APP_KEY_SEMICOLON:     return shift ? ':' : ';';
        case PNTR_APP_KEY_EQUAL:         return shift ? '+' : '=';
        case PNTR_APP_KEY_LEFT_BRACKET:  return shift ? '{' : '[';
        case PNTR_APP_KEY_BACKSLASH:     return shift ? '|' : '\\';
        case PNTR_APP_KEY_RIGHT_BRACKET: return shift ? '}' : ']';
        case PNTR_APP_KEY_GRAVE_ACCENT:  return shift ? '~' : '`';
        case PNTR_APP_KEY_KP_DECIMAL:    return '.';
        case PNTR_APP_KEY_KP_DIVIDE:     return '/';
        case PNTR_APP_KEY_KP_MULTIPLY:   return '*';
        case PNTR_APP_KEY_KP_SUBTRACT:   return '-';
        case PNTR_APP_KEY_KP_ADD:        return '+';
        default:                         return 0;
    }
}

#ifndef PNTR_NUKLEAR_KEY_CHAR
#define PNTR_NUKLEAR_KEY_CHAR(app, key, shift) pntr_nuklear_default_key_char((key), (shift))
#endif

#ifndef PNTR_NUKLEAR_DOUBLE_CLICK_TIME
#define PNTR_NUKLEAR_DOUBLE_CLICK_TIME 0.3f
#endif

#ifndef PNTR_NUKLEAR_DOUBLE_CLICK_DISTANCE
#define PNTR_NUKLEAR_DOUBLE_CLICK_DISTANCE 6
#endif

#ifndef PNTR_NUKLEAR_KEY_REPEAT_DELAY
#define PNTR_NUKLEAR_KEY_REPEAT_DELAY 0.5f
#endif

#ifndef PNTR_NUKLEAR_KEY_REPEAT_RATE
#define PNTR_NUKLEAR_KEY_REPEAT_RATE 0.05f
#endif

/**
 * Whether holding the given key down repeats it: the editing and navigation keys,
 * and any key that types a character.
 *
 * @internal
 */
static bool _pntr_nuklear_key_repeats(pntr_app* app, pntr_app_key key, bool shift) {
    // The default PNTR_NUKLEAR_KEY_CHAR() does not use the app.
    (void)app;
    switch (key) {
        case PNTR_APP_KEY_BACKSPACE:
        case PNTR_APP_KEY_DELETE:
        case PNTR_APP_KEY_ENTER:
        case PNTR_APP_KEY_KP_ENTER:
        case PNTR_APP_KEY_LEFT:
        case PNTR_APP_KEY_RIGHT:
        case PNTR_APP_KEY_UP:
        case PNTR_APP_KEY_DOWN:
            return true;
        default:
            break;
    }
    return PNTR_NUKLEAR_KEY_CHAR(app, key, shift) != 0;
}

/**
 * Whether to type the given key shifted. Caps Lock flips Shift for the letters only.
 *
 * @internal
 */
static bool _pntr_nuklear_key_shift(_pntr_nuklear_context* state, pntr_app_key key, bool shift) {
    if (state->capsLock && key >= PNTR_APP_KEY_A && key <= PNTR_APP_KEY_Z) {
        return !shift;
    }
    return shift;
}

/**
 * Press a Nuklear key again while it is held down.
 *
 * pntr_app only reports a key going down once, and NK_KEYSTATE_BASED_INPUT only counts
 * a press when the state changes. Releasing and pressing it within the frame makes
 * nk_input_is_key_pressed() report it again. Keys that are not down are left alone.
 *
 * @internal
 */
static void _pntr_nuklear_key_repeat(struct nk_context* ctx, enum nk_keys key) {
    if (ctx->input.keyboard.keys[key].down) {
        nk_input_key(ctx, key, nk_false);
        nk_input_key(ctx, key, nk_true);
    }
}
#endif

PNTR_NUKLEAR_API struct nk_context* pntr_load_nuklear(pntr_font* font) {
    if (font == NULL) {
        return NULL;
    }

    // Build the memory.
    _pntr_nuklear_context* state = (_pntr_nuklear_context*)pntr_load_memory(sizeof(_pntr_nuklear_context));
    if (state == NULL) {
        return NULL;
    }
    struct nk_context* ctx = &state->ctx;
    struct nk_user_font* userFont = &state->font;

    // Allocator
    struct nk_allocator allocator;
    allocator.alloc = pntr_nuklear_alloc;
    allocator.free = pntr_nuklear_free;

    // Set up the font, and find the tallest printable ASCII character. Bytes above
    // 127 are not valid UTF-8 on their own, so they are left out.
    #define PNTR_LOAD_NUKLEAR_ALPHABET_START (33)
    #define PNTR_LOAD_NUKLEAR_ALPHABET_LEN (127 - PNTR_LOAD_NUKLEAR_ALPHABET_START)
    char theAlphabet[PNTR_LOAD_NUKLEAR_ALPHABET_LEN + 1];
    for (int i = 0; i < PNTR_LOAD_NUKLEAR_ALPHABET_LEN; i++) {
        theAlphabet[i] = (char)(i + PNTR_LOAD_NUKLEAR_ALPHABET_START);
    }
    theAlphabet[PNTR_LOAD_NUKLEAR_ALPHABET_LEN] = '\0';

    pntr_vector size = pntr_measure_text_ex(font, theAlphabet, PNTR_LOAD_NUKLEAR_ALPHABET_LEN);
    userFont->height = (float)size.y;
    userFont->width = _pntr_nuklear_text_width;
    userFont->userdata.ptr = font;

    // Create the nuklear environment.
    if (nk_init(ctx, &allocator, userFont) == 0) {
        pntr_unload_memory(state);
        return NULL;
    }

    state->scale = 1.0f;
    state->repeatKey = 0;
    state->repeatTime = 0.0f;
    state->capsLock = false;
    state->mouseHidden = false;
    state->mouseX = 0.0f;
    state->mouseY = 0.0f;
    state->doubleClickTime = 1.0f;
    state->doubleClickX = 0;
    state->doubleClickY = 0;
    PNTR_MEMSET(state->scaledFonts, 0, sizeof(state->scaledFonts));
    state->scaledFontsNext = 0;

    // Let Nuklear know that it may now process events.
    nk_input_begin(ctx);

    return ctx;
}

PNTR_NUKLEAR_API void pntr_unload_nuklear(struct nk_context* ctx) {
    // Skip unloading if it's not set.
    if (ctx == NULL) {
        return;
    }

    // Clear up anything remaining from the context.
    nk_input_end(ctx);
    nk_clear(ctx);

    // Unload the nuklear context, and the scaled fonts it cached.
    nk_free(ctx);
    _pntr_nuklear_clear_scaled_fonts((_pntr_nuklear_context*)ctx);

    // Unload the memory
    pntr_unload_memory(ctx);
}

PNTR_NUKLEAR_API void pntr_nuklear_update(struct nk_context* ctx, PNTR_APP_TYPE* app) {
    if (ctx == NULL || app == NULL) {
        return;
    }

    #ifndef PNTR_APP_API
        return;
    #else
        // Set up the clipboard if needed.
        if (ctx->clip.userdata.ptr == NULL) {
            ctx->clip.userdata.ptr = app;
            ctx->clip.copy = pntr_nuklear_clipboard_copy;
            ctx->clip.paste = pntr_nuklear_clipboard_paste;
        }

        _pntr_nuklear_context* state = (_pntr_nuklear_context*)ctx;

        // Delta Time
        ctx->delta_time_seconds = pntr_app_delta_time(app);

        // Keyboard
        bool shift = pntr_app_key_down(app, PNTR_APP_KEY_LEFT_SHIFT) || pntr_app_key_down(app, PNTR_APP_KEY_RIGHT_SHIFT);
        bool control = pntr_app_key_down(app, PNTR_APP_KEY_LEFT_CONTROL) || pntr_app_key_down(app, PNTR_APP_KEY_RIGHT_CONTROL);
        nk_input_key(ctx, NK_KEY_ALT, pntr_app_key_down(app, PNTR_APP_KEY_LEFT_ALT) || pntr_app_key_down(app, PNTR_APP_KEY_RIGHT_ALT));
        nk_input_key(ctx, NK_KEY_SHIFT, shift);
        nk_input_key(ctx, NK_KEY_CTRL, control);
        nk_input_key(ctx, NK_KEY_DEL, pntr_app_key_down(app, PNTR_APP_KEY_DELETE));
        nk_input_key(ctx, NK_KEY_ENTER, pntr_app_key_down(app, PNTR_APP_KEY_ENTER) || pntr_app_key_down(app, PNTR_APP_KEY_KP_ENTER));
        nk_input_key(ctx, NK_KEY_TAB, pntr_app_key_down(app, PNTR_APP_KEY_TAB));
        nk_input_key(ctx, NK_KEY_BACKSPACE, pntr_app_key_down(app, PNTR_APP_KEY_BACKSPACE));
        nk_input_key(ctx, NK_KEY_COPY, control && pntr_app_key_down(app, PNTR_APP_KEY_C));
        nk_input_key(ctx, NK_KEY_CUT, control && pntr_app_key_down(app, PNTR_APP_KEY_X));
        nk_input_key(ctx, NK_KEY_PASTE, control && pntr_app_key_down(app, PNTR_APP_KEY_V));
        nk_input_key(ctx, NK_KEY_UP, pntr_app_key_down(app, PNTR_APP_KEY_UP));
        nk_input_key(ctx, NK_KEY_DOWN, pntr_app_key_down(app, PNTR_APP_KEY_DOWN));
        // Ctrl turns Left and Right into word movement, and Page Up and Page Down into
        // jumps to the start and end. Nuklear acts on every key that is down, so the
        // plain keys are held back while Ctrl is, or both actions would happen.
        nk_input_key(ctx, NK_KEY_LEFT, !control && pntr_app_key_down(app, PNTR_APP_KEY_LEFT));
        nk_input_key(ctx, NK_KEY_RIGHT, !control && pntr_app_key_down(app, PNTR_APP_KEY_RIGHT));
        nk_input_key(ctx, NK_KEY_TEXT_INSERT_MODE, pntr_app_key_down(app, PNTR_APP_KEY_INSERT));
        nk_input_key(ctx, NK_KEY_TEXT_RESET_MODE, pntr_app_key_down(app, PNTR_APP_KEY_ESCAPE));
        nk_input_key(ctx, NK_KEY_TEXT_LINE_START, !control && pntr_app_key_down(app, PNTR_APP_KEY_HOME));
        nk_input_key(ctx, NK_KEY_TEXT_LINE_END, !control && pntr_app_key_down(app, PNTR_APP_KEY_END));
        nk_input_key(ctx, NK_KEY_TEXT_START, control && pntr_app_key_down(app, PNTR_APP_KEY_HOME));
        nk_input_key(ctx, NK_KEY_TEXT_END, control && pntr_app_key_down(app, PNTR_APP_KEY_END));
        nk_input_key(ctx, NK_KEY_TEXT_UNDO, control && !shift && pntr_app_key_down(app, PNTR_APP_KEY_Z));
        nk_input_key(ctx, NK_KEY_TEXT_REDO, control && (pntr_app_key_down(app, PNTR_APP_KEY_Y) || (shift && pntr_app_key_down(app, PNTR_APP_KEY_Z))));
        nk_input_key(ctx, NK_KEY_TEXT_SELECT_ALL, control && pntr_app_key_down(app, PNTR_APP_KEY_A));
        nk_input_key(ctx, NK_KEY_TEXT_WORD_LEFT, control && pntr_app_key_down(app, PNTR_APP_KEY_LEFT));
        nk_input_key(ctx, NK_KEY_TEXT_WORD_RIGHT, control && pntr_app_key_down(app, PNTR_APP_KEY_RIGHT));
        nk_input_key(ctx, NK_KEY_SCROLL_START, control && pntr_app_key_down(app, PNTR_APP_KEY_PAGE_UP));
        nk_input_key(ctx, NK_KEY_SCROLL_END, control && pntr_app_key_down(app, PNTR_APP_KEY_PAGE_DOWN));
        nk_input_key(ctx, NK_KEY_SCROLL_DOWN, !control && pntr_app_key_down(app, PNTR_APP_KEY_PAGE_DOWN));
        nk_input_key(ctx, NK_KEY_SCROLL_UP, !control && pntr_app_key_down(app, PNTR_APP_KEY_PAGE_UP));

        nk_input_key(ctx, NK_KEY_F1, pntr_app_key_down(app, PNTR_APP_KEY_F1));
        nk_input_key(ctx, NK_KEY_F2, pntr_app_key_down(app, PNTR_APP_KEY_F2));
        nk_input_key(ctx, NK_KEY_F3, pntr_app_key_down(app, PNTR_APP_KEY_F3));
        nk_input_key(ctx, NK_KEY_F4, pntr_app_key_down(app, PNTR_APP_KEY_F4));
        nk_input_key(ctx, NK_KEY_F5, pntr_app_key_down(app, PNTR_APP_KEY_F5));
        nk_input_key(ctx, NK_KEY_F6, pntr_app_key_down(app, PNTR_APP_KEY_F6));
        nk_input_key(ctx, NK_KEY_F7, pntr_app_key_down(app, PNTR_APP_KEY_F7));
        nk_input_key(ctx, NK_KEY_F8, pntr_app_key_down(app, PNTR_APP_KEY_F8));
        nk_input_key(ctx, NK_KEY_F9, pntr_app_key_down(app, PNTR_APP_KEY_F9));
        nk_input_key(ctx, NK_KEY_F10, pntr_app_key_down(app, PNTR_APP_KEY_F10));
        nk_input_key(ctx, NK_KEY_F11, pntr_app_key_down(app, PNTR_APP_KEY_F11));
        nk_input_key(ctx, NK_KEY_F12, pntr_app_key_down(app, PNTR_APP_KEY_F12));

        if (pntr_app_key_pressed(app, PNTR_APP_KEY_CAPS_LOCK)) {
            state->capsLock = !state->capsLock;
        }

        // Keyboard text input. Translation is layout-aware when
        // PNTR_NUKLEAR_KEY_CHAR is overridden; otherwise falls back to US QWERTY.
        // Caps Lock flips the shift it is given for the letters.
        if (!control) {
            for (int k = PNTR_APP_KEY_FIRST; k < PNTR_APP_KEY_LAST; k++) {
                if (pntr_app_key_pressed(app, (pntr_app_key)k)) {
                    nk_rune c = (nk_rune)PNTR_NUKLEAR_KEY_CHAR(app, (pntr_app_key)k, _pntr_nuklear_key_shift(state, (pntr_app_key)k, shift));
                    if (c != 0) {
                        nk_input_unicode(ctx, c);
                    }
                }
            }
        }

        // Key repeat. pntr_app drops the platform's own key repeats, so the last key
        // pressed that repeats is pressed again once it has been held down for
        // PNTR_NUKLEAR_KEY_REPEAT_DELAY seconds, then every PNTR_NUKLEAR_KEY_REPEAT_RATE.
        {
            int pressed = 0;
            for (int k = PNTR_APP_KEY_FIRST; k < PNTR_APP_KEY_LAST; k++) {
                if (pntr_app_key_pressed(app, (pntr_app_key)k) && _pntr_nuklear_key_repeats(app, (pntr_app_key)k, _pntr_nuklear_key_shift(state, (pntr_app_key)k, shift))) {
                    pressed = k;
                }
            }

            bool repeat = false;
            if (pressed != 0) {
                state->repeatKey = pressed;
                state->repeatTime = 0.0f;
            }
            else if (state->repeatKey != 0 && pntr_app_key_down(app, (pntr_app_key)state->repeatKey)) {
                state->repeatTime += pntr_app_delta_time(app);
                if (state->repeatTime >= PNTR_NUKLEAR_KEY_REPEAT_DELAY) {
                    repeat = true;
                    state->repeatTime -= PNTR_NUKLEAR_KEY_REPEAT_RATE;

                    // Only one repeat fits in a frame, so drop any left over from a long one.
                    if (state->repeatTime > PNTR_NUKLEAR_KEY_REPEAT_DELAY) {
                        state->repeatTime = PNTR_NUKLEAR_KEY_REPEAT_DELAY;
                    }
                }
            }
            else {
                state->repeatKey = 0;
            }

            if (repeat) {
                switch ((pntr_app_key)state->repeatKey) {
                    case PNTR_APP_KEY_BACKSPACE: _pntr_nuklear_key_repeat(ctx, NK_KEY_BACKSPACE); break;
                    case PNTR_APP_KEY_DELETE: _pntr_nuklear_key_repeat(ctx, NK_KEY_DEL); break;
                    case PNTR_APP_KEY_ENTER:
                    case PNTR_APP_KEY_KP_ENTER: _pntr_nuklear_key_repeat(ctx, NK_KEY_ENTER); break;
                    case PNTR_APP_KEY_UP: _pntr_nuklear_key_repeat(ctx, NK_KEY_UP); break;
                    case PNTR_APP_KEY_DOWN: _pntr_nuklear_key_repeat(ctx, NK_KEY_DOWN); break;
                    case PNTR_APP_KEY_LEFT:
                        // Only the one of these that Ctrl picked is down.
                        _pntr_nuklear_key_repeat(ctx, NK_KEY_LEFT);
                        _pntr_nuklear_key_repeat(ctx, NK_KEY_TEXT_WORD_LEFT);
                        break;
                    case PNTR_APP_KEY_RIGHT:
                        _pntr_nuklear_key_repeat(ctx, NK_KEY_RIGHT);
                        _pntr_nuklear_key_repeat(ctx, NK_KEY_TEXT_WORD_RIGHT);
                        break;
                    default:
                        if (!control) {
                            nk_rune c = (nk_rune)PNTR_NUKLEAR_KEY_CHAR(app, (pntr_app_key)state->repeatKey, _pntr_nuklear_key_shift(state, (pntr_app_key)state->repeatKey, shift));
                            if (c != 0) {
                                nk_input_unicode(ctx, c);
                            }
                        }
                        break;
                }
            }
        }

        // Hide the mouse while Nuklear grabs it to drag a property, and show it again after.
        // nk_input_end() in pntr_draw_nuklear() clears grab and ungrab before this runs, so
        // this follows grabbed, which lasts for the whole drag.
        bool grabbed = ctx->input.mouse.grabbed != 0;
        if (grabbed != state->mouseHidden) {
            float x = pntr_app_mouse_x(app);
            float y = pntr_app_mouse_y(app);
            pntr_app_show_mouse(app, !grabbed);
            state->mouseHidden = grabbed;

            // Hiding it may move it, as raylib centers it, which is not part of the drag.
            state->mouseX += pntr_app_mouse_x(app) - x;
            state->mouseY += pntr_app_mouse_y(app) - y;
        }

        // Mouse, brought back into Nuklear's unscaled coordinates.
        float scale = pntr_nuklear_get_scale(ctx);
        int mouseX;
        int mouseY;
        if (grabbed) {
            // pntr_app can't move the mouse back to where the drag started, so Nuklear's mouse
            // stays there instead, and moves by how far the app's mouse has since the last
            // update. What is lost to rounding carries over to the next one.
            int dx = (int)((pntr_app_mouse_x(app) - state->mouseX) / scale);
            int dy = (int)((pntr_app_mouse_y(app) - state->mouseY) / scale);
            state->mouseX += (float)dx * scale;
            state->mouseY += (float)dy * scale;
            mouseX = (int)ctx->input.mouse.prev.x;
            mouseY = (int)ctx->input.mouse.prev.y;
            nk_input_motion(ctx, mouseX + dx, mouseY + dy);
            ctx->input.mouse.pos = ctx->input.mouse.prev;
        }
        else {
            mouseX = (int)((float)pntr_app_mouse_x(app) / scale);
            mouseY = (int)((float)pntr_app_mouse_y(app) / scale);
            nk_input_motion(ctx, mouseX, mouseY);
            state->mouseX = pntr_app_mouse_x(app);
            state->mouseY = pntr_app_mouse_y(app);
        }

        // Shift turns the vertical wheel into horizontal scrolling, as most applications do.
        // Nuklear scrolls right on a negative x, so the wheel going down scrolls right.
        int wheelX = pntr_app_mouse_wheel_x(app);
        int wheelY = pntr_app_mouse_wheel(app);
        if (shift) {
            wheelX += wheelY;
            wheelY = 0;
        }
        nk_input_scroll(ctx, nk_vec2((float)wheelX, (float)wheelY));

        nk_input_button(ctx, NK_BUTTON_LEFT, mouseX, mouseY, pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        nk_input_button(ctx, NK_BUTTON_MIDDLE, mouseX, mouseY, pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_MIDDLE));
        nk_input_button(ctx, NK_BUTTON_RIGHT, mouseX, mouseY, pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        nk_input_button(ctx, NK_BUTTON_X1, mouseX, mouseY, pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_X1));
        nk_input_button(ctx, NK_BUTTON_X2, mouseX, mouseY, pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_X2));

        // Double Click, when a second left click comes soon enough after the first, and
        // close enough to it. Each context keeps its own, so clicks in one don't carry over.
        {
            state->doubleClickTime += pntr_app_delta_time(app);
            if (pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
                int dx = mouseX - state->doubleClickX;
                int dy = mouseY - state->doubleClickY;
                if (state->doubleClickTime < PNTR_NUKLEAR_DOUBLE_CLICK_TIME &&
                    dx * dx + dy * dy <= PNTR_NUKLEAR_DOUBLE_CLICK_DISTANCE * PNTR_NUKLEAR_DOUBLE_CLICK_DISTANCE) {
                    nk_input_button(ctx, NK_BUTTON_DOUBLE, mouseX, mouseY, nk_true);
                    state->doubleClickTime = 1.0f;
                } else {
                    state->doubleClickTime = 0.0f;
                    state->doubleClickX = mouseX;
                    state->doubleClickY = mouseY;
                }
            }
            if (!pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
                nk_input_button(ctx, NK_BUTTON_DOUBLE, mouseX, mouseY, nk_false);
            }
        }
    #endif
}

/**
 * Maximum number of vertices for polygon and polyline commands.
 * Define before including pntr_nuklear.h to raise the limit, e.g.:
 *   #define PNTR_NUKLEAR_MAX_POLYGON_POINTS 128
 * Debug builds will assert when a polygon exceeds this limit.
 */
#ifndef PNTR_NUKLEAR_MAX_POLYGON_POINTS
#define PNTR_NUKLEAR_MAX_POLYGON_POINTS 64
#endif

/**
 * Draw a filled polygon using Nuklear values.
 *
 * @see nk_rawfb_fill_polygon()
 * @see https://github.com/Immediate-Mode-UI/Nuklear/blob/master/demo/rawfb/nuklear_rawfb.h
 */
PNTR_NUKLEAR_API void pntr_nuklear_draw_polygon_fill(pntr_image* dst, const struct nk_vec2i *pnts, int count, pntr_color col) {
    if (count == 0) return;
    NK_ASSERT(count <= PNTR_NUKLEAR_MAX_POLYGON_POINTS);
    if (count > PNTR_NUKLEAR_MAX_POLYGON_POINTS)
        count = PNTR_NUKLEAR_MAX_POLYGON_POINTS;
    pntr_vector points[PNTR_NUKLEAR_MAX_POLYGON_POINTS];
    for (int i = 0; i < count; i++) {
        points[i].x = pnts[i].x;
        points[i].y = pnts[i].y;
    }
    pntr_draw_polygon_fill(dst, points, count, col);
}

/**
 * Apply a Nuklear scissor to the image, restricted to the clip the caller had set.
 *
 * pntr_image_set_clip() only intersects against the image bounds, so handing it a
 * Nuklear scissor on its own would throw away whatever clip the caller had in place
 * and let the GUI paint outside of it. Intersecting here keeps the caller's viewport
 * authoritative. nk_panel_end() pushes nk_null_rect as its "no clipping" signal,
 * which intersects down to exactly the caller's clip.
 *
 * @param dst The image to set the clip region of.
 * @param clip The caller's clip region, as captured by pntr_draw_nuklear().
 * @param x The scissor's X coordinate.
 * @param y The scissor's Y coordinate.
 * @param width The scissor's width.
 * @param height The scissor's height.
 * @see pntr_image_set_clip()
 *
 * @internal
 */
static void _pntr_nuklear_set_clip(pntr_image* dst, pntr_rectangle clip, int x, int y, int width, int height) {
    // Nuklear scissors are built from a short and an unsigned short, and the caller's
    // clip is already bounded by the image, so neither edge can overflow an int.
    int left = (x > clip.x) ? x : clip.x;
    int top = (y > clip.y) ? y : clip.y;
    int right = (x + width < clip.x + clip.width) ? x + width : clip.x + clip.width;
    int bottom = (y + height < clip.y + clip.height) ? y + height : clip.y + clip.height;

    if (right <= left || bottom <= top) {
        // The scissor misses the caller's clip entirely. pntr_image_set_clip()
        // ignores an empty rectangle, so clip to nothing directly.
        dst->clip.x = clip.x;
        dst->clip.y = clip.y;
        dst->clip.width = 0;
        dst->clip.height = 0;
        return;
    }

    pntr_image_set_clip(dst, left, top, right - left, bottom - top);
}

/**
 * Scale a Nuklear coordinate to the destination image, rounding down.
 *
 * Sizes are found as the distance between two scaled edges, rather than scaled on
 * their own, so that neighbouring widgets meet without gaps or overlaps.
 *
 * @internal
 */
static int _pntr_nuklear_scale(float scale, int value) {
    float scaled = (float)value * scale;
    int truncated = (int)scaled;
    return (scaled < (float)truncated) ? truncated - 1 : truncated;
}

/**
 * Scale a Nuklear line thickness, keeping visible lines at least a pixel thick.
 *
 * @internal
 */
static int _pntr_nuklear_scale_thickness(float scale, float thickness) {
    int scaled = (int)(thickness * scale);
    return (scaled < 1 && thickness >= 1.0f) ? 1 : scaled;
}

PNTR_NUKLEAR_API void pntr_draw_nuklear(pntr_image* dst, struct nk_context* ctx) {
    if (dst == NULL || ctx == NULL) {
        return;
    }

    // Everything Nuklear emits is in unscaled coordinates.
    float scale = pntr_nuklear_get_scale(ctx);
    #define PNTR_NUKLEAR_S(value) _pntr_nuklear_scale(scale, (int)(value))
    #define PNTR_NUKLEAR_SIZE(pos, size) (PNTR_NUKLEAR_S((int)(pos) + (int)(size)) - PNTR_NUKLEAR_S(pos))
    #define PNTR_NUKLEAR_THICK(thickness) _pntr_nuklear_scale_thickness(scale, (float)(thickness))

    // Finish processing events as we'll now draw the context.
    nk_input_end(ctx);

    // Nuklear emits scissor commands as it walks its windows, and leaves the last
    // one in place. Remember the caller's clip region so it can be handed back
    // once every command has been drawn.
    pntr_rectangle clip = pntr_image_get_clip(dst);

    // Iterate through each drawing command.
    const struct nk_command *cmd;

    nk_foreach(cmd, ctx) {
        switch (cmd->type) {
            case NK_COMMAND_NOP: {
                break;
            }

            case NK_COMMAND_SCISSOR: {
                const struct nk_command_scissor *s =(const struct nk_command_scissor*)cmd;
                _pntr_nuklear_set_clip(dst, clip, PNTR_NUKLEAR_S(s->x), PNTR_NUKLEAR_S(s->y), PNTR_NUKLEAR_SIZE(s->x, s->w), PNTR_NUKLEAR_SIZE(s->y, s->h));
            } break;

            case NK_COMMAND_LINE: {
                const struct nk_command_line *l = (const struct nk_command_line *)cmd;
                pntr_draw_line_thick(dst,
                    PNTR_NUKLEAR_S(l->begin.x), PNTR_NUKLEAR_S(l->begin.y),
                    PNTR_NUKLEAR_S(l->end.x), PNTR_NUKLEAR_S(l->end.y),
                    PNTR_NUKLEAR_THICK(l->line_thickness),
                    pntr_nk_color_to_color(l->color)
                );
            } break;

            case NK_COMMAND_CURVE: {
                const struct nk_command_curve *q = (const struct nk_command_curve *)cmd;
                #ifndef PNTR_NUKLEAR_CURVE_SEGMENTS
                    #define PNTR_NUKLEAR_CURVE_SEGMENTS 22
                #endif
                pntr_draw_line_curve_thick(dst,
                    PNTR_CLITERAL(pntr_vector) { PNTR_NUKLEAR_S(q->begin.x), PNTR_NUKLEAR_S(q->begin.y) },
                    PNTR_CLITERAL(pntr_vector) { PNTR_NUKLEAR_S(q->ctrl[0].x), PNTR_NUKLEAR_S(q->ctrl[0].y) },
                    PNTR_CLITERAL(pntr_vector) { PNTR_NUKLEAR_S(q->ctrl[1].x), PNTR_NUKLEAR_S(q->ctrl[1].y) },
                    PNTR_CLITERAL(pntr_vector) { PNTR_NUKLEAR_S(q->end.x), PNTR_NUKLEAR_S(q->end.y) },
                    PNTR_NUKLEAR_CURVE_SEGMENTS,
                    PNTR_NUKLEAR_THICK(q->line_thickness),
                    pntr_nk_color_to_color(q->color)
                );
            } break;

            case NK_COMMAND_RECT: {
                const struct nk_command_rect *r = (const struct nk_command_rect *)cmd;
                pntr_color color = pntr_nk_color_to_color(r->color);
                int rounding = PNTR_NUKLEAR_S(r->rounding);
                pntr_draw_rectangle_thick_rounded(dst,
                    PNTR_NUKLEAR_S(r->x), PNTR_NUKLEAR_S(r->y),
                    PNTR_NUKLEAR_SIZE(r->x, r->w), PNTR_NUKLEAR_SIZE(r->y, r->h),
                    rounding, rounding, rounding, rounding,
                    PNTR_NUKLEAR_THICK(r->line_thickness),
                    color
                );
            } break;

            case NK_COMMAND_RECT_FILLED: {
                const struct nk_command_rect_filled *r = (const struct nk_command_rect_filled *)cmd;
                pntr_draw_rectangle_rounded_fill(dst,
                    PNTR_NUKLEAR_S(r->x), PNTR_NUKLEAR_S(r->y),
                    PNTR_NUKLEAR_SIZE(r->x, r->w), PNTR_NUKLEAR_SIZE(r->y, r->h),
                    PNTR_NUKLEAR_S(r->rounding),
                    pntr_nk_color_to_color(r->color));
            } break;

            case NK_COMMAND_RECT_MULTI_COLOR: {
                const struct nk_command_rect_multi_color* rectangle = (const struct nk_command_rect_multi_color *)cmd;
                pntr_draw_rectangle_gradient_rec(dst,
                    PNTR_CLITERAL(pntr_rectangle) {
                        PNTR_NUKLEAR_S(rectangle->x), PNTR_NUKLEAR_S(rectangle->y),
                        PNTR_NUKLEAR_SIZE(rectangle->x, rectangle->w), PNTR_NUKLEAR_SIZE(rectangle->y, rectangle->h)
                    },
                    pntr_nk_color_to_color(rectangle->left),
                    pntr_nk_color_to_color(rectangle->top),
                    pntr_nk_color_to_color(rectangle->bottom),
                    pntr_nk_color_to_color(rectangle->right)
                );
            } break;

            case NK_COMMAND_CIRCLE: {
                const struct nk_command_circle *c = (const struct nk_command_circle *)cmd;
                pntr_color color = pntr_nk_color_to_color(c->color);
                int x = PNTR_NUKLEAR_S(c->x);
                int y = PNTR_NUKLEAR_S(c->y);
                int w = PNTR_NUKLEAR_SIZE(c->x, c->w);
                int h = PNTR_NUKLEAR_SIZE(c->y, c->h);
                int thickness = PNTR_NUKLEAR_THICK(c->line_thickness);
                if (w <= 0 || h <= 0 || thickness < 1) {
                    break;
                }

                // pntr's outline spans 2 * radius + thickness pixels, reaching thickness / 2
                // before the radius, so this keeps it inside of the scaled bounds.
                int rx = (w > thickness) ? (w - thickness) / 2 : 0;
                int ry = (h > thickness) ? (h - thickness) / 2 : 0;
                int cx = x + thickness / 2 + rx;
                int cy = y + thickness / 2 + ry;
                if (rx == ry) {
                    pntr_draw_circle_thick(dst, cx, cy, rx, thickness, color);
                }
                else {
                    pntr_draw_ellipse_thick(dst, cx, cy, rx, ry, thickness, color);
                }
            } break;

            case NK_COMMAND_CIRCLE_FILLED: {
                const struct nk_command_circle_filled *c = (const struct nk_command_circle_filled *)cmd;
                pntr_color color = pntr_nk_color_to_color(c->color);
                int x = PNTR_NUKLEAR_S(c->x);
                int y = PNTR_NUKLEAR_S(c->y);
                int w = PNTR_NUKLEAR_SIZE(c->x, c->w);
                int h = PNTR_NUKLEAR_SIZE(c->y, c->h);
                if (w <= 0 || h <= 0) {
                    break;
                }

                // pntr spans 2 * radius + 1 pixels. Odd sizes fit the scaled bounds exactly, and
                // even sizes round up, spilling 1px past the right and bottom, so that small
                // shapes like the selected radio's 2x2 dot do not shrink to a single pixel.
                int rx = w / 2;
                int ry = h / 2;
                if (rx == ry) {
                    pntr_draw_circle_fill(dst, x + rx, y + ry, rx, color);
                }
                else {
                    pntr_draw_ellipse_fill(dst, x + rx, y + ry, rx, ry, color);
                }
            } break;

            case NK_COMMAND_ARC: {
                const struct nk_command_arc *a = (const struct nk_command_arc*)cmd;
                float startAngle = a->a[0] * 180.0f / PNTR_PI;
                float endAngle = a->a[1] * 180.0f / PNTR_PI;
                int r = PNTR_NUKLEAR_S(a->r);
                pntr_draw_arc_thick(dst, PNTR_NUKLEAR_S(a->cx), PNTR_NUKLEAR_S(a->cy), (float)r, startAngle, endAngle, 0, PNTR_NUKLEAR_THICK(a->line_thickness), pntr_nk_color_to_color(a->color));
            } break;

            case NK_COMMAND_ARC_FILLED: {
                const struct nk_command_arc_filled *a = (const struct nk_command_arc_filled*)cmd;
                float startAngle = a->a[0] * 180.0f / PNTR_PI;
                float endAngle = a->a[1] * 180.0f / PNTR_PI;
                int r = PNTR_NUKLEAR_S(a->r);
                pntr_draw_arc_fill(dst, PNTR_NUKLEAR_S(a->cx), PNTR_NUKLEAR_S(a->cy), (float)r, startAngle, endAngle, 0, pntr_nk_color_to_color(a->color));
            } break;

            case NK_COMMAND_TRIANGLE: {
                const struct nk_command_triangle *t = (const struct nk_command_triangle*)cmd;
                pntr_color color = pntr_nk_color_to_color(t->color);
                pntr_draw_triangle_thick(dst,
                    PNTR_NUKLEAR_S(t->b.x), PNTR_NUKLEAR_S(t->b.y),
                    PNTR_NUKLEAR_S(t->a.x), PNTR_NUKLEAR_S(t->a.y),
                    PNTR_NUKLEAR_S(t->c.x), PNTR_NUKLEAR_S(t->c.y),
                    PNTR_NUKLEAR_THICK(t->line_thickness), color);
            } break;

            case NK_COMMAND_TRIANGLE_FILLED: {
                const struct nk_command_triangle_filled *t = (const struct nk_command_triangle_filled*)cmd;
                pntr_color color = pntr_nk_color_to_color(t->color);
                pntr_draw_triangle_fill(dst,
                    PNTR_NUKLEAR_S(t->b.x), PNTR_NUKLEAR_S(t->b.y),
                    PNTR_NUKLEAR_S(t->a.x), PNTR_NUKLEAR_S(t->a.y),
                    PNTR_NUKLEAR_S(t->c.x), PNTR_NUKLEAR_S(t->c.y),
                    color);
            } break;

            case NK_COMMAND_POLYGON: {
                const struct nk_command_polygon *p = (const struct nk_command_polygon*)cmd;
                pntr_color color = pntr_nk_color_to_color(p->color);
                NK_ASSERT(p->point_count <= PNTR_NUKLEAR_MAX_POLYGON_POINTS);
                int count = (p->point_count < PNTR_NUKLEAR_MAX_POLYGON_POINTS) ? p->point_count : PNTR_NUKLEAR_MAX_POLYGON_POINTS;
                pntr_vector points[PNTR_NUKLEAR_MAX_POLYGON_POINTS];
                for (int i = 0; i < count; i++) {
                    points[i].x = PNTR_NUKLEAR_S(p->points[i].x);
                    points[i].y = PNTR_NUKLEAR_S(p->points[i].y);
                }
                pntr_draw_polygon_thick(dst, points, count, PNTR_NUKLEAR_THICK(p->line_thickness), color);
            } break;

            case NK_COMMAND_POLYGON_FILLED: {
                const struct nk_command_polygon_filled *p = (const struct nk_command_polygon_filled*)cmd;
                pntr_color color = pntr_nk_color_to_color(p->color);
                NK_ASSERT(p->point_count <= PNTR_NUKLEAR_MAX_POLYGON_POINTS);
                int count = (p->point_count < PNTR_NUKLEAR_MAX_POLYGON_POINTS) ? p->point_count : PNTR_NUKLEAR_MAX_POLYGON_POINTS;
                pntr_vector points[PNTR_NUKLEAR_MAX_POLYGON_POINTS];
                for (int i = 0; i < count; i++) {
                    points[i].x = PNTR_NUKLEAR_S(p->points[i].x);
                    points[i].y = PNTR_NUKLEAR_S(p->points[i].y);
                }
                pntr_draw_polygon_fill(dst, points, count, color);
            } break;

            case NK_COMMAND_POLYLINE: {
                const struct nk_command_polyline *p = (const struct nk_command_polyline *)cmd;
                pntr_color color = pntr_nk_color_to_color(p->color);
                NK_ASSERT(p->point_count <= PNTR_NUKLEAR_MAX_POLYGON_POINTS);
                int count = (p->point_count < PNTR_NUKLEAR_MAX_POLYGON_POINTS) ? p->point_count : PNTR_NUKLEAR_MAX_POLYGON_POINTS;
                pntr_vector points[PNTR_NUKLEAR_MAX_POLYGON_POINTS];
                for (int i = 0; i < count; i++) {
                    points[i].x = PNTR_NUKLEAR_S(p->points[i].x);
                    points[i].y = PNTR_NUKLEAR_S(p->points[i].y);
                }
                pntr_draw_polyline_thick(dst, points, count, PNTR_NUKLEAR_THICK(p->line_thickness), color);
            } break;

            case NK_COMMAND_TEXT: {
                const struct nk_command_text *text = (const struct nk_command_text*)cmd;
                int x = PNTR_NUKLEAR_S(text->x);
                int y = PNTR_NUKLEAR_S(text->y);
                // Don't draw the text background by default.
                #ifdef PNTR_NUKLEAR_DRAW_TEXT_BACKGROUND
                if (text->background.a > 0) {
                    pntr_draw_rectangle_fill(dst, x, y, PNTR_NUKLEAR_SIZE(text->x, text->w), PNTR_NUKLEAR_SIZE(text->y, text->h), pntr_nk_color_to_color(text->background));
                }
                #endif
                pntr_font* font = (pntr_font*)text->font->userdata.ptr;
                pntr_color color = pntr_nk_color_to_color(text->foreground);
                if (scale == 1.0f) {
                    pntr_draw_text(dst, font, (const char*)text->string, x, y, color);
                    break;
                }

                // pntr fonts are rasterized at a fixed size, so draw with a scaled copy
                // of the font, already tinted and cached on the context.
                pntr_font* scaledFont = _pntr_nuklear_scaled_font_get((_pntr_nuklear_context*)ctx, font, scale, color);
                if (scaledFont != NULL) {
                    pntr_draw_text(dst, scaledFont, (const char*)text->string, x, y, PNTR_WHITE);
                    break;
                }

                // Failing that, render the text once and scale the result.
                pntr_image* rendered = pntr_gen_image_text(font, (const char*)text->string, color, PNTR_BLANK);
                if (rendered != NULL) {
                    pntr_draw_image_scaled(dst, rendered, x, y, scale, scale, 0.0f, 0.0f, PNTR_FILTER_NEARESTNEIGHBOR, PNTR_WHITE);
                    pntr_unload_image(rendered);
                }
            } break;

            case NK_COMMAND_IMAGE: {
                const struct nk_command_image *i = (const struct nk_command_image *)cmd;
                if (i == NULL) {
                    break;
                }

                pntr_image* image = (pntr_image*)(i->img.handle.ptr);
                if (image == NULL) {
                    break;
                }

                pntr_color tint = pntr_nk_color_to_color(i->col);
                pntr_rectangle srcRect = {
                    .x = i->img.region[0],
                    .y = i->img.region[1],
                    .width = i->img.region[2],
                    .height = i->img.region[3]
                };

                // nk_image_ptr(), nk_image_handle() and nk_image_id() all zero the
                // region, so fall back to the whole source image when it is
                // degenerate. Without this the region would scale by zero.
                if (srcRect.width <= 0) {
                    srcRect.x = 0;
                    srcRect.width = image->width;
                }
                if (srcRect.height <= 0) {
                    srcRect.y = 0;
                    srcRect.height = image->height;
                }

                pntr_rectangle dstRect = {
                    .x = PNTR_NUKLEAR_S(i->x),
                    .y = PNTR_NUKLEAR_S(i->y),
                    .width = PNTR_NUKLEAR_SIZE(i->x, i->w),
                    .height = PNTR_NUKLEAR_SIZE(i->y, i->h)
                };

                // There is nothing to resample at a 1:1 scale. Scaling down averages the
                // pixels, as blending only the nearest ones would skip the rest.
                pntr_filter filter = PNTR_FILTER_BILINEAR;
                if (dstRect.width == srcRect.width && dstRect.height == srcRect.height) {
                    filter = PNTR_FILTER_NEARESTNEIGHBOR;
                }
                else if (dstRect.width <= srcRect.width && dstRect.height <= srcRect.height) {
                    filter = PNTR_FILTER_BOX;
                }

                pntr_draw_image_dest_rec(dst, image, srcRect, dstRect, filter, tint);
            } break;

            case NK_COMMAND_CUSTOM: {
                const struct nk_command_custom *custom = (const struct nk_command_custom *)cmd;
                if (custom->callback == NULL) {
                    break;
                }
                custom->callback(dst,
                    (short)PNTR_NUKLEAR_S(custom->x), (short)PNTR_NUKLEAR_S(custom->y),
                    (unsigned short)PNTR_NUKLEAR_SIZE(custom->x, custom->w), (unsigned short)PNTR_NUKLEAR_SIZE(custom->y, custom->h),
                    custom->callback_data);
            } break;

            default: break;
        }
    }

    #undef PNTR_NUKLEAR_S
    #undef PNTR_NUKLEAR_SIZE
    #undef PNTR_NUKLEAR_THICK

    // Give the caller their clip region back.
    pntr_image_set_clip_rec(dst, clip);

    nk_clear(ctx);

    // Let Nuklear know that it may now process events.
    nk_input_begin(ctx);
}

PNTR_NUKLEAR_API void pntr_nuklear_set_scale(struct nk_context* ctx, float scale) {
    // Also rejects NaN, which compares false against everything.
    if (ctx == NULL || !(scale > 0.0f)) {
        return;
    }
    _pntr_nuklear_context* state = (_pntr_nuklear_context*)ctx;
    if (state->scale != scale) {
        // The cached fonts were scaled for the old scale.
        _pntr_nuklear_clear_scaled_fonts(state);
    }
    state->scale = scale;
}

PNTR_NUKLEAR_API float pntr_nuklear_get_scale(struct nk_context* ctx) {
    if (ctx == NULL) {
        return 1.0f;
    }
    return ((_pntr_nuklear_context*)ctx)->scale;
}

PNTR_NUKLEAR_API struct nk_rect pntr_rectangle_to_nk_rect(pntr_rectangle rectangle) {
    return nk_rect(
        (float)rectangle.x,
        (float)rectangle.y,
        (float)rectangle.width,
        (float)rectangle.height
    );
}

PNTR_NUKLEAR_API pntr_color pntr_nk_color_to_color(struct nk_color color) {
    return pntr_new_color(color.r, color.g, color.b, color.a);
}

PNTR_NUKLEAR_API struct nk_color pntr_color_to_nk_color(pntr_color color) {
    return nk_rgba(
        pntr_color_r(color),
        pntr_color_g(color),
        pntr_color_b(color),
        pntr_color_a(color)
    );
}

PNTR_NUKLEAR_API pntr_color pntr_nk_colorf_to_color(struct nk_colorf color) {
    return pntr_nk_color_to_color(nk_rgba_f(color.r, color.g, color.b, color.a));
}

PNTR_NUKLEAR_API struct nk_colorf pntr_color_to_nk_colorf(pntr_color color) {
    return nk_color_cf(pntr_color_to_nk_color(color));
}

PNTR_NUKLEAR_API pntr_vector pntr_nk_vec2i_to_vector(struct nk_vec2i vector) {
    return PNTR_CLITERAL(pntr_vector) {
        vector.x,
        vector.y
    };
}

PNTR_NUKLEAR_API struct nk_image pntr_image_nk(pntr_image* image) {
	struct nk_image out;

    if (image != NULL) {
        out.handle.ptr = (void*)image;
        out.w = (nk_ushort)image->width;
        out.h = (nk_ushort)image->height;
        out.region[0] = 0;
        out.region[1] = 0;
        out.region[2] = out.w;
        out.region[3] = out.h;
    }
    else {
        nk_zero(&out, sizeof(struct nk_image));
    }

    return out;
}

#ifdef __cplusplus
}
#endif

#endif  // PNTR_NUKLEAR_IMPLEMENTATION_ONCE
#endif  // PNTR_NUKLEAR_IMPLEMENTATION
