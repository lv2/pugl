// Copyright 2012-2023 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

// A demonstration of window types, states, and management

#include <puglutil/loop_tracker.h>
#include <puglutil/test_utils.h>

#include <pugl/cairo.h>
#include <pugl/pugl.h>

#include <cairo.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static const uint8_t N_CURSORS     = 10U;
static const uint8_t N_CURSOR_ROWS = 2U;
static const uint8_t N_CURSOR_COLS = 5U;

typedef struct {
  PuglView*   view;
  const char* label;
} LabeledView;

typedef struct {
  PuglLoopTracker tracker; // Must be first!
  PuglWorld*      world;
  LabeledView     mainView;
  LabeledView     dialogView;
  bool            cursorIsSet;
  bool            quit;
  bool            verbose;
} DemoApp;

static PuglStatus
onEvent(PuglView* view, const PuglEvent* event);

static double
lineOffset(const unsigned number)
{
  return (number * 48.0) - 172.0;
}

static void
drawLabel(cairo_t* const    cr,
          const char* const str,
          const double      cx,
          const double      y)
{
  cairo_text_extents_t extents = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  cairo_text_extents(cr, str, &extents);
  cairo_move_to(cr, cx - (extents.width / 2.0), y);
  cairo_show_text(cr, str);
}

static void
drawCursorGrid(cairo_t* const cr,
               const double   cx,
               const double   gridTop,
               const double   cellSize)
{
  const double gridWidth  = cellSize * N_CURSOR_COLS;
  const double gridHeight = cellSize * N_CURSOR_ROWS;
  const double gridLeft   = cx - (gridWidth / 2.0);

  const double dashes[] = {2.0, 4.0};
  cairo_set_dash(cr, dashes, 2, 0.0);
  cairo_set_source_rgba(cr, 0.75, 0.75, 0.75, 1.0);
  cairo_rectangle(cr, gridLeft, gridTop, gridWidth, gridHeight);
  cairo_stroke(cr);

  for (int row = 1; row < N_CURSOR_ROWS; ++row) {
    const double y = gridTop + (row * cellSize);
    cairo_move_to(cr, gridLeft, y);
    cairo_line_to(cr, gridLeft + gridWidth, y);
    cairo_stroke(cr);
  }

  for (int col = 1; col < N_CURSOR_COLS; ++col) {
    const double x = gridLeft + (col * cellSize);
    cairo_move_to(cr, x, gridTop);
    cairo_line_to(cr, x, gridTop + gridHeight);
    cairo_stroke(cr);
  }
}

static PuglStatus
onExpose(PuglView* const view, const PuglExposeEvent* const event)
{
  PuglWorld* const world = puglGetWorld(view);
  DemoApp* const   app   = (DemoApp*)puglGetWorldHandle(world);
  const PuglPoint  pos   = puglGetPositionHint(view, PUGL_CURRENT_POSITION);
  const PuglArea   size  = puglGetSizeHint(view, PUGL_CURRENT_SIZE);
  const PuglViewStyleFlags style = puglGetViewStyle(view);
  const PuglCoord          cx    = (PuglCoord)(size.width / 2U);
  const PuglCoord          cy    = (PuglCoord)(size.height / 2U);
  cairo_t* const           cr    = (cairo_t*)puglGetContext(view);

  // Draw background and clip to expose region
  cairo_set_source_rgb(cr, 0.1, 0.1, 0.1);
  cairo_rectangle(cr, event->x, event->y, event->width, event->height);
  cairo_fill_preserve(cr);
  cairo_clip(cr);

  // Set up text renering
  char buf[128] = {0};
  cairo_set_font_size(cr, 30.0);
  cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);

  // Draw position label
  snprintf(buf, sizeof(buf), "Position: %d,%d", pos.x, pos.y);
  drawLabel(cr, buf, cx, cy + lineOffset(0));

  // Draw size label
  snprintf(buf,
           sizeof(buf),
           "Size: %ux%u * %g",
           size.width,
           size.height,
           puglGetScaleFactor(view));
  drawLabel(cr, buf, cx, cy + lineOffset(1));

  // Draw time label
  snprintf(buf,
           sizeof(buf),
           "Time: %g @ %d Hz",
           puglGetTime(world),
           puglGetViewHint(view, PUGL_REFRESH_RATE));
  drawLabel(cr, buf, cx, cy + lineOffset(2));

  // Draw style label
  snprintf(buf,
           sizeof(buf),
           "Style:%s%s%s%s%s%s%s%s%s%s",
           style & PUGL_VIEW_STYLE_MODAL ? " modal" : "",
           style & PUGL_VIEW_STYLE_TALL ? " tall" : "",
           style & PUGL_VIEW_STYLE_WIDE ? " wide" : "",
           style & PUGL_VIEW_STYLE_HIDDEN ? " hidden" : "",
           style & PUGL_VIEW_STYLE_FULLSCREEN ? " fullscreen" : "",
           style & PUGL_VIEW_STYLE_ABOVE ? " above" : "",
           style & PUGL_VIEW_STYLE_BELOW ? " below" : "",
           style & PUGL_VIEW_STYLE_DEMANDING ? " demanding" : "",
           style & PUGL_VIEW_STYLE_RESIZING ? " resizing" : "",
           style & PUGL_VIEW_STYLE_ACTIVE ? " active" : "");
  drawLabel(cr, buf, cx, cy + lineOffset(3));

  if (view == app->mainView.view) {
    // Draw keyboard help label
    snprintf(buf, sizeof(buf), "Keys: Space T W H M F A B D Q R");
    drawLabel(cr, buf, cx, cy + lineOffset(4));

    // Draw cursor test area
    const double cellSize = 64.0 * puglGetScaleFactor(view);
    const double gridTop  = cy + lineOffset(5) - 16.0;
    drawCursorGrid(cr, cx, gridTop, cellSize);
  }

  return PUGL_SUCCESS;
}

