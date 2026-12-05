#include <stdio.h>

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_MATH

#define PNTR_APP_IMPLEMENTATION
#include "pntr_app.h"

#define PNTR_NUKLEAR_IMPLEMENTATION
#include "pntr_nuklear.h"

// Desktop builds get the absolute path from examples/CMakeLists.txt so they run
// from any directory. Everywhere else, resources sit next to the executable.
#ifndef RESOURCES_PATH
#define RESOURCES_PATH "resources/"
#endif

typedef struct AppData {
    struct nk_context* ctx;
    pntr_font* font;
    pntr_image* image;
} AppData;

bool Init(pntr_app* application) {
    // pntr_app never frees userData, and only calls Close() when Init() succeeds,
    // so the AppData is created here and released on failure or in Close().
    AppData* app = (AppData*)pntr_load_memory(sizeof(AppData));
    if (app == NULL) {
        return false;
    }
    *app = (AppData){0};
    pntr_app_set_userdata(application, app);

    app->font = pntr_load_font_default();
    app->ctx = pntr_load_nuklear(app->font);
    app->image = pntr_load_image(RESOURCES_PATH "test-image.png");
    if (app->ctx == NULL || app->image == NULL) {
        if (app->image == NULL) {
            pntr_app_log(PNTR_APP_LOG_ERROR, "Failed to load " RESOURCES_PATH "test-image.png");
        }
        pntr_unload_image(app->image);
        pntr_unload_nuklear(app->ctx);
        pntr_unload_font(app->font);
        pntr_app_set_userdata(application, NULL);
        pntr_unload_memory(app);
        return false;
    }

    return true;
}

bool Update(pntr_app* application, pntr_image* screen) {
    AppData* app = (AppData*)pntr_app_userdata(application);

    struct nk_context* ctx = app->ctx;
    pntr_nuklear_update(ctx, application);

    if (app->image == NULL) {
        return false;
    }

    // GUI
    if (nk_begin(ctx, "Demo", nk_rect(20, 20, 370, 300),
        NK_WINDOW_BORDER|NK_WINDOW_MOVABLE|NK_WINDOW_SCALABLE|
        NK_WINDOW_MINIMIZABLE|NK_WINDOW_TITLE))
    {
        // Setup the layout: the same image twice, side by side.
        nk_layout_row_static(ctx, app->image->height, app->image->width, 2);

        // Draw the image using pntr_nuklear's helper, which fills in the image
        // region from the image's dimensions.
        nk_image(ctx, pntr_image_nk(app->image));

        // Draw it again using Nuklear's own nk_image_ptr(), which leaves the
        // image region zeroed. Both must render identically.
        nk_image(ctx, nk_image_ptr(app->image));
    }
    nk_end(ctx);

    // Render
    pntr_clear_background(screen, PNTR_DARKGRAY);
    pntr_draw_nuklear(screen, app->ctx);

    return true;
}

void Close(pntr_app* application) {
    AppData* app = (AppData*)pntr_app_userdata(application);
    if (app == NULL) {
        return;
    }

    pntr_unload_image(app->image);
    pntr_unload_nuklear(app->ctx);
    pntr_unload_font(app->font);
    pntr_unload_memory(app);
}

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    return (pntr_app) {
        .width = 640,
        .height = 480,
        .title = "pntr_nuklear: Image Example",
        .init = Init,
        .update = Update,
        .close = Close,
        .fps = 60,
    };
}
