// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#include "cube.h"
#include "cube_renderer.h"
#include "shader_program.h"
#include "shader_utils.h"

#include "glad/glad.h"

#include <puglutil/loop_tracker.h>
#include <puglutil/test_utils.h>

#include <pugl/gl.h>
#include <pugl/pugl.h>

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  PuglLoopTracker tracker; // Must be first!
  PuglTestOptions opts;
  PuglWorld*      world;
  PuglView*       parent;
  PuglView*       child;
  Cube            model;
  ShaderProgram   drawCube;
  CubeRenderer    renderer;
  double          lastMouseX;
  double          lastMouseY;
  double          lastDrawTime;
  float           dist;
  int             quit;
  bool            continuous;
  bool            parentEntered;
  bool            childEntered;
  bool            verbose;
  bool            reversing;
} PuglTestApp;

static const uint8_t   borderWidth    = 64U;
static const uintptr_t reverseTimerId = 1U;
static const uintptr_t demandTimerId  = 2U;

static const Cube initialModel = {{0.0f, 0.0f, 10.0f}, 1.0f, 30.0f, -30.0f};

static PuglStatus
setupGl(PuglView* const view)
{
  PuglTestApp* const           app  = (PuglTestApp*)puglGetHandle(view);
  const PuglTestOptions* const opts = &app->opts;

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
  app->drawCube = loadCubeProgram(headerSource);
  if (!app->drawCube.program) {
    logError("Failed to compile shader program\n");
    return PUGL_FAILURE;
  }

  setupCubeRenderer(&app->renderer, app->drawCube.program, 1, &app->model);
  return PUGL_SUCCESS;
}

static void
teardownGl(PuglView* const view)
{
  PuglTestApp* const app = (PuglTestApp*)puglGetHandle(view);
  teardownCubeRenderer(&app->renderer);
  deleteProgram(app->drawCube);
}

