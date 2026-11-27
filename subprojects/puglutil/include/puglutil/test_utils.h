// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef PUGLUTIL_TEST_UTILS_H
#define PUGLUTIL_TEST_UTILS_H

#include <pugl/pugl.h>
#include <puglutil/strings.h>

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#ifdef __GNUC__
#  define PUGL_LOG_FUNC(fmt, arg1) __attribute__((format(printf, fmt, arg1)))
#else
#  define PUGL_LOG_FUNC(fmt, arg1)
#endif

typedef struct {
  int  samples;
  int  doubleBuffer;
  int  sync;
  int  glApi;
  int  glMajorVersion;
  int  glMinorVersion;
  bool continuous;
  bool help;
  bool ignoreKeyRepeat;
  bool resizable;
  bool verbose;
  bool errorChecking;
} PuglTestOptions;

PUGL_LOG_FUNC(1, 2)
static int
logError(const char* fmt, ...)
{
  fprintf(stderr, "error: ");

  va_list args; // NOLINT
  va_start(args, fmt);
  vfprintf(stderr, fmt, args);
  va_end(args);

  return 1;
}

static inline int
printModifiers(FILE* const out, const uint32_t mods)
{
  int  rc    = fprintf(out, "[");
  bool first = true;
  for (uint32_t m = 1U; m <= PUGL_MOD_CAPS_LOCK; m <<= 1U) {
    if ((mods & m)) {
      rc += first ? 0 : fprintf(out, " ");
      rc += fprintf(out, "%s", modString((PuglMod)m));
      first = false;
    }
  }

  return rc + fprintf(out, "]");
}

static inline int
printViewStyleFlags(FILE* const out, const PuglViewStyleFlags flags)
{
  int  rc    = fprintf(out, "[");
  bool first = true;
  for (uint32_t m = 1U; m <= PUGL_MAX_VIEW_STYLE_FLAG; m <<= 1U) {
    if ((flags & m)) {
      rc += first ? 0 : fprintf(out, " ");
      rc += fprintf(out, "%s", viewStyleFlagString((PuglViewStyleFlag)m));
      first = false;
    }
  }

  return rc + fprintf(out, "]");
}

static inline int
printEvent(const PuglEvent* event, const char* prefix, const bool verbose)
{
#define PFFMT "%6.1f %6.1f"
#define PIFMT "%5d %5d"
#define PUFMT "%5u %5u"

#ifdef __EMSCRIPTEN__
  FILE* const out = stdout;
#else
  FILE* const out = stderr;
#endif

#define PRINT(fmt, ...) (void)fprintf(out, fmt, __VA_ARGS__)

  if (!verbose && (event->type == PUGL_UPDATE || event->type == PUGL_BLANK ||
                   event->type == PUGL_DAMAGE || event->type == PUGL_EXPOSE ||
                   event->type == PUGL_FLUSH || event->type == PUGL_MOTION ||
                   event->type == PUGL_TIMER)) {
    return 0;
  }

  PRINT("%s%14s", prefix, puglEventTypeName(event->type));

  switch (event->type) {
  case PUGL_CONFIGURE:
    PRINT(" " PIFMT " " PUFMT " x%.2f ",
          event->configure.x,
          event->configure.y,
          event->configure.width,
          event->configure.height,
          event->configure.scale);
    printViewStyleFlags(out, event->configure.style);
    break;
  case PUGL_DAMAGE:
  case PUGL_EXPOSE:
    PRINT(" " PIFMT " " PUFMT,
          event->expose.x,
          event->expose.y,
          event->expose.width,
          event->expose.height);
    break;
  case PUGL_KEY_PRESS:
  case PUGL_KEY_RELEASE: {
    const char* const string = keyString(event->key.key);
    PRINT(" code %3u key  U+%04X %13s @ %.3fs ",
          event->key.keycode,
          event->key.key,
          (string[0] == '?') ? "" : string,
          event->key.time);
    printModifiers(out, event->scroll.state);
    break;
  }
  case PUGL_TEXT:
    PRINT(" code %3u char U+%04X %13s @ %.3fs",
          event->text.keycode,
          event->text.character,
          event->text.string,
          event->text.time);
    break;
  case PUGL_BUTTON_PRESS:
  case PUGL_BUTTON_RELEASE:
    PRINT(" %u " PFFMT " @ %.3fs ",
          event->button.button,
          event->button.x,
          event->button.y,
          event->button.time);
    printModifiers(out, event->scroll.state);
    break;
  case PUGL_MOTION:
    PRINT(" " PFFMT " @ %.3fs",
          event->motion.x,
          event->motion.y,
          event->motion.time);
    break;
  case PUGL_SCROLL:
    PRINT(" %5.1f %5.1f (%s) at " PFFMT " @ %.3fs ",
          event->scroll.dx,
          event->scroll.dy,
          scrollDirectionString(event->scroll.direction),
          event->scroll.x,
          event->scroll.y,
          event->scroll.time);
    printModifiers(out, event->scroll.state);
    break;
  case PUGL_POINTER_IN:
  case PUGL_POINTER_OUT:
    PRINT(" " PFFMT " (%s) @ %.3fs",
          event->crossing.x,
          event->crossing.y,
          crossingModeString(event->crossing.mode),
          event->crossing.time);
    break;
  case PUGL_FOCUS_IN:
  case PUGL_FOCUS_OUT:
    PRINT(" (%s)", crossingModeString(event->focus.mode));
    break;
  case PUGL_CLIENT:
    PRINT(" %" PRIXPTR " %" PRIXPTR, event->client.data1, event->client.data2);
    break;
  case PUGL_TIMER:
    PRINT(" %" PRIuPTR, event->timer.id);
    break;
  case PUGL_DATA_OFFER:
    PRINT(" at " PFFMT " @ %.3fs",
          event->offer.x,
          event->offer.y,
          event->offer.time);
    break;
  case PUGL_DATA:
    PRINT(" index %u at " PFFMT " @ %.3fs",
          event->data.typeIndex,
          event->data.x,
          event->data.y,
          event->data.time);
    break;
  default:
    break;
  }

  fprintf(out, "\n");
#undef PRINT
#undef PUFMT
#undef PIFMT
#undef PFFMT

  return 0;
}

