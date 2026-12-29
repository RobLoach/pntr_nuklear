#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_MATH

#define PNTR_APP_IMPLEMENTATION
#include "pntr_app.h"

#define PNTR_TCL_IMPLEMENTATION
#include "pntr_tcl.h"

#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

#define NK_TCL_IMPLEMENTATION
#include "nuklear_tcl.h"

// Desktop builds get the absolute path from examples/CMakeLists.txt so they run
// from any directory. Everywhere else, resources sit next to the executable.
#ifndef RESOURCES_PATH
#define RESOURCES_PATH "resources/"
#endif

typedef struct AppData {
    struct nk_context* ctx;
    pntr_font* font;
    pntr_tcl* tcl;
} AppData;

void Close(pntr_app* application) {
    AppData* app = (AppData*)pntr_app_userdata(application);
    if (app == NULL) {
        return;
    }

    pntr_unload_tcl(app->tcl);
    pntr_unload_nuklear(app->ctx);
    pntr_unload_font(app->font);
    pntr_unload_memory(app);
    pntr_app_set_userdata(application, NULL);
}

bool Init(pntr_app* application) {
    AppData* app = (AppData*)pntr_load_memory(sizeof(AppData));
    if (app == NULL) {
        return false;
    }
    *app = (AppData){0};
    pntr_app_set_userdata(application, app);

    app->font = pntr_load_font_default();
    app->ctx = pntr_load_nuklear(app->font);
    app->tcl = pntr_load_tcl(application->screen);
    if (app->tcl == NULL || !nk_tcl_add_commands(app->ctx, app->tcl->tcl)) {
        Close(application);
        return false;
    }

    // The script sets up its variables, and has an update procedure for each frame.
    if (!pntr_tcl_eval_file(app->tcl, RESOURCES_PATH "pntr_nuklear_tcl.tcl")) {
        pntr_app_log(PNTR_APP_LOG_ERROR, pntr_tcl_error(app->tcl));
        Close(application);
        return false;
    }

    return true;
}

bool Update(pntr_app* application, pntr_image* screen) {
    AppData* app = (AppData*)pntr_app_userdata(application);
    const char* update[] = {"update"};

    // The script draws on the screen, and builds the GUI to draw on top of it.
    app->tcl->image = screen;
    pntr_nuklear_update(app->ctx, application);
    if (!pntr_tcl_call(app->tcl, 1, update)) {
        pntr_app_log(PNTR_APP_LOG_ERROR, pntr_tcl_error(app->tcl));
        return false;
    }
    pntr_draw_nuklear(screen, app->ctx);

    return true;
}

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    return (pntr_app) {
        .width = 640,
        .height = 480,
        .title = "pntr_nuklear: Tcl",
        .init = Init,
        .update = Update,
        .close = Close,
        .fps = 60,
    };
}
