/**
 * Checks pntr_nuklear against pntr built with PNTR_ENABLE_UTF8, where pntr counts
 * text lengths in characters while Nuklear hands over lengths in bytes.
 */
#define PNTR_DISABLE_MATH
#define PNTR_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_UTF8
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

#include <stdio.h>

#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

int main(void) {
    pntr_font* font = pntr_load_font_default();
    PNTR_ASSERT(font);

    struct nk_context* ctx = pntr_load_nuklear(font);
    PNTR_ASSERT(ctx);

    // The first 3 bytes of "héllo" are "hé", since é takes up two bytes.
    {
        const struct nk_user_font* userFont = ctx->style.font;
        float width = userFont->width(userFont->userdata, userFont->height, "h\xC3\xA9llo", 3);
        PNTR_ASSERT(width == (float)pntr_measure_text_ex(font, "h\xC3\xA9", 0).x);
        PNTR_ASSERT(width < (float)pntr_measure_text_ex(font, "h\xC3\xA9l", 0).x);
    }

    pntr_unload_nuklear(ctx);
    pntr_unload_font(font);

    return 0;
}