static inline void
printViewHints(const PuglView* view)
{
#ifdef __EMSCRIPTEN__
  FILE* const out = stdout;
#else
  FILE* const out = stderr;
#endif

  for (unsigned i = 0; i < PUGL_NUM_VIEW_HINTS; ++i) {
    fprintf(out,
            "%s: %d\n",
            viewHintString((PuglViewHint)i),
            puglGetViewHint(view, (PuglViewHint)i));
  }
}

static inline void
puglPrintTestUsage(const char* prog, const char* posHelp)
{
  printf("Usage: %s [OPTION]... %s\n\n"
         "  -E  Use OpenGL ES (3.0 by default)\n"
         "  -G  OpenGL context version\n"
         "  -a  Enable anti-aliasing\n"
         "  -b  Block and only update on user input\n"
         "  -d  Directly draw to window (no double-buffering)\n"
         "  -e  Enable platform error-checking\n"
         "  -f  Fast drawing, explicitly disable vertical sync\n"
         "  -h  Display this help\n"
         "  -i  Ignore key repeat\n"
         "  -v  Print verbose output\n"
         "  -r  Resizable window\n"
         "  -s  Explicitly enable vertical sync\n",
         prog,
         posHelp);
}

static inline PuglTestOptions
puglDefaultTestOptions(void)
{
  const PuglTestOptions opts = {
    0,
    PUGL_TRUE,
    PUGL_DONT_CARE,
#ifdef __EMSCRIPTEN__
    PUGL_OPENGL_ES_API,
    3,
    0,
#else
    PUGL_OPENGL_API,
    3,
    3,
#endif
    true,
    false,
    false,
    false,
    false,
    false,
  };
  return opts;
}

static inline int
puglParseMoreTestOptions(PuglTestOptions* const opts,
                         int* const             pargc,
                         char*** const          pargv)
{
  int          st   = 0;
  char** const argv = *pargv;
  int          i    = 1;
  for (; !st && i < *pargc && argv[i][0] == '-'; ++i) {
    if (!strcmp(argv[i], "-E")) {
      opts->glApi          = PUGL_OPENGL_ES_API;
      opts->glMajorVersion = 3;
      opts->glMinorVersion = 0;
    } else if (!strcmp(argv[i], "-G")) {
      int matches = 0;
      if (++i < *pargc) {
        matches = sscanf(
          argv[i], "%d.%d", &opts->glMajorVersion, &opts->glMinorVersion);
      }

      if (matches != 2) {
        fprintf(stderr, "error: Invalid OpenGL version argument\n");
        st = -1;
      }
    } else if (!strcmp(argv[i], "-a")) {
      opts->samples = 4;
    } else if (!strcmp(argv[i], "-b")) {
      opts->continuous = false;
    } else if (!strcmp(argv[i], "-d")) {
      opts->doubleBuffer = PUGL_FALSE;
    } else if (!strcmp(argv[i], "-e")) {
      opts->errorChecking = PUGL_TRUE;
    } else if (!strcmp(argv[i], "-f")) {
      opts->sync = PUGL_FALSE;
    } else if (!strcmp(argv[i], "-h")) {
      opts->help = true;
      st         = 1;
    } else if (!strcmp(argv[i], "-i")) {
      opts->ignoreKeyRepeat = true;
    } else if (!strcmp(argv[i], "-r")) {
      opts->resizable = true;
    } else if (!strcmp(argv[i], "-s")) {
      opts->sync = PUGL_TRUE;
    } else if (!strcmp(argv[i], "-v")) {
      opts->verbose = true;
    } else {
      opts->help = true;
      logError("Unknown option: %s\n", argv[i]);
    }
  }

  *pargc -= i;
  *pargv += i;
  return st;
}

static inline PuglTestOptions
puglParseTestOptions(int* pargc, char*** pargv)
{
  PuglTestOptions opts = puglDefaultTestOptions();
  puglParseMoreTestOptions(&opts, pargc, pargv);
  return opts;
}

#endif // PUGLUTIL_TEST_UTILS_H
