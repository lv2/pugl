// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef PUGLUTIL_LOOP_TRACKER_H
#define PUGLUTIL_LOOP_TRACKER_H

#include <puglutil/strings.h>
#include <puglutil/test_utils.h>
#include <traje/traje.h>

#include <pugl/pugl.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
   Main loop and event tracker for demo programs.

   The implementation assumes that the world handle points to this (probably as
   the first member of some application struct), and will explode otherwise.
*/
typedef struct {
  TrajeTracer* tracer;         ///< Performance tracer
  double       lastReportTime; ///< Time of last report
  unsigned     numLoopsSince;  ///< Loop iterations since last report
  unsigned     numFramesSince; ///< Frames drawn since last report
} PuglLoopTracker;

static inline void
puglTrackerInit(PuglLoopTracker* const tracker, const char* const name)
{
  const size_t nameLen  = strlen(name);
  char* const  filename = (char*)calloc(nameLen + 6, 1);
  if (filename) {
    memcpy(filename, name, nameLen); // NOLINT(*-not-null-terminated-result)
    memcpy(filename + nameLen, ".json", 6);
    tracker->tracer = traje_tracer_new(name, "main", filename, 128);
    free(filename);
  }
}

static inline void
puglTrackerDestroy(PuglLoopTracker* const tracker)
{
  traje_tracer_free(tracker->tracer);
  tracker->tracer = NULL;
}

static inline void
puglTrackViewEventBegin(PuglView* const        view,
                        const char* const      prefix,
                        const PuglEvent* const event,
                        const bool             verbose)
{
  PuglWorld* const       world   = puglGetWorld(view);
  PuglLoopTracker* const tracker = (PuglLoopTracker*)puglGetWorldHandle(world);

  printEvent(event, prefix, verbose);

  if (event->type == PUGL_FLUSH) {
    ++tracker->numFramesSince;
  }

  if (tracker->tracer) {
    traje_begin(tracker->tracer, puglEventTypeName(event->type));
  }
}

static inline void
puglTrackViewEventEnd(PuglView* const view, const PuglEvent* const event)
{
  PuglWorld* const       world   = puglGetWorld(view);
  PuglLoopTracker* const tracker = (PuglLoopTracker*)puglGetWorldHandle(world);

  if (tracker->tracer) {
    traje_end(tracker->tracer, puglEventTypeName(event->type));
  }
}

static inline PuglStatus
puglTrackWorldEvent(PuglWorld* const world, const PuglEvent* const event)
{
  PuglLoopTracker* const tracker = (PuglLoopTracker*)puglGetWorldHandle(world);
  const double           now     = puglGetTime(world);

  if (event->type == PUGL_UPDATE_BEGIN) {
    if (tracker->tracer) {
      traje_begin(tracker->tracer, "loop");
    }

  } else if (event->type == PUGL_UPDATE_END) {
    ++tracker->numLoopsSince;
    if (tracker->tracer) {
      traje_end(tracker->tracer, "loop");
      traje_flush(tracker->tracer);
    }

    if (now > tracker->lastReportTime + 5.0) {
      const double elapsed = (now - tracker->lastReportTime);
      fprintf(stderr,
              "FPS: %.2f (%u frames) TPS: %.2f (%u ticks) / %.2f s\n",
              tracker->numFramesSince / elapsed,
              tracker->numFramesSince,
              (double)tracker->numLoopsSince / elapsed,
              tracker->numLoopsSince,
              elapsed);

      tracker->lastReportTime = now;
      tracker->numLoopsSince  = 0;
      tracker->numFramesSince = 0;
    }
  }

  return PUGL_SUCCESS;
}

#endif // PUGLUTIL_LOOP_TRACKER_H