static void
setClearColor(PuglView* const view, const bool entered)
{
  float rgba[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  if (puglHasFocus(view)) {
    rgba[1] = 0.5f;
  }

  if (entered) {
    for (unsigned i = 0U; i < 4; ++i) {
      rgba[i] += 0.15f;
    }
  }

  glClearColor(rgba[0], rgba[1], rgba[2], rgba[3]);
}

static void
onChildExpose(PuglView* view)
{
  static const float pi = 3.14159265f;

  PuglTestApp* const app  = (PuglTestApp*)puglGetHandle(view);
  const PuglArea     size = puglGetSizeHint(view, PUGL_CURRENT_SIZE);

  const double thisTime = puglGetTime(app->world);
  if (app->continuous) {
    const float dTime =
      (float)(thisTime - app->lastDrawTime) * (app->reversing ? -1.0f : 1.0f);

    app->model.xAngle = fmodf(app->model.xAngle + (dTime * 1.75f), 2.0f * pi);
    app->model.yAngle = fmodf(app->model.yAngle + (dTime * 1.75f), 2.0f * pi);
  }

  setClearColor(view, app->childEntered);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  renderCube(&app->renderer,
             1,
             &app->model,
             size.width,
             size.height,
             !puglHasFocus(view));

  app->lastDrawTime = thisTime;
}

static void
swapFocus(PuglTestApp* app)
{
  if (puglHasFocus(app->parent)) {
    puglGrabFocus(app->child);
  } else {
    puglGrabFocus(app->parent);
  }

  if (!app->continuous) {
    puglObscureView(app->parent);
    puglObscureView(app->child);
  }
}

static void
onKeyPress(PuglView* view, const PuglKeyEvent* event)
{
  PuglTestApp* app = (PuglTestApp*)puglGetHandle(view);

  if (event->key == '\t') {
    swapFocus(app);
  } else if (event->key == 'q' || event->key == PUGL_KEY_ESCAPE) {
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

static PuglStatus
onParentEvent(PuglView* view, const PuglEvent* event)
{
  PuglTestApp* const app = (PuglTestApp*)puglGetHandle(view);

  puglTrackViewEventBegin(view, "Parent: ", event, app->verbose);

  switch (event->type) {
  case PUGL_CONFIGURE:
    puglSetSizeHint(app->child,
                    PUGL_CURRENT_SIZE,
                    event->configure.width - (2U * borderWidth),
                    event->configure.height - (2U * borderWidth));
    break;
  case PUGL_EXPOSE:
    setClearColor(view, app->parentEntered);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    break;
  case PUGL_KEY_PRESS:
    onKeyPress(view, &event->key);
    break;
  case PUGL_MOTION:
    break;
  case PUGL_POINTER_IN:
    app->parentEntered = true;
    break;
  case PUGL_POINTER_OUT:
    app->parentEntered = false;
    break;
  case PUGL_TIMER:
    puglSetViewStyle(app->parent,
                     puglGetViewStyle(app->parent) | PUGL_VIEW_STYLE_DEMANDING);
    puglStopTimer(app->parent, demandTimerId);
    break;
  case PUGL_CLOSE:
    app->quit = 1;
    break;
  default:
    break;
  }

  puglTrackViewEventEnd(view, event);
  return PUGL_SUCCESS;
}

static PuglStatus
onChildEvent(PuglView* view, const PuglEvent* event)
{
  PuglTestApp* app = (PuglTestApp*)puglGetHandle(view);

  puglTrackViewEventBegin(view, "Child: ", event, app->opts.verbose);

  switch (event->type) {
  case PUGL_REALIZE:
    setupGl(view);
    break;
  case PUGL_UNREALIZE:
    teardownGl(view);
    break;
  case PUGL_EXPOSE:
    onChildExpose(view);
    break;
  case PUGL_CLOSE:
    app->quit = 1;
    break;
  case PUGL_KEY_PRESS:
    onKeyPress(view, &event->key);
    break;
  case PUGL_MOTION:
    app->model.xAngle -= (float)(event->motion.x - app->lastMouseX) * 0.01f;
    app->model.yAngle += (float)(event->motion.y - app->lastMouseY) * 0.01f;
    app->lastMouseX = event->motion.x;
    app->lastMouseY = event->motion.y;
    if (!app->continuous) {
      puglObscureView(view);
      puglObscureView(app->parent);
    }
    break;
  case PUGL_SCROLL:
    app->dist = fmaxf(10.0f, app->dist + (float)event->scroll.dy);
    if (!app->continuous) {
      puglObscureView(view);
    }
    break;
  case PUGL_POINTER_IN:
    app->lastMouseX   = event->crossing.x;
    app->lastMouseY   = event->crossing.y;
    app->childEntered = true;
    break;
  case PUGL_POINTER_OUT:
    app->childEntered = false;
    break;
  case PUGL_TIMER:
    app->reversing = !app->reversing;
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
  PuglTestApp app = {0};

  app.dist = 10;

  const PuglTestOptions opts = puglParseTestOptions(&argc, &argv);
  if (opts.help) {
    puglPrintTestUsage("pugl_test", "");
    return 1;
  }

  app.opts       = opts;
  app.model      = initialModel;
  app.continuous = opts.continuous;
  app.verbose    = opts.verbose;

  app.world  = puglNewWorld(PUGL_PROGRAM, 0);
  app.parent = puglNewView(app.world);
  app.child  = puglNewView(app.world);

  puglSetWorldHandle(app.world, &app);
  puglSetWorldString(app.world, PUGL_CLASS_NAME, "PuglEmbedDemo");

  puglSetSizeHint(app.parent, PUGL_DEFAULT_SIZE, 512, 512);
  puglSetSizeHint(app.parent, PUGL_MIN_SIZE, 192, 192);
  puglSetSizeHint(app.parent, PUGL_MAX_SIZE, 1024, 1024);
  puglSetSizeHint(app.parent, PUGL_MIN_ASPECT, 1, 1);
  puglSetSizeHint(app.parent, PUGL_MAX_ASPECT, 16, 9);
  puglSetBackend(app.parent, puglGlBackend());

  puglSetViewHint(app.parent, PUGL_CONTEXT_DEBUG, opts.errorChecking);
  puglSetViewHint(app.parent, PUGL_RESIZABLE, opts.resizable);
  puglSetViewHint(app.parent, PUGL_CONTINUOUS, opts.continuous);
  puglSetViewHint(app.parent, PUGL_SAMPLES, opts.samples);
  puglSetViewHint(app.parent, PUGL_DOUBLE_BUFFER, opts.doubleBuffer);
  puglSetViewHint(app.parent, PUGL_SWAP_INTERVAL, opts.sync);
  puglSetViewHint(app.parent, PUGL_IGNORE_KEY_REPEAT, opts.ignoreKeyRepeat);
  puglSetHandle(app.parent, &app);
  puglSetEventFunc(app.parent, onParentEvent);

  puglTrackerInit(&app.tracker, "pugl_embed_gl_demo");
  puglSetWorldEventFunc(app.world, puglTrackWorldEvent);

  PuglStatus    st      = PUGL_SUCCESS;
  const uint8_t title[] = {
    'P', 'u', 'g', 'l', ' ', 'P', 'r', 0xC3, 0xBC, 'f', 'u', 'n', 'g', 0};

  puglSetViewString(app.parent, PUGL_WINDOW_TITLE, (const char*)title);

  if ((st = puglRealize(app.parent))) {
    return logError("Failed to realize parent (%s)\n", puglStrerror(st));
  }

  puglSetParent(app.child, puglGetNativeView(app.parent));
  puglSetPositionHint(
    app.child, PUGL_DEFAULT_POSITION, borderWidth, borderWidth);
  puglSetSizeHint(app.child,
                  PUGL_DEFAULT_SIZE,
                  512U - (2U * borderWidth),
                  512U - (2U * borderWidth));

  puglSetViewHint(app.child, PUGL_CONTEXT_API, opts.glApi);
  puglSetViewHint(app.child, PUGL_CONTEXT_VERSION_MAJOR, opts.glMajorVersion);
  puglSetViewHint(app.child, PUGL_CONTEXT_VERSION_MINOR, opts.glMinorVersion);
  puglSetViewHint(app.child, PUGL_CONTEXT_DEBUG, opts.errorChecking);
  puglSetViewHint(app.child, PUGL_CONTINUOUS, opts.continuous);
  puglSetViewHint(app.child, PUGL_SAMPLES, opts.samples);
  puglSetViewHint(app.child, PUGL_DOUBLE_BUFFER, opts.doubleBuffer);
  puglSetViewHint(app.child, PUGL_SWAP_INTERVAL, opts.sync);
  puglSetBackend(app.child, puglGlBackend());
  puglSetViewHint(app.child, PUGL_IGNORE_KEY_REPEAT, opts.ignoreKeyRepeat);
  puglSetHandle(app.child, &app);
  puglSetEventFunc(app.child, onChildEvent);

  if ((st = puglRealize(app.child))) {
    return logError("Failed to realize child (%s)\n", puglStrerror(st));
  }

  puglShow(app.parent, PUGL_SHOW_RAISE);
  puglShow(app.child, PUGL_SHOW_RAISE);

  puglStartTimer(app.parent, demandTimerId, 5.0);
  puglStartTimer(app.child, reverseTimerId, 3.6);

  st = puglRun(app.world);

  puglTrackerDestroy(&app.tracker);
  puglFreeView(app.child);
  puglFreeView(app.parent);
  puglFreeWorld(app.world);
  return (int)st;
}
