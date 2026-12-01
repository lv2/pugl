// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

// A demonstration of using old fixed function pipeline OpenGL

#include "cube.h"
#include "cube_data.h"

#include <puglutil/loop_tracker.h>
#include <puglutil/mat.h>
#include <puglutil/test_utils.h>

#include <pugl/gl.h>
#include <pugl/pugl.h>

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  PuglLoopTracker tracker; // Must be first!
  PuglWorld*      world;
  PuglView*       view;
  Cube            model;
  double          lastDrawTime;
  bool            entered;
  bool            quit;
  bool            verbose;
} PuglGl2Demo;

// clang-format off

static const float cubeFrontLineLoop[4 * 3] = {
  -1.0f,  1.0f,  1.0f, // Front top left
   1.0f,  1.0f,  1.0f, // Front top right
   1.0f, -1.0f,  1.0f, // Front bottom right
  -1.0f, -1.0f,  1.0f, // Front bottom left
};

static const float cubeFrontLineLoopColors[4 * 3] = {
  0.25f, 0.75f, 0.75f, // Front top left
  0.75f, 0.75f, 0.75f, // Front top right
  0.75f, 0.25f, 0.75f, // Front bottom right
  0.25f, 0.25f, 0.75f, // Front bottom left
};

static const float cubeBackLineLoop[4 * 3] = {
  -1.0f,  1.0f, -1.0f, // Back top left
   1.0f,  1.0f, -1.0f, // Back top right
   1.0f, -1.0f, -1.0f, // Back bottom right
  -1.0f, -1.0f, -1.0f, // Back bottom left
};

static const float cubeBackLineLoopColors[4 * 3] = {
  0.25f, 0.75f, 0.25f, // Back top left
  0.75f, 0.75f, 0.25f, // Back top right
  0.75f, 0.25f, 0.25f, // Back bottom right
  0.25f, 0.25f, 0.25f, // Back bottom left
};

static const float cubeSideLines[4 * 2 * 3] = {
  -1.0f,  1.0f,  1.0f, // Front top left
  -1.0f,  1.0f, -1.0f, // Back top left

  -1.0f, -1.0f,  1.0f, // Front bottom left
  -1.0f, -1.0f, -1.0f, // Back bottom left

   1.0f,  1.0f,  1.0f, // Front top right
   1.0f,  1.0f, -1.0f, // Back top right

   1.0f, -1.0f,  1.0f, // Front bottom right
   1.0f, -1.0f, -1.0f, // Back bottom right
};

static const float cubeSideLineColors[4 * 2 * 3] = {
  0.25f, 0.75f, 0.75f, // Front top left
  0.25f, 0.75f, 0.25f, // Back top left

  0.25f, 0.25f, 0.75f, // Front bottom left
  0.25f, 0.25f, 0.25f, // Back bottom left

  0.75f, 0.75f, 0.75f, // Front top right
  0.75f, 0.75f, 0.25f, // Back top right

  0.75f, 0.25f, 0.75f, // Front bottom right
  0.75f, 0.25f, 0.25f, // Back bottom right
};

// clang-format on

static inline void
renderCube(const Cube* const cube,
           const uint16_t    viewWidth,
           const uint16_t    viewHeight,
           const bool        wireframe)
{
  const float aspect = (float)viewWidth / (float)viewHeight;

  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CW);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glViewport(0, 0, viewWidth, viewHeight);

  mat4 projection;
  perspective(projection, 1.8f, aspect, 1.0f, 100.0f);
  glLoadMatrixf((const float*)projection);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glTranslatef(-cube->pos[0], -cube->pos[1], -cube->pos[2]);
  glRotatef(cube->xAngle, 0.0f, 1.0f, 0.0f);
  glRotatef(cube->yAngle, 1.0f, 0.0f, 0.0f);

  if (!wireframe) {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cubeStripVertices);
    glColorPointer(3, GL_FLOAT, 0, cubeStripColorVertices);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 14);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
  } else {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cubeFrontLineLoop);
    glColorPointer(3, GL_FLOAT, 0, cubeFrontLineLoopColors);
    glDrawArrays(GL_LINE_LOOP, 0, 4);
    glVertexPointer(3, GL_FLOAT, 0, cubeBackLineLoop);
    glColorPointer(3, GL_FLOAT, 0, cubeBackLineLoopColors);
    glDrawArrays(GL_LINE_LOOP, 0, 4);
    glVertexPointer(3, GL_FLOAT, 0, cubeSideLines);
    glColorPointer(3, GL_FLOAT, 0, cubeSideLineColors);
    glDrawArrays(GL_LINES, 0, 8);
    glDisableClientState(GL_VERTEX_ARRAY);
  }
}