static PuglStatus
toggleDialog(DemoApp* const app)
{
  if (app->dialogView.view && puglGetVisible(app->dialogView.view)) {
    return puglUnrealize(app->dialogView.view);
  }

  if (!app->dialogView.view) {
    app->dialogView.view = puglNewView(app->world);

    puglSetBackend(app->dialogView.view, puglCairoBackend());
    puglSetEventFunc(app->dialogView.view, onEvent);
    puglSetHandle(app->dialogView.view, &app->dialogView);
    puglSetTransientParent(app->dialogView.view,
                           puglGetNativeView(app->mainView.view));

    puglSetViewString(app->dialogView.view, PUGL_WINDOW_TITLE, "Dialog");
    puglSetViewHint(app->dialogView.view, PUGL_DARK_FRAME, PUGL_TRUE);
    puglSetSizeHint(app->dialogView.view, PUGL_DEFAULT_SIZE, 380, 320);
    puglSetSizeHint(app->dialogView.view, PUGL_MIN_SIZE, 320, 300);
    puglSetViewHint(app->dialogView.view, PUGL_IGNORE_KEY_REPEAT, true);
    puglSetViewHint(app->dialogView.view, PUGL_RESIZABLE, true);
    puglSetViewHint(
      app->dialogView.view, PUGL_VIEW_TYPE, PUGL_VIEW_TYPE_DIALOG);
  }

  return puglShow(app->dialogView.view, PUGL_SHOW_RAISE);
}

static PuglStatus
onKeyPress(PuglView* view, const PuglKeyEvent* event)
{
  PuglWorld* const         world = puglGetWorld(view);
  DemoApp* const           app   = (DemoApp*)puglGetWorldHandle(world);
  const PuglViewStyleFlags flags = puglGetViewStyle(view);

  switch (event->key) {
  case ' ':
    toggleDialog(app);
    break;
  case 't':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_TALL);
  case 'w':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_WIDE);
  case 'h':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_HIDDEN);
  case 'm':
    if ((flags & PUGL_VIEW_STYLE_TALL) && (flags & PUGL_VIEW_STYLE_WIDE)) {
      return puglSetViewStyle(
        view, flags & ~(unsigned)(PUGL_VIEW_STYLE_TALL | PUGL_VIEW_STYLE_WIDE));
    }

    return puglSetViewStyle(
      view, flags | PUGL_VIEW_STYLE_TALL | PUGL_VIEW_STYLE_WIDE);
  case 'f':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_FULLSCREEN);
  case 'a':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_ABOVE);
  case 'b':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_BELOW);
  case 'd':
    return puglSetViewStyle(view, flags ^ PUGL_VIEW_STYLE_DEMANDING);
  case 'r':
    puglSetViewHint(
      view, PUGL_RESIZABLE, !puglGetViewHint(view, PUGL_RESIZABLE));
    return puglReconfigure(view);
  case 'q':
  case PUGL_KEY_ESCAPE:
    app->quit = true;
    break;
  default:
    break;
  }

  return PUGL_SUCCESS;
}

