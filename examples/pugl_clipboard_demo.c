// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

// A demonstration of using clipboards for copy/paste and drag and drop

#include "cube.h"
#include "cube_renderer.h"
#include "shader_program.h"
#include "shader_utils.h"

#include "glad/glad.h"

#include <puglutil/test_utils.h>

#include <pugl/gl.h>
#include <pugl/pugl.h>

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
  CubeView        cube;
  int             quit;
  bool            continuous;
  bool            verbose;
} PuglTestApp;

static const Cube initialModel = {{0.0f, 0.0f, 10.0f}, 1.0f, 30.0f, -30.0f};

static PuglStatus
setupGl(PuglView* const view)
{
  PuglWorld*                   world = puglGetWorld(view);
  PuglTestApp*                 app   = (PuglTestApp*)puglGetWorldHandle(world);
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
  PuglWorld*   world = puglGetWorld(view);
  PuglTestApp* app   = (PuglTestApp*)puglGetWorldHandle(world);
  teardownCubeRenderer(&app->cube.renderer);
  deleteProgram(app->cube.drawCube);
}

static void
onExpose(PuglView* view)
{
  static const float pi = 3.14159265f;

  PuglWorld*   world = puglGetWorld(view);
  PuglTestApp* app   = (PuglTestApp*)puglGetWorldHandle(world);
  CubeView*    cube  = (CubeView*)puglGetHandle(view);

  const double thisTime = puglGetTime(app->world);
  if (app->continuous) {
    const float dTime = (float)(thisTime - cube->lastDrawTime);

    cube->model.xAngle = fmodf(cube->model.xAngle + (dTime * 1.75f), 2.0f * pi);
    cube->model.yAngle = fmodf(cube->model.yAngle + (dTime * 1.75f), 2.0f * pi);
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

  cube->lastDrawTime = thisTime;
}

static void
onKeyPress(PuglView* const view, const PuglKeyEvent* const event)
{
  static const char* const copyString = "Pugl test";

  PuglWorld* const   world = puglGetWorld(view);
  PuglTestApp* const app   = (PuglTestApp*)puglGetWorldHandle(world);

  if (event->key == 'q' || event->key == PUGL_KEY_ESCAPE) {
    app->quit = 1;
  } else if ((event->state & PUGL_MOD_CTRL) && event->key == 'c') {
    puglSetClipboard(view,
                     PUGL_CLIPBOARD_GENERAL,
                     "text/plain",
                     copyString,
                     strlen(copyString));

    fprintf(stderr, "Copy \"%s\"\n", copyString);
  } else if ((event->state & PUGL_MOD_CTRL) && event->key == 'v') {
    puglPaste(view);
  }
}

static void
onDataOffer(PuglView* view, const PuglDataOfferEvent* event)
{
  const PuglClipboard clipboard = event->clipboard;
  const uint32_t      numTypes  = puglGetNumClipboardTypes(view, clipboard);

  // Print all offered types to be useful as a testing program
  fprintf(stderr, "Offered %u types:\n", numTypes);
  for (uint32_t t = 0; t < numTypes; ++t) {
    const char* type = puglGetClipboardType(view, clipboard, t);
    fprintf(stderr, "\t%s\n", type);
  }

  // Accept the first type found that we support
  for (uint32_t t = 0; t < numTypes; ++t) {
    const char* type = puglGetClipboardType(view, clipboard, t);
    if (!strncmp(type, "image/", 6) || !strncmp(type, "text/plain", 10)) {
      puglAcceptOffer(
        view, event, t, PUGL_DATA_ACTION_COPY, 0, 0, UINT_MAX, UINT_MAX);
      return;
    }
  }

  puglRejectOffer(view, event, 0, 0, UINT_MAX, UINT_MAX);
}

static void
onData(PuglView* view, const PuglDataEvent* event)
{
  const PuglClipboard clipboard = event->clipboard;
  const uint32_t      typeIndex = event->typeIndex;

  const char* const type = puglGetClipboardType(view, clipboard, typeIndex);

  fprintf(stderr, "Received data type: %s\n", type);
  if (!strncmp(type, "text/", 5)) {
    size_t      len  = 0;
    const void* data = puglGetClipboard(view, clipboard, typeIndex, &len);

    fprintf(stderr, "Data:\n%s\n", (const char*)data);
  } else if (!strncmp(type, "image/", 6)) {
    size_t len = 0;
    puglGetClipboard(view, clipboard, typeIndex, &len);

    fprintf(stderr, "Data: (%zu bytes of image)\n", len);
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

  printEvent(event, "Event: ", app->verbose);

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
  case PUGL_POINTER_IN:
    cube->lastMouseX = event->crossing.x;
    cube->lastMouseY = event->crossing.y;
    cube->entered    = true;
    redisplayView(app, view);
    break;
  case PUGL_POINTER_OUT:
    cube->entered = false;
    redisplayView(app, view);
    break;
  case PUGL_FOCUS_IN:
    cube->lastMouseX = event->crossing.x;
    cube->lastMouseY = event->crossing.y;
    redisplayView(app, view);
    break;
  case PUGL_FOCUS_OUT:
    redisplayView(app, view);
    break;
  case PUGL_DATA_OFFER:
    onDataOffer(view, &event->offer);
    break;
  case PUGL_DATA:
    onData(view, &event->data);
    break;
  default:
    break;
  }

  return PUGL_SUCCESS;
}

int
main(int argc, char** argv)
{
  // Parse command line options
  const PuglTestOptions opts = puglParseTestOptions(&argc, &argv);
  if (opts.help) {
    puglPrintTestUsage(argv[0], "");
    return 1;
  }

  PuglTestApp app = {0};

  app.opts            = opts;
  app.world           = puglNewWorld(PUGL_PROGRAM, 0);
  app.cube.view       = puglNewView(app.world);
  app.cube.model      = initialModel;
  app.cube.lastMouseX = (double)NAN;
  app.cube.lastMouseY = (double)NAN;
  app.verbose         = opts.verbose;
  app.continuous      = opts.continuous;

  PuglStatus      st   = PUGL_SUCCESS;
  PuglView* const view = app.cube.view;

  puglSetWorldHandle(app.world, &app);
  puglSetWorldString(app.world, PUGL_CLASS_NAME, "Pugl Test");

  puglSetViewString(view, PUGL_WINDOW_TITLE, "Pugl Clipboard Demo");
  puglSetSizeHint(view, PUGL_DEFAULT_SIZE, 512, 512);
  puglSetSizeHint(view, PUGL_MIN_SIZE, 128, 128);
  puglSetBackend(view, puglGlBackend());

  puglRegisterDropType(view, "text/plain");
  puglRegisterDropType(view, "text/uri-list");
  puglRegisterDropType(view, "image/png");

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
  puglSetViewHint(view, PUGL_ACCEPT_DROP, true);
  puglSetHandle(view, &app.cube);
  puglSetEventFunc(view, onEvent);

  if ((st = puglShow(view, PUGL_SHOW_RAISE))) {
    return logError("Failed to show view (%s)\n", puglStrerror(st));
  }

  while (!app.quit) {
    puglUpdate(app.world, app.continuous ? 0.0 : -1.0);
  }

  puglFreeView(app.cube.view);
  puglFreeWorld(app.world);

  return 0;
}
