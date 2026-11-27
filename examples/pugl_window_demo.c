// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

// A demonstration of using multiple top-level windows

#include "cube.h"
#include "cube_renderer.h"
#include "shader_program.h"
#include "shader_utils.h"

#include "glad/glad.h"

#include <puglutil/demo_utils.h>
#include <puglutil/test_utils.h>

#include <pugl/gl.h>
#include <pugl/pugl.h>

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  PuglView*     view;
  Cube          model;
  ShaderProgram drawCube;
  CubeRenderer  renderer;
  double        lastMouseX;
  double        lastMouseY;
  double        lastDrawTime;
  bool          entered;
} CubeView;

typedef struct {
  PuglTestOptions opts;
  PuglWorld*      world;
  CubeView        cubes[2];
  int             quit;
  bool            continuous;
  bool            verbose;
} PuglTestApp;

static const uint8_t pad = 64U;

static const Cube initialModel = {{0.0f, 0.0f, 10.0f}, 1.0f, 30.0f, -30.0f};

static PuglStatus
setupGl(PuglView* const view)
{
  PuglWorld* const             world = puglGetWorld(view);
  PuglTestApp* const           app   = (PuglTestApp*)puglGetWorldHandle(world);
  const PuglTestOptions* const opts  = &app->opts;
  CubeView* const              cube  = (CubeView*)puglGetHandle(view);

  // Load GL and determine which shader header to use
  const char* headerSource = NULL;
  if (loadOpenGL((GLADloadproc)&puglGetProcAddress,
                 opts->glApi == PUGL_OPENGL_ES_API,
                 opts->glMajorVersion,
                 opts->glMinorVersion,
                 &headerSource)) {
    logError("Failed to load OpenGL%s %d.%d\n",
             opts->glApi == PUGL_OPENGL_ES_API ? " ES" : "",
             opts->glMajorVersion,
             opts->glMinorVersion);
    return PUGL_FAILURE;
  }

  // Load cube renderer shader program
  cube->drawCube = loadCubeProgram(headerSource);
  if (!cube->drawCube.program) {
    logError("Failed to compile shader program\n");
    return PUGL_FAILURE;
  }

  setupCubeRenderer(&cube->renderer, cube->drawCube.program, 1, &cube->model);
  return PUGL_SUCCESS;
}

static void
teardownGl(PuglView* const view)
{
  CubeView* cube = (CubeView*)puglGetHandle(view);
  teardownCubeRenderer(&cube->renderer);
  deleteProgram(cube->drawCube);
}

