/**********************************************************************************************
*
*   pntr_nuklear_tcl - Build Nuklear windows with Tcl scripts, for pntr_nuklear.
*
*   Copyright 2026 Rob Loach (@RobLoach)
*
*   DEPENDENCIES:
*       pntr_nuklear https://github.com/robloach/pntr_nuklear
*       pntr_tcl https://github.com/robloach/pntr_tcl
*
*   USAGE:
*       Include it after pntr_nuklear.h. PNTR_NUKLEAR_IMPLEMENTATION adds its implementation too.
*       It includes pntr_tcl.h, unless that's already included, like by pntr_app's TCL platform.
*
*           pntr_tcl* tcl = pntr_load_tcl(screen);
*           pntr_nuklear_tcl_add_commands(ctx, tcl);
*
*       Nuklear builds its windows again every frame, so run the script between
*       pntr_nuklear_update() and pntr_draw_nuklear() each time:
*
*           nk window "Options" 20 20 240 200 {
*               nk row 30
*               nk slider volume 0 100
*               nk checkbox "Fullscreen" fullscreen
*               if {[nk button "Quit"]} { puts "Bye!" }
*           }
*
*   COMMANDS:
*       Bodies are scripts that add the widgets inside. Widgets keep their value in the variable
*       they're given, creating it when it doesn't exist, and return 1 when it changed, or 0.
*
*       nk window title x y width height ?flags? body
*                                       A window, returning 1, or 0 when it's closed. Stop building it
*                                       then, like {if {$open} {set open [nk window ...]}}. Titles must
*                                       differ, as they also identify windows. Flags are a list of background,
*                                       border, closable, minimizable, movable, noinput, noscrollbar,
*                                       scalable and title. Defaults to {border movable title}. The
*                                       position and size are only where a movable or scalable one starts.
*       nk row height ?columns? ?width? Lay out the widgets after it in rows, with 1 column by default. A
*                                       height of 0 fits the text. Columns share the width of the
*                                       window, or have the given width. Columns can also be a list of
*                                       widths, with * for one that takes up what's left, like {80 *}.
*       nk group title ?flags? body     Widgets that scroll on their own, taking up one column. Flags
*                                       are a list of border, noscrollbar and title. Defaults to none.
*       nk tree title ?open? body       Widgets under a title that shows and hides them. Titles must
*                                       differ within a window. The row starts over after it.
*       nk label text ?align?           Text, aligned left, center or right, or wrap for many lines.
*       nk button text                  A button, returning 1 when it's clicked.
*       nk checkbox text variable       Sets the variable to 1 or 0.
*       nk option text variable value   One of many choices, setting the variable to its value.
*       nk slider variable min max ?step?
*       nk property text variable min max ?step?
*                                       A number to drag, step through or type. These and sliders use
*                                       whole numbers when the min, max and step are.
*       nk progress variable max        A bar that shows a whole number.
*       nk edit variable                A line of text, returning 1 when Enter is pressed.
*       nk combo variable items         Sets the variable to an item from a list.
*       nk tooltip text                 Text to show when the mouse is over the widget after it.
*       nk spacing ?columns?            Skip columns.
*
*   CONFIGURATION:
*       PNTR_NUKLEAR_TCL_EDIT_SIZE      Bytes that nk edit can hold, with the null terminator. Text
*                                       that a script sets can be longer. Default: 256
*
*   LICENSE: zlib/libpng
*
*   pntr_nuklear_tcl is licensed under an unmodified zlib/libpng license, which is an OSI-certified,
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

#ifndef PNTR_NUKLEAR_TCL_H_
#define PNTR_NUKLEAR_TCL_H_

#ifndef PNTR_NUKLEAR_H_
#error "Include pntr_nuklear.h before pntr_nuklear_tcl.h"
#endif

#ifndef PNTR_TCL_H__
#include "pntr_tcl.h"
#endif

#ifdef MICROTCL_NO_FLOAT
#error "pntr_nuklear_tcl.h needs MicroTCL without MICROTCL_NO_FLOAT"
#endif

#ifndef PNTR_NUKLEAR_TCL_EDIT_SIZE
#define PNTR_NUKLEAR_TCL_EDIT_SIZE 256
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Adds the nk command to a Tcl interpreter, which builds windows in the given Nuklear context.
 *
 * @param ctx The nuklear context. It must outlive the interpreter, or at least its use of nk.
 * @param tcl The interpreter to add the command to, like from pntr_load_tcl() or pntr_app_tcl().
 *
 * @return True on success, or false when out of memory, or when either is NULL.
 */
