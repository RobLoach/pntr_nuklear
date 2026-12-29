/**
 * Runs the gui procedure of a Tcl script every frame, through pntr_app's TCL platform, so that
 * the script can click on what pntr_nuklear_tcl.h builds. See pntr_nuklear_test_tcl.tcl.
 */
#include <stdio.h>
#include <stdbool.h>

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_MATH
#define PNTR_APP_IMPLEMENTATION
#define PNTR_APP_TCL
// pntr_app is a dependency, so its warnings are not this test's to fail on.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wconversion"
    #pragma GCC diagnostic ignored "-Wfloat-conversion"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wunused-parameter"
    #pragma GCC diagnostic ignored "-Wpedantic"
#elif defined(_MSC_VER)
    #pragma warning(push, 0)
#endif
#include "pntr_app.h"
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif

#define PNTR_NUKLEAR_TCL_EDIT_SIZE 8
#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"
#include "pntr_nuklear_tcl.h"

static pntr_font* font;
static struct nk_context* ctx;

static bool Init(pntr_app* app) {
    font = pntr_load_font_default();
    ctx = pntr_load_nuklear(font);
    return ctx != NULL &&
        !pntr_nuklear_tcl_add_commands(NULL, pntr_app_tcl(app)) &&
        !pntr_nuklear_tcl_add_commands(ctx, NULL) &&
        pntr_nuklear_tcl_add_commands(ctx, pntr_app_tcl(app));
}

static bool Update(pntr_app* app, pntr_image* screen) {
    const char* gui[] = {"gui"};
    pntr_nuklear_update(ctx, app);
    bool success = pntr_tcl_call(pntr_app_tcl(app), 1, gui);
    if (!success) {
        fprintf(stderr, "%s\n", pntr_tcl_error(pntr_app_tcl(app)));
    }
    pntr_clear_background(screen, PNTR_BLACK);
    pntr_draw_nuklear(screen, ctx);
    return success;
}

static void Close(pntr_app* app) {
    (void)app;
    pntr_unload_nuklear(ctx);
    pntr_unload_font(font);
}

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return (pntr_app) {
        .width = 300,
        .height = 200,
        .title = "pntr_nuklear_test_tcl",
        .init = Init,
        .update = Update,
        .close = Close,
        .fps = 60,
    };
}