static void
onExpose(PuglView* view)
{
  static const float pi = 3.14159265f;

  PuglWorld*   world = puglGetWorld(view);
  PuglTestApp* app   = (PuglTestApp*)puglGetWorldHandle(world);
  CubeView*    cube  = (CubeView*)puglGetHandle(view);

  if (app->continuous) {
    const double thisTime = puglGetTime(app->world);
    const float  dTime    = (float)(thisTime - cube->lastDrawTime);

    cube->model.xAngle = fmodf(cube->model.xAngle + (dTime * 1.75f), 2.0f * pi);
    cube->model.yAngle = fmodf(cube->model.yAngle + (dTime * 1.75f), 2.0f * pi);
    cube->lastDrawTime = thisTime;
  }

  const float bg = cube->entered ? 0.1f : 0.0f;
  glClearColor(bg, bg, bg, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  const PuglArea size = puglGetSizeHint(view, PUGL_CURRENT_SIZE);
  renderCube(&cube->renderer,
             1,
             &cube->model,
             size.width,
             size.height,
             !puglHasFocus(view));
}

static void
onKeyPress(PuglView* view, const PuglKeyEvent* event)
{
  PuglWorld*   world = puglGetWorld(view);
  PuglTestApp* app   = (PuglTestApp*)puglGetWorldHandle(world);

  if (event->key == 'q' || event->key == PUGL_KEY_ESCAPE) {
    app->quit = 1;
  } else if (event->state & PUGL_MOD_SHIFT) {
    const PuglArea size = puglGetSizeHint(view, PUGL_CURRENT_SIZE);
    if (event->key == PUGL_KEY_UP) {
      puglSetSizeHint(view, PUGL_CURRENT_SIZE, size.width, size.height - 10U);
    } else if (event->key == PUGL_KEY_DOWN) {
      puglSetSizeHint(view, PUGL_CURRENT_SIZE, size.width, size.height + 10U);
    } else if (event->key == PUGL_KEY_LEFT) {
      puglSetSizeHint(view, PUGL_CURRENT_SIZE, size.width - 10U, size.height);
    } else if (event->key == PUGL_KEY_RIGHT) {
      puglSetSizeHint(view, PUGL_CURRENT_SIZE, size.width + 10U, size.height);
    }
  } else {
    const PuglPoint pos = puglGetPositionHint(view, PUGL_CURRENT_POSITION);
    if (event->key == PUGL_KEY_UP) {
      puglSetPositionHint(view, PUGL_CURRENT_POSITION, pos.x, pos.y - 10);
    } else if (event->key == PUGL_KEY_DOWN) {
      puglSetPositionHint(view, PUGL_CURRENT_POSITION, pos.x, pos.y + 10);
    } else if (event->key == PUGL_KEY_LEFT) {
      puglSetPositionHint(view, PUGL_CURRENT_POSITION, pos.x - 10, pos.y);
    } else if (event->key == PUGL_KEY_RIGHT) {
      puglSetPositionHint(view, PUGL_CURRENT_POSITION, pos.x + 10, pos.y);
    }
  }
}

static void
redisplayView(PuglTestApp* app, PuglView* view)
{
  if (!app->continuous) {
    puglObscureView(view);
  }
}

static PuglStatus
onEvent(PuglView* view, const PuglEvent* event)
{
  PuglWorld*   world = puglGetWorld(view);
  PuglTestApp* app   = (PuglTestApp*)puglGetWorldHandle(world);
  CubeView*    cube  = (CubeView*)puglGetHandle(view);

  const char* const prefix = cube == &app->cubes[0] ? "View 1: " : "View 2: ";
  printEvent(event, prefix, app->verbose);

  switch (event->type) {
  case PUGL_REALIZE:
    setupGl(view);
    break;
  case PUGL_UNREALIZE:
    teardownGl(view);
    break;
  case PUGL_EXPOSE:
    onExpose(view);
    break;
  case PUGL_CLOSE:
    app->quit = 1;
    break;
  case PUGL_KEY_PRESS:
    onKeyPress(view, &event->key);
    break;
  case PUGL_MOTION:
    cube->model.xAngle -= (float)(event->motion.x - cube->lastMouseX) * 0.01f;
    cube->model.yAngle += (float)(event->motion.y - cube->lastMouseY) * 0.01f;
    cube->lastMouseX = event->motion.x;
    cube->lastMouseY = event->motion.y;
    redisplayView(app, view);
    break;
  case PUGL_SCROLL:
    cube->model.pos[2] =
      fmaxf(10.0f, cube->model.pos[2] + (float)event->scroll.dy);
    redisplayView(app, view);
    break;
  case PUGL_POINTER_IN:
    cube->lastMouseX = event->crossing.x;
    cube->lastMouseX = event->crossing.y;
    cube->entered    = true;
    redisplayView(app, view);
    break;
  case PUGL_POINTER_OUT:
    cube->entered = false;
    redisplayView(app, view);
    break;
  case PUGL_FOCUS_IN:
  case PUGL_FOCUS_OUT:
    redisplayView(app, view);
    break;
  default:
    break;
  }

  return PUGL_SUCCESS;
}

int
main(int argc, char** argv)
{
  PuglTestApp app = {0};

  const PuglTestOptions opts = puglParseTestOptions(&argc, &argv);
  if (opts.help) {
    puglPrintTestUsage(argv[0], "");
    return 1;
  }

  app.opts       = opts;
  app.continuous = opts.continuous;
  app.verbose    = opts.verbose;

  app.world         = puglNewWorld(PUGL_PROGRAM, 0);
  app.cubes[0].view = puglNewView(app.world);
  app.cubes[1].view = puglNewView(app.world);

  puglSetWorldHandle(app.world, &app);
  puglSetWorldString(app.world, PUGL_CLASS_NAME, "PuglWindowDemo");

  PuglStatus st = PUGL_SUCCESS;
  for (unsigned i = 0; i < 2; ++i) {
    CubeView* cube = &app.cubes[i];
    PuglView* view = cube->view;

    cube->model = initialModel;

    puglSetViewString(view, PUGL_WINDOW_TITLE, "Pugl Window Demo");
    puglSetPositionHint(view,
                        PUGL_DEFAULT_POSITION,
                        (PuglCoord)(pad + ((128U + pad) * i)),
                        (PuglCoord)(pad + ((128U + pad) * i)));

    puglSetSizeHint(view, PUGL_DEFAULT_SIZE, 512, 512);
    puglSetSizeHint(view, PUGL_MIN_SIZE, 128, 128);
    puglSetSizeHint(view, PUGL_MAX_SIZE, 2048, 2048);
    puglSetBackend(view, puglGlBackend());

    puglSetViewHint(view, PUGL_CONTEXT_API, opts.glApi);
    puglSetViewHint(view, PUGL_CONTEXT_VERSION_MAJOR, opts.glMajorVersion);
    puglSetViewHint(view, PUGL_CONTEXT_VERSION_MINOR, opts.glMinorVersion);
    puglSetViewHint(view, PUGL_CONTEXT_DEBUG, opts.errorChecking);
    puglSetViewHint(view, PUGL_RESIZABLE, opts.resizable);
    puglSetViewHint(view, PUGL_CONTINUOUS, opts.continuous);
    puglSetViewHint(view, PUGL_SAMPLES, opts.samples);
    puglSetViewHint(view, PUGL_DOUBLE_BUFFER, opts.doubleBuffer);
    puglSetViewHint(view, PUGL_SWAP_INTERVAL, opts.sync);
    puglSetViewHint(view, PUGL_IGNORE_KEY_REPEAT, opts.ignoreKeyRepeat);
    puglSetHandle(view, cube);
    puglSetEventFunc(view, onEvent);

    if (i == 1) {
      puglSetTransientParent(app.cubes[1].view,
                             puglGetNativeView(app.cubes[0].view));
    }

    if ((st = puglShow(view, PUGL_SHOW_RAISE))) {
      return logError("Failed to show view (%s)\n", puglStrerror(st));
    }
  }

  PuglFpsPrinter fpsPrinter  = {puglGetTime(app.world), 0U};
  unsigned       framesDrawn = 0;
  while (!app.quit) {
    puglUpdate(app.world, app.continuous ? 0.0 : -1.0);
    ++framesDrawn;

    if (app.continuous) {
      puglPrintFps(puglGetTime(app.world), &fpsPrinter, &framesDrawn);
    }
  }

  st = puglRun(app.world);

  for (size_t i = 0; i < 2; ++i) {
    puglFreeView(app.cubes[i].view);
  }

  puglFreeWorld(app.world);
  return (int)st;
}