PNTR_NUKLEAR_API bool pntr_nuklear_tcl_add_commands(struct nk_context* ctx, pntr_tcl* tcl);

#ifdef __cplusplus
}
#endif

#endif  // PNTR_NUKLEAR_TCL_H_

#ifdef PNTR_NUKLEAR_IMPLEMENTATION
#ifndef PNTR_NUKLEAR_TCL_IMPLEMENTATION_ONCE
#define PNTR_NUKLEAR_TCL_IMPLEMENTATION_ONCE

#ifndef PNTR_TCL_STRCMP
#include <string.h>
#define PNTR_TCL_STRCMP(a, b) strcmp((a), (b))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * A word that a script can use for a flag.
 */
typedef struct _pntr_nuklear_tcl_flag {
    const char* name;
    nk_flags flag;
} _pntr_nuklear_tcl_flag;

/**
 * Parses a list of flags, like {border title}.
 */
static TCL_Result _pntr_nuklear_tcl_flags(TCL* tcl, const char* list, const _pntr_nuklear_tcl_flag* names, int nameCount, nk_flags* flags) {
    int count = 0;
    char** words = TCL_SplitList(tcl, list, &count);
    if (words == NULL) {
        return TCL_ERROR;
    }
    TCL_Result result = TCL_OK;
    *flags = 0;
    for (int i = 0; i < count && result == TCL_OK; i++) {
        int n = 0;
        while (n < nameCount && PNTR_TCL_STRCMP(words[i], names[n].name) != 0) {
            n++;
        }
        if (n < nameCount) {
            *flags |= names[n].flag;
        }
        else {
            result = TCL_Error(tcl, "unknown flag \"%s\"", words[i]);
        }
    }
    TCL_Free(words);
    return result;
}

/**
 * Parses a position or size, which can have a fraction.
 */
static TCL_Result _pntr_nuklear_tcl_size(TCL* tcl, const char* text, float min, float* value) {
    if (TCL_ParseFloat(tcl, text, value) != TCL_OK) {
        return TCL_ERROR;
    }
    // Written so that NaN fails.
    if (!(*value >= min && *value <= (float)PNTR_TCL_MAX_INT)) {
        return TCL_Error(tcl, "expected a number from %d to %d but got \"%s\"", (int)min, PNTR_TCL_MAX_INT, text);
    }
    return TCL_OK;
}

/**
 * The range of a slider or property.
 */
typedef struct _pntr_nuklear_tcl_range {
    bool whole; /** Whether they are all whole numbers, and so the value is too. */
    float min, max, step;
    int minInt, maxInt, stepInt;
} _pntr_nuklear_tcl_range;

/**
 * Parses the "min max ?step?" at the end of a command.
 */
static TCL_Result _pntr_nuklear_tcl_get_range(TCL* tcl, int argc, const char* argv[], _pntr_nuklear_tcl_range* range) {
    const float limit = (float)PNTR_TCL_MAX_INT;
    if (_pntr_nuklear_tcl_size(tcl, argv[0], -limit, &range->min) != TCL_OK ||
        _pntr_nuklear_tcl_size(tcl, argv[1], -limit, &range->max) != TCL_OK) {
        return TCL_ERROR;
    }
    if (range->min >= range->max) {
        return TCL_Error(tcl, "the max must be more than the min");
    }
    range->whole = TCL_ParseInt(tcl, argv[0], &range->minInt) == TCL_OK && TCL_ParseInt(tcl, argv[1], &range->maxInt) == TCL_OK;
    range->stepInt = 1;
    range->step = range->whole ? 1.0f : (range->max - range->min) / 100.0f;
    if (argc > 2) {
        if (_pntr_nuklear_tcl_size(tcl, argv[2], 0, &range->step) != TCL_OK) {
            return TCL_ERROR;
        }
        if (range->step <= 0) {
            return TCL_Error(tcl, "the step must be more than 0");
        }
        range->whole = range->whole && TCL_ParseInt(tcl, argv[2], &range->stepInt) == TCL_OK;
    }
    return TCL_OK;
}