static void
onExpose(PuglView* const view)
{
  PuglWorld* const   world = puglGetWorld(view);
  PuglGl2Demo* const app   = (PuglGl2Demo*)puglGetWorldHandle(world);
  const double       now   = puglGetTime(app->world);
  const float        dTime = (float)(now - app->lastDrawTime);

  // Rotate cube over time
  app->model.xAngle = fmodf(app->model.xAngle + (dTime * 100.0f), 360.0f);
  app->model.yAngle = fmodf(app->model.yAngle + (dTime * 100.0f), 360.0f);

  // Clear with a slightly lighter background if entered
  const float bg = app->entered ? 0.1f : 0.0f;
  glClearColor(bg, bg, bg, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  // Render cube
  const PuglArea size = puglGetSizeHint(view, PUGL_CURRENT_SIZE);
  renderCube(&app->model, size.width, size.height, !puglHasFocus(view));

  app->lastDrawTime = now;
}

static void
onKeyPress(PuglView* view, const PuglKeyEvent* event)
{
  PuglWorld* const   world = puglGetWorld(view);
  PuglGl2Demo* const app   = (PuglGl2Demo*)puglGetWorldHandle(world);

  if (event->key == 'q' || event->key == PUGL_KEY_ESCAPE) {
    app->quit = 1;
  }
}

static PuglStatus
onEvent(PuglView* const view, const PuglEvent* const event)
{
  PuglWorld* const   world = puglGetWorld(view);
  PuglGl2Demo* const app   = (PuglGl2Demo*)puglGetWorldHandle(world);
  const PuglArea     size  = puglGetSizeHint(view, PUGL_CURRENT_SIZE);

  puglTrackViewEventBegin(view, "", event, app->verbose);

  switch (event->type) {
  case PUGL_EXPOSE:
    onExpose(view);
    break;
  case PUGL_CLOSE:
    app->quit = true;
    break;
  case PUGL_KEY_PRESS:
    onKeyPress(view, &event->key);
    break;
  case PUGL_MOTION:
    app->model.xAngle = (float)(event->motion.x / size.width * 360.0);
    app->model.yAngle = (float)(event->motion.y / size.height * 360.0);
    puglObscureView(view);
    break;
  case PUGL_POINTER_IN:
    app->entered = true;
    puglObscureView(view);
    break;
  case PUGL_POINTER_OUT:
    app->entered = false;
    puglObscureView(view);
    break;
  case PUGL_FOCUS_IN:
  case PUGL_FOCUS_OUT:
    puglObscureView(view);
    break;
  default:
    break;
  }

  puglTrackViewEventEnd(view, event);
  return PUGL_SUCCESS;
}

int
main(int argc, char** argv)
{
  // Parse command line options
  PuglTestOptions opts = puglDefaultTestOptions();
  opts.glMajorVersion  = 2;
  opts.glMinorVersion  = 0;
  puglParseMoreTestOptions(&opts, &argc, &argv);
  if (opts.help) {
    puglPrintTestUsage(argv[0], "");
    return 1;
  }

  // Create world, view, and application structure
  PuglWorld* const world = puglNewWorld(PUGL_PROGRAM, 0);
  PuglView* const  view  = puglNewView(world);
  PuglGl2Demo      app   = {
    {NULL, 0.0, 0U, 0U},
    world,
    view,
    {{0.0f, 0.0f, 10.0f}, 1.0f, 30.0f, -30.0f},
    0.0,
    false,
    false,
    false,
  };

  // Setup world and view basics
  puglSetWorldHandle(world, &app);
  puglSetWorldString(world, PUGL_CLASS_NAME, "Pugl Test");
  puglSetViewString(view, PUGL_WINDOW_TITLE, "Pugl GL 2.0 Demo");
  puglSetBackend(view, puglGlBackend());
  puglSetEventFunc(view, onEvent);
  puglTrackerInit(&app.tracker, "pugl_gl2_demo");
  puglSetWorldEventFunc(world, puglTrackWorldEvent);

  // Set view hints
  puglSetSizeHint(view, PUGL_DEFAULT_SIZE, 640, 480);
  puglSetSizeHint(view, PUGL_MIN_SIZE, 160, 120);
  puglSetViewHint(view, PUGL_ACCEPT_DROP, true);
  puglSetViewHint(view, PUGL_CONTEXT_DEBUG, opts.errorChecking);
  puglSetViewHint(view, PUGL_CONTINUOUS, opts.continuous);
  puglSetViewHint(view, PUGL_DOUBLE_BUFFER, opts.doubleBuffer);
  puglSetViewHint(view, PUGL_IGNORE_KEY_REPEAT, opts.ignoreKeyRepeat);
  puglSetViewHint(view, PUGL_RESIZABLE, opts.resizable);
  puglSetViewHint(view, PUGL_SAMPLES, opts.samples);
  puglSetViewHint(view, PUGL_SWAP_INTERVAL, opts.sync);

  // Realize and show view
  PuglStatus st = PUGL_SUCCESS;
  if ((st = puglShow(view, PUGL_SHOW_RAISE))) {
    return logError("Failed to show view (%s)\n", puglStrerror(st));
  }

  // Print initial actual view hints (possibly updated by the backend)
  printViewHints(app.view);

  // Grind away, drawing continuously
  while (!app.quit) {
    puglUpdate(world, 0.0);
  }

  // Destroy everything
  puglTrackerDestroy(&app.tracker);
  puglFreeView(view);
  puglFreeWorld(world);
  return 0;
}