static PuglStatus
onMotion(PuglView* const view, const double x, const double y)
{
  PuglWorld* const world      = puglGetWorld(view);
  DemoApp* const   app        = (DemoApp*)puglGetWorldHandle(world);
  const PuglArea   viewSize   = puglGetSizeHint(view, PUGL_CURRENT_SIZE);
  const PuglCoord  cx         = (PuglCoord)(viewSize.width / 2U);
  const PuglCoord  cy         = (PuglCoord)(viewSize.height / 2U);
  const double     cellSize   = 64.0 * puglGetScaleFactor(view);
  const double     gridTop    = cy + lineOffset(5) - 16.0;
  const double     gridWidth  = cellSize * N_CURSOR_COLS;
  const double     gridHeight = cellSize * N_CURSOR_ROWS;
  const double     gridLeft   = cx - (gridWidth / 2.0);

  if ((x >= gridLeft && x <= gridLeft + gridWidth) &&
      (y >= gridTop && y <= gridTop + gridHeight)) {
    const double gx  = x - gridLeft;
    const double gy  = y - gridTop;
    const int    row = (int)(gy * N_CURSOR_ROWS / gridHeight);
    const int    col = (int)(gx * N_CURSOR_COLS / gridWidth);

    app->cursorIsSet = true;
    return puglSetCursor(
      view, (PuglCursor)(((row * N_CURSOR_COLS) + col) % N_CURSORS));
  }

  if (app->cursorIsSet) {
    puglSetCursor(view, PUGL_CURSOR_ARROW);
    app->cursorIsSet = false;
  }
  return PUGL_SUCCESS;
}

static PuglStatus
onEvent(PuglView* view, const PuglEvent* const event)
{
  PuglWorld* const   world = puglGetWorld(view);
  DemoApp* const     app   = (DemoApp*)puglGetWorldHandle(world);
  LabeledView* const data  = (LabeledView*)puglGetHandle(view);

  const char* const prefix = data->label;
  printEvent(event, prefix, app->verbose);

  switch (event->type) {
  case PUGL_CLOSE:
    if (view == app->dialogView.view) {
      puglUnrealize(app->dialogView.view);
    }
    break;
  case PUGL_CONFIGURE:
    return puglObscureView(view);
  case PUGL_EXPOSE:
    return onExpose(view, &event->expose);
  case PUGL_KEY_PRESS:
    return onKeyPress(view, &event->key);
  case PUGL_MOTION:
    return onMotion(view, event->motion.x, event->motion.y);
  default:
    break;
  }

  return PUGL_SUCCESS;
}

int
main(int argc, char** argv)
{
  DemoApp app = {0};

  const PuglTestOptions opts = puglParseTestOptions(&argc, &argv);
  if (opts.help) {
    puglPrintTestUsage(argv[0], "");
    return 1;
  }

  app.verbose = opts.verbose;

  app.world = puglNewWorld(PUGL_PROGRAM, 0);

  puglSetWorldHandle(app.world, &app);
  puglSetWorldString(app.world, PUGL_CLASS_NAME, "PuglDemoApp");
  puglTrackerInit(&app.tracker, "pugl_management_demo");
  puglSetWorldEventFunc(app.world, puglTrackWorldEvent);

  app.mainView.view    = puglNewView(app.world);
  app.mainView.label   = "Main: ";
  app.dialogView.label = "Dialog: ";

  // Set up main view
  puglSetBackend(app.mainView.view, puglCairoBackend());
  puglSetEventFunc(app.mainView.view, onEvent);
  puglSetHandle(app.mainView.view, &app.mainView);
  puglSetSizeHint(app.mainView.view, PUGL_DEFAULT_SIZE, 640, 480);
  puglSetSizeHint(app.mainView.view, PUGL_MIN_SIZE, 480, 400);
  puglSetViewHint(app.mainView.view, PUGL_DARK_FRAME, PUGL_TRUE);
  puglSetViewHint(app.mainView.view, PUGL_IGNORE_KEY_REPEAT, true);
  puglSetViewHint(app.mainView.view, PUGL_RESIZABLE, true);
  puglSetViewHint(app.mainView.view, PUGL_VIEW_TYPE, PUGL_VIEW_TYPE_NORMAL);
  puglSetViewString(app.mainView.view, PUGL_WINDOW_TITLE, "Main Window");

  PuglStatus st = PUGL_SUCCESS;
  if ((st = puglShow(app.mainView.view, PUGL_SHOW_RAISE))) {
    return logError("Failed to show view (%s)\n", puglStrerror(st));
  }

  st = puglRun(app.world);

  puglTrackerDestroy(&app.tracker);
  puglFreeView(app.mainView.view);
  puglFreeWorld(app.world);
  return (int)st;
}