/**
 * Gets the number in a variable, within the range, setting it when it doesn't exist or is out of it.
 */
static TCL_Result _pntr_nuklear_tcl_get_number(TCL* tcl, const char* variable, const _pntr_nuklear_tcl_range* range, float* value, int* valueInt) {
    const char* text = TCL_GetVar(tcl, variable);
    bool store = text == NULL;
    *value = range->min;
    *valueInt = range->minInt;
    if (range->whole) {
        if (text != NULL && TCL_ParseInt(tcl, text, valueInt) != TCL_OK) {
            // Take the whole part of one like 1.5.
            if (TCL_GetVarFloat(tcl, variable, value) != TCL_OK) {
                return TCL_ERROR;
            }
            *value = *value > range->min ? (*value < range->max ? *value : range->max) : range->min;
            *valueInt = (int)*value;
            store = true;
        }
        int clamped = NK_CLAMP(range->minInt, *valueInt, range->maxInt);
        store = store || clamped != *valueInt;
        *valueInt = clamped;
        return store ? TCL_SetVarInt(tcl, variable, *valueInt) : TCL_OK;
    }
    if (text != NULL && TCL_ParseFloat(tcl, text, value) != TCL_OK) {
        return TCL_ERROR;
    }
    // Written so that NaN becomes the min.
    if (!(*value >= range->min)) {
        *value = range->min;
        store = true;
    }
    else if (*value > range->max) {
        *value = range->max;
        store = true;
    }
    return store ? TCL_SetVarFloat(tcl, variable, *value) : TCL_OK;
}

/**
 * Finishes a command with a boolean result, unless its body failed, or did something like break.
 */
static TCL_Result _pntr_nuklear_tcl_finish(TCL* tcl, TCL_Result result, bool value) {
    return result == TCL_OK ? TCL_SetResultBoolean(tcl, value ? 1 : 0) : result;
}

static TCL_Result _pntr_nuklear_tcl_window(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    static const _pntr_nuklear_tcl_flag names[] = {
        {"background", NK_WINDOW_BACKGROUND},
        {"border", NK_WINDOW_BORDER},
        {"closable", NK_WINDOW_CLOSABLE},
        {"minimizable", NK_WINDOW_MINIMIZABLE},
        {"movable", NK_WINDOW_MOVABLE},
        {"noinput", NK_WINDOW_NO_INPUT},
        {"noscrollbar", NK_WINDOW_NO_SCROLLBAR},
        {"scalable", NK_WINDOW_SCALABLE},
        {"title", NK_WINDOW_TITLE},
    };
    nk_flags flags = NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_TITLE;
    const float limit = (float)PNTR_TCL_MAX_INT;
    struct nk_rect bounds;
    if (_pntr_nuklear_tcl_size(tcl, argv[1], -limit, &bounds.x) != TCL_OK ||
        _pntr_nuklear_tcl_size(tcl, argv[2], -limit, &bounds.y) != TCL_OK ||
        _pntr_nuklear_tcl_size(tcl, argv[3], 0, &bounds.w) != TCL_OK ||
        _pntr_nuklear_tcl_size(tcl, argv[4], 0, &bounds.h) != TCL_OK) {
        return TCL_ERROR;
    }
    if (argc > 6 && _pntr_nuklear_tcl_flags(tcl, argv[5], names, (int)NK_LEN(names), &flags) != TCL_OK) {
        return TCL_ERROR;
    }

    // Nuklear asserts on these.
    if (ctx->current != NULL) {
        return TCL_Error(tcl, "a window can't be inside of another");
    }
    struct nk_window* window = nk_window_find(ctx, argv[0]);
    if (window != NULL && window->seq == ctx->seq) {
        return TCL_Error(tcl, "there's already a window \"%s\" in this frame", argv[0]);
    }

    TCL_Result result = TCL_OK;
    if (nk_begin(ctx, argv[0], bounds, flags)) {
        result = TCL_Eval(tcl, argv[argc - 1]);
    }
    nk_end(ctx);
    return _pntr_nuklear_tcl_finish(tcl, result, !nk_window_is_hidden(ctx, argv[0]));
}

/**
 * nk row, with a list of widths for its columns.
 */
static TCL_Result _pntr_nuklear_tcl_row_widths(TCL* tcl, struct nk_context* ctx, float height, char** widths, int count) {
    float sizes[NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS];
    if (count > NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS) {
        return TCL_Error(tcl, "a row can't have more than %d widths", NK_MAX_LAYOUT_ROW_TEMPLATE_COLUMNS);
    }
    for (int i = 0; i < count; i++) {
        if (PNTR_TCL_STRCMP(widths[i], "*") == 0) {
            sizes[i] = -1.0f;
        }
        else if (_pntr_nuklear_tcl_size(tcl, widths[i], 0, &sizes[i]) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    nk_layout_row_template_begin(ctx, height);
    for (int i = 0; i < count; i++) {
        if (sizes[i] < 0) {
            nk_layout_row_template_push_dynamic(ctx);
        }
        else {
            nk_layout_row_template_push_static(ctx, sizes[i]);
        }
    }
    nk_layout_row_template_end(ctx);
    return TCL_OK;
}

static TCL_Result _pntr_nuklear_tcl_row(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    float height = 0;
    float width = 0;
    int columns = 1;
    if (_pntr_nuklear_tcl_size(tcl, argv[0], 0, &height) != TCL_OK) {
        return TCL_ERROR;
    }
    if (argc == 2) {
        int count = 0;
        char** widths = TCL_SplitList(tcl, argv[1], &count);
        if (widths == NULL) {
            return TCL_ERROR;
        }
        if (count > 1) {
            TCL_Result result = _pntr_nuklear_tcl_row_widths(tcl, ctx, height, widths, count);
            TCL_Free(widths);
            return result;
        }
        TCL_Free(widths);
    }
    if (argc > 1) {
        if (pntr_tcl_get_int(tcl, argv[1], &columns) != TCL_OK) {
            return TCL_ERROR;
        }
        if (columns < 1) {
            return TCL_Error(tcl, "a row needs at least 1 column");
        }
    }
    if (argc > 2) {
        if (_pntr_nuklear_tcl_size(tcl, argv[2], 0, &width) != TCL_OK) {
            return TCL_ERROR;
        }
        nk_layout_row_static(ctx, height, (int)width, columns);
    }
    else {
        nk_layout_row_dynamic(ctx, height, columns);
    }
    return TCL_OK;
}

static TCL_Result _pntr_nuklear_tcl_group(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    static const _pntr_nuklear_tcl_flag names[] = {
        {"border", NK_WINDOW_BORDER},
        {"noscrollbar", NK_WINDOW_NO_SCROLLBAR},
        {"title", NK_WINDOW_TITLE},
    };
    nk_flags flags = 0;
    if (argc > 2 && _pntr_nuklear_tcl_flags(tcl, argv[1], names, (int)NK_LEN(names), &flags) != TCL_OK) {
        return TCL_ERROR;
    }
    if (!nk_group_begin(ctx, argv[0], flags)) {
        return TCL_OK;
    }
    TCL_Result result = TCL_Eval(tcl, argv[argc - 1]);
    nk_group_end(ctx);
    return result;
}

static TCL_Result _pntr_nuklear_tcl_tree(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    int open = 0;
    if (argc > 2 && TCL_ParseBoolean(tcl, argv[1], &open) != TCL_OK) {
        return TCL_ERROR;
    }
    TCL_Result result = TCL_OK;
    if (nk_tree_push_hashed(ctx, NK_TREE_TAB, argv[0], open ? NK_MAXIMIZED : NK_MINIMIZED, argv[0], nk_strlen(argv[0]), 0)) {
        result = TCL_Eval(tcl, argv[argc - 1]);
        nk_tree_pop(ctx);
    }

    // Whether it's open doesn't change how the widgets after it are laid out.
    ctx->current->layout->row.columns = 0;
    return result;
}

static TCL_Result _pntr_nuklear_tcl_label(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    const char* align = argc > 1 ? argv[1] : "left";
    if (PNTR_TCL_STRCMP(align, "left") == 0) {
        nk_label(ctx, argv[0], NK_TEXT_LEFT);
    }
    else if (PNTR_TCL_STRCMP(align, "center") == 0) {
        nk_label(ctx, argv[0], NK_TEXT_CENTERED);
    }
    else if (PNTR_TCL_STRCMP(align, "right") == 0) {
        nk_label(ctx, argv[0], NK_TEXT_RIGHT);
    }
    else if (PNTR_TCL_STRCMP(align, "wrap") == 0) {
        nk_label_wrap(ctx, argv[0]);
    }
    else {
        return TCL_Error(tcl, "unknown alignment \"%s\", use left, center, right or wrap", align);
    }
    return TCL_OK;
}

static TCL_Result _pntr_nuklear_tcl_button(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)argc;
    return TCL_SetResultBoolean(tcl, nk_button_label(ctx, argv[0]) ? 1 : 0);
}

static TCL_Result _pntr_nuklear_tcl_checkbox(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)argc;
    int value = 0;
    bool exists = TCL_GetVar(tcl, argv[1]) != NULL;
    if (exists && TCL_GetVarBoolean(tcl, argv[1], &value) != TCL_OK) {
        return TCL_ERROR;
    }
    nk_bool active = value ? nk_true : nk_false;
    bool changed = nk_checkbox_label(ctx, argv[0], &active) != 0;
    if ((changed || !exists) && TCL_SetVarBoolean(tcl, argv[1], active ? 1 : 0) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_SetResultBoolean(tcl, changed ? 1 : 0);
}

static TCL_Result _pntr_nuklear_tcl_option(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)argc;
    const char* value = TCL_GetVar(tcl, argv[1]);
    bool active = value != NULL && PNTR_TCL_STRCMP(value, argv[2]) == 0;
    bool changed = nk_option_label(ctx, argv[0], active ? nk_true : nk_false) && !active;
    if ((changed || value == NULL) && TCL_SetVar(tcl, argv[1], changed ? argv[2] : "") != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_SetResultBoolean(tcl, changed ? 1 : 0);
}

static TCL_Result _pntr_nuklear_tcl_slider(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    _pntr_nuklear_tcl_range range;
    float value = 0;
    int valueInt = 0;
    if (_pntr_nuklear_tcl_get_range(tcl, argc - 1, argv + 1, &range) != TCL_OK ||
        _pntr_nuklear_tcl_get_number(tcl, argv[0], &range, &value, &valueInt) != TCL_OK) {
        return TCL_ERROR;
    }
    bool changed = false;
    TCL_Result result = TCL_OK;
    if (range.whole) {
        changed = nk_slider_int(ctx, range.minInt, &valueInt, range.maxInt, range.stepInt) != 0;
        result = changed ? TCL_SetVarInt(tcl, argv[0], valueInt) : TCL_OK;
    }
    else {
        changed = nk_slider_float(ctx, range.min, &value, range.max, range.step) != 0;
        result = changed ? TCL_SetVarFloat(tcl, argv[0], value) : TCL_OK;
    }
    return _pntr_nuklear_tcl_finish(tcl, result, changed);
}

static TCL_Result _pntr_nuklear_tcl_property(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    _pntr_nuklear_tcl_range range;
    float value = 0;
    int valueInt = 0;
    if (_pntr_nuklear_tcl_get_range(tcl, argc - 2, argv + 2, &range) != TCL_OK ||
        _pntr_nuklear_tcl_get_number(tcl, argv[1], &range, &value, &valueInt) != TCL_OK) {
        return TCL_ERROR;
    }
    bool changed = false;
    TCL_Result result = TCL_OK;
    if (range.whole) {
        int before = valueInt;
        nk_property_int(ctx, argv[0], range.minInt, &valueInt, range.maxInt, range.stepInt, range.step);
        changed = valueInt != before;
        result = changed ? TCL_SetVarInt(tcl, argv[1], valueInt) : TCL_OK;
    }
    else {
        float before = value;
        nk_property_float(ctx, argv[0], range.min, &value, range.max, range.step, range.step);
        changed = value < before || value > before;
        result = changed ? TCL_SetVarFloat(tcl, argv[1], value) : TCL_OK;
    }
    return _pntr_nuklear_tcl_finish(tcl, result, changed);
}

static TCL_Result _pntr_nuklear_tcl_progress(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)argc;
    int value = 0;
    int max = 0;
    if (pntr_tcl_get_int(tcl, argv[1], &max) != TCL_OK) {
        return TCL_ERROR;
    }
    if (max < 1) {
        return TCL_Error(tcl, "the max must be more than 0");
    }
    if (TCL_GetVar(tcl, argv[0]) == NULL) {
        if (TCL_SetVarInt(tcl, argv[0], 0) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    else if (TCL_GetVarInt(tcl, argv[0], &value) != TCL_OK) {
        return TCL_ERROR;
    }
    nk_size current = (nk_size)NK_CLAMP(0, value, max);
    nk_progress(ctx, &current, (nk_size)max, nk_false);
    return TCL_OK;
}

static TCL_Result _pntr_nuklear_tcl_edit(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)argc;
    const char* text = TCL_GetVar(tcl, argv[0]);
    bool exists = text != NULL;
    int length = exists ? nk_strlen(text) : 0;
    int size = NK_MAX(length + 1, PNTR_NUKLEAR_TCL_EDIT_SIZE);
    char* buffer = (char*)pntr_load_memory((size_t)size);
    if (buffer == NULL) {
        return TCL_Error(tcl, "out of memory");
    }
    if (length > 0) {
        NK_MEMCPY(buffer, text, (nk_size)length);
    }
    buffer[length] = '\0';

    nk_flags state = nk_edit_string_zero_terminated(ctx, (nk_flags)NK_EDIT_FIELD | (nk_flags)NK_EDIT_SIG_ENTER, buffer, size, nk_filter_default);

    TCL_Result result = TCL_OK;
    if (!exists || PNTR_TCL_STRCMP(text, buffer) != 0) {
        result = TCL_SetVar(tcl, argv[0], buffer);
    }
    pntr_unload_memory(buffer);
    return _pntr_nuklear_tcl_finish(tcl, result, (state & NK_EDIT_COMMITED) != 0);
}

static TCL_Result _pntr_nuklear_tcl_combo(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)argc;
    int count = 0;
    char** items = TCL_SplitList(tcl, argv[1], &count);
    if (items == NULL) {
        return TCL_ERROR;
    }
    if (count < 1) {
        TCL_Free(items);
        return TCL_Error(tcl, "a combo needs at least 1 item");
    }

    // Select the first one when the variable isn't any of them.
    const char* value = TCL_GetVar(tcl, argv[0]);
    int before = 0;
    while (value != NULL && before < count && PNTR_TCL_STRCMP(value, items[before]) != 0) {
        before++;
    }
    bool store = value == NULL || before == count;
    before = store ? 0 : before;

    int height = (int)(ctx->style.font->height + 2 * ctx->style.contextual_button.padding.y);
    int selected = nk_combo(ctx, (const char* const*)items, count, before, height, nk_vec2(nk_widget_width(ctx), 200));
    TCL_Result result = TCL_OK;
    if (store || selected != before) {
        result = TCL_SetVar(tcl, argv[0], items[selected]);
    }
    TCL_Free(items);
    return _pntr_nuklear_tcl_finish(tcl, result, selected != before);
}

static TCL_Result _pntr_nuklear_tcl_tooltip(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    (void)tcl;
    (void)argc;
    if (nk_widget_is_hovered(ctx)) {
        nk_tooltip(ctx, argv[0]);
    }
    return TCL_OK;
}

static TCL_Result _pntr_nuklear_tcl_spacing(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]) {
    int columns = 1;
    if (argc > 0 && pntr_tcl_get_int(tcl, argv[0], &columns) != TCL_OK) {
        return TCL_ERROR;
    }
    // Skipping whole rows takes a while when there are a lot of them.
    if (columns < 1 || columns > 1000) {
        return TCL_Error(tcl, "the columns must be from 1 to 1000");
    }
    nk_spacing(ctx, columns);
    return TCL_OK;
}

/**
 * The nk command, which runs the one named by its first word.
 */
static TCL_Result _pntr_nuklear_tcl_command(TCL* tcl, int argc, const char* argv[], void* userdata) {
    static const struct {
        const char* name;
        TCL_Result (*func)(TCL* tcl, struct nk_context* ctx, int argc, const char* argv[]);
        int min; /** The fewest words after the name. */
        int max; /** The most words after the name. */
        int place; /** 1 when it has to be in a window, and 2 when it takes up a column there, or 0. */
        const char* usage;
    } commands[] = {
        {"button", _pntr_nuklear_tcl_button, 1, 1, 2, "nk button text"},
        {"checkbox", _pntr_nuklear_tcl_checkbox, 2, 2, 2, "nk checkbox text variable"},
        {"combo", _pntr_nuklear_tcl_combo, 2, 2, 2, "nk combo variable items"},
        {"edit", _pntr_nuklear_tcl_edit, 1, 1, 2, "nk edit variable"},
        {"group", _pntr_nuklear_tcl_group, 2, 3, 2, "nk group title ?flags? body"},
        {"label", _pntr_nuklear_tcl_label, 1, 2, 2, "nk label text ?align?"},
        {"option", _pntr_nuklear_tcl_option, 3, 3, 2, "nk option text variable value"},
        {"progress", _pntr_nuklear_tcl_progress, 2, 2, 2, "nk progress variable max"},
        {"property", _pntr_nuklear_tcl_property, 4, 5, 2, "nk property text variable min max ?step?"},
        {"row", _pntr_nuklear_tcl_row, 1, 3, 1, "nk row height ?columns? ?width?"},
        {"slider", _pntr_nuklear_tcl_slider, 3, 4, 2, "nk slider variable min max ?step?"},
        {"spacing", _pntr_nuklear_tcl_spacing, 0, 1, 2, "nk spacing ?columns?"},
        {"tooltip", _pntr_nuklear_tcl_tooltip, 1, 1, 2, "nk tooltip text"},
        {"tree", _pntr_nuklear_tcl_tree, 2, 3, 1, "nk tree title ?open? body"},
        {"window", _pntr_nuklear_tcl_window, 6, 7, 0, "nk window title x y width height ?flags? body"},
    };
    struct nk_context* ctx = (struct nk_context*)userdata;
    if (argc < 2) {
        return TCL_WrongArgs(tcl, "nk command ?arg ...?");
    }
    for (int i = 0; i < (int)NK_LEN(commands); i++) {
        if (PNTR_TCL_STRCMP(argv[1], commands[i].name) != 0) {
            continue;
        }
        int count = argc - 2;
        if (count < commands[i].min || count > commands[i].max) {
            return TCL_WrongArgs(tcl, commands[i].usage);
        }
        // Nuklear asserts on this.
        if (commands[i].place > 0 && (ctx->current == NULL || ctx->current->layout == NULL)) {
            return TCL_Error(tcl, "nk %s must be in a window", argv[1]);
        }
        // Start with a row that fits the text. An unused one would leave a gap, so only when it's needed.
        if (commands[i].place > 1 && ctx->current->layout->row.columns == 0) {
            nk_layout_row_dynamic(ctx, 0, 1);
        }
        // Commands only return what they say they do, not what an error along the way left behind.
        TCL_SetResult(tcl, "");
        return commands[i].func(tcl, ctx, count, argv + 2);
    }
    return TCL_Error(tcl, "unknown command \"nk %s\"", argv[1]);
}

PNTR_NUKLEAR_API bool pntr_nuklear_tcl_add_commands(struct nk_context* ctx, pntr_tcl* tcl) {
    if (ctx == NULL || tcl == NULL) {
        return false;
    }
    return TCL_CreateCommand(tcl->tcl, "nk", _pntr_nuklear_tcl_command, ctx, NULL) == TCL_OK;
}

#ifdef __cplusplus
}
#endif

#endif  // PNTR_NUKLEAR_TCL_IMPLEMENTATION_ONCE
#endif  // PNTR_NUKLEAR_IMPLEMENTATION
