// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#include "internal.h"

#include "types.h"

#include <pugl/pugl.h>

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static PuglPoint
make_point(const PuglCoord x, const PuglCoord y)
{
  const PuglPoint point = {x, y};
  return point;
}

bool
puglIsValidPosition(const int x, const int y)
{
  // INT16_MIN is a sentinel, INT16_MAX is impossible with non-zero size
  return x > INT16_MIN && x < INT16_MAX && y > INT16_MIN && y < INT16_MAX;
}

bool
puglIsValidSize(const unsigned width, const unsigned height)
{
  return width && height && width <= INT16_MAX && height <= INT16_MAX;
}

bool
puglIsValidArea(const PuglArea size)
{
  return size.width && size.height;
}

PuglPoint
puglGetInitialPosition(const PuglView* const view, const PuglArea size)
{
  if (view->lastConfigure.type == PUGL_CONFIGURE) {
    // Use the last configured frame
    return make_point(view->lastConfigure.x, view->lastConfigure.y);
  }

  const PuglPoint defaultPos = view->positionHints[PUGL_DEFAULT_POSITION];
  if (puglIsValidPosition(defaultPos.x, defaultPos.y)) {
    // Use the default position hint set by the application
    return make_point(defaultPos.x, defaultPos.y);
  }

  if (view->parent) {
    // Default to the top/left origin of the parent
    return make_point(0, 0);
  }

  // Center frame on a transient ancestor, or failing that, the screen
  const PuglPoint center = puglGetAncestorCenter(view);
  const PuglPoint pos    = {(PuglCoord)(center.x - (size.width / 2)),
                            (PuglCoord)(center.y - (size.height / 2))};
  return pos;
}

void
puglEnsureHint(PuglView* const view, const PuglViewHint hint, const int value)
{
  if (view->hints[hint] == PUGL_DONT_CARE) {
    view->hints[hint] = value;
  }
}

PuglStatus
puglSetBlob(PuglBlob* const dest, const void* const data, const size_t len)
{
  if (data) {
    void* const newData = realloc(dest->data, len + 1);
    if (!newData) {
      free(dest->data);
      dest->len = 0;
      return PUGL_NO_MEMORY;
    }

    memcpy(newData, data, len);
    ((char*)newData)[len] = 0;

    dest->len  = len;
    dest->data = newData;
  } else {
    dest->len  = 0;
    dest->data = NULL;
  }

  return PUGL_SUCCESS;
}

PuglStatus
puglSetString(char** dest, const char* string)
{
  if (*dest != string) {
    const size_t len = string ? strlen(string) : 0U;
    if (!len) {
      free(*dest);
      *dest = NULL;
      return PUGL_SUCCESS;
    }

    char* const new_dest = (char*)realloc(*dest, len + 1U);
    if (!new_dest) {
      return PUGL_NO_MEMORY;
    }

    *dest = new_dest;
    memcpy(*dest, string, len + 1U);
  }

  return PUGL_SUCCESS;
}

PuglStatus
puglStoreSizeHint(PuglView* const    view,
                  const PuglSizeHint hint,
                  const unsigned     width,
                  const unsigned     height)
{
  if (view->world->state == PUGL_WORLD_EXPOSING) {
    return PUGL_BAD_CALL;
  }

  if (!puglIsValidSize(width, height)) {
    return PUGL_BAD_PARAMETER;
  }

  view->sizeHints[hint].width  = (PuglSpan)width;
  view->sizeHints[hint].height = (PuglSpan)height;
  return PUGL_SUCCESS;
}

uint32_t
puglDecodeUTF8(const uint8_t* buf)
{
#define FAIL_IF(cond) \
  do {                \
    if (cond)         \
      return 0xFFFD;  \
  } while (0)

  // http://en.wikipedia.org/wiki/UTF-8

  if (buf[0] < 0x80) {
    return buf[0];
  }

  if (buf[0] < 0xC2) {
    return 0xFFFD;
  }

  if (buf[0] < 0xE0) {
    FAIL_IF((buf[1] & 0xC0U) != 0x80);
    return ((uint32_t)buf[0] << 6U) + buf[1] - 0x3080U;
  }

  if (buf[0] < 0xF0) {
    FAIL_IF((buf[1] & 0xC0U) != 0x80);
    FAIL_IF(buf[0] == 0xE0 && buf[1] < 0xA0);
    FAIL_IF((buf[2] & 0xC0U) != 0x80);
    return ((uint32_t)buf[0] << 12U) + //
           ((uint32_t)buf[1] << 6U) +  //
           ((uint32_t)buf[2] - 0xE2080U);
  }

  if (buf[0] < 0xF5) {
    FAIL_IF((buf[1] & 0xC0U) != 0x80);
    FAIL_IF(buf[0] == 0xF0 && buf[1] < 0x90);
    FAIL_IF(buf[0] == 0xF4 && buf[1] >= 0x90);
    FAIL_IF((buf[2] & 0xC0U) != 0x80U);
    FAIL_IF((buf[3] & 0xC0U) != 0x80U);
    return (((uint32_t)buf[0] << 18U) + //
            ((uint32_t)buf[1] << 12U) + //
            ((uint32_t)buf[2] << 6U) +  //
            ((uint32_t)buf[3] - 0x3C82080U));
  }

  return 0xFFFD;
}

PuglMods
puglFilterMods(const PuglMods state, const PuglKey key)
{
  const PuglMods mask =
    (key == PUGL_KEY_SHIFT_L || key == PUGL_KEY_SHIFT_R)
      ? ((PuglMods)PUGL_MOD_SHIFT)
    : (key == PUGL_KEY_CTRL_L || key == PUGL_KEY_CTRL_R)
      ? ((PuglMods)PUGL_MOD_CTRL)
    : (key == PUGL_KEY_ALT_L || key == PUGL_KEY_ALT_R)
      ? ((PuglMods)PUGL_MOD_ALT)
    : (key == PUGL_KEY_SUPER_L || key == PUGL_KEY_SUPER_R)
      ? ((PuglMods)PUGL_MOD_SUPER)
    : (key == PUGL_KEY_NUM_LOCK)    ? ((PuglMods)PUGL_MOD_NUM_LOCK)
    : (key == PUGL_KEY_SCROLL_LOCK) ? ((PuglMods)PUGL_MOD_SCROLL_LOCK)
    : (key == PUGL_KEY_CAPS_LOCK)   ? ((PuglMods)PUGL_MOD_CAPS_LOCK)
                                    : (PuglMods)0U;

  return state & ~mask;
}

PuglStatus
puglPreRealize(PuglView* const view)
{
  // Ensure that a backend with at least an attach method has been set
  if (!view->backend || !view->backend->attach) {
    return PUGL_BAD_BACKEND;
  }

  // Ensure that the view has an event handler
  if (!view->eventFunc) {
    return PUGL_BAD_CONFIGURATION;
  }

  // Ensure that the default size is set to a valid size
  if (!puglIsValidArea(view->sizeHints[PUGL_DEFAULT_SIZE])) {
    return PUGL_BAD_CONFIGURATION;
  }

  // Set the default size if the view hasn't been configured yet
  // This way code can always use lastConfigure as the "current" size
  if (!view->lastConfigure.type) {
    view->lastConfigure.width  = view->sizeHints[PUGL_DEFAULT_SIZE].width;
    view->lastConfigure.height = view->sizeHints[PUGL_DEFAULT_SIZE].height;
  }

  return (view->world->state == PUGL_WORLD_EXPOSING) ? PUGL_BAD_CALL
                                                     : PUGL_SUCCESS;
}

PuglStatus
puglPreObscureRegion(const PuglView* const view,
                     const int             x,
                     const int             y,
                     const unsigned        width,
                     const unsigned        height)
{
  if (view->world->state == PUGL_WORLD_EXPOSING) {
    return PUGL_BAD_CALL; // Attempt to obscure while exposing
  }

  const PuglArea size = {view->lastConfigure.width, view->lastConfigure.height};
  if (!width || !height || x > size.width || y > size.height) {
    return PUGL_BAD_PARAMETER; // Parameters won't obscure anything
  }

  return PUGL_SUCCESS;
}

PuglStatus
puglDispatchSimpleEvent(PuglView* view, const PuglEventType type)
{
  assert(type == PUGL_REALIZE || type == PUGL_UNREALIZE ||
         type == PUGL_UPDATE || type == PUGL_BLANK || type == PUGL_FLUSH ||
         type == PUGL_CLOSE || type == PUGL_LOOP_ENTER ||
         type == PUGL_LOOP_LEAVE);

  const PuglEvent event = {{type, 0U}};
  return puglDispatchEvent(view, &event);
}

static bool
configureChanged(const PuglConfigureEvent* const last,
                 const PuglConfigureEvent* const next)
{
  return (last->type != PUGL_CONFIGURE ||
          (last->x != next->x || last->y != next->y) ||
          (last->width != next->width || last->height != next->height) ||
          last->style != next->style || fabs(last->scale - next->scale) > 1e-9);
}

static void
trackConfigure(PuglView* const view, const PuglConfigureEvent* const configure)
{
  const PuglArea  size = view->sizeHints[PUGL_CURRENT_SIZE];
  const PuglPoint pos  = view->positionHints[PUGL_CURRENT_POSITION];

  // Reset stale "current" size or position hints overrides

  if (puglIsValidSize(size.width, size.height) &&
      (configure->width != size.width || configure->height != size.height)) {
    view->sizeHints[PUGL_CURRENT_SIZE].width  = 0;
    view->sizeHints[PUGL_CURRENT_SIZE].height = 0;
  }

  if (puglIsValidPosition(pos.x, pos.y) &&
      (configure->x != pos.x || configure->y != pos.y)) {
    view->positionHints[PUGL_CURRENT_POSITION].x = 0;
    view->positionHints[PUGL_CURRENT_POSITION].y = 0;
  }

  view->lastConfigure = *configure;
}

PuglStatus
puglDispatchEvent(PuglView* view, const PuglEvent* event)
{
  PuglStatus st0 = PUGL_SUCCESS;
  PuglStatus st1 = PUGL_SUCCESS;

  if (event->type == PUGL_REALIZE) {
    assert(view->stage == PUGL_VIEW_STAGE_ALLOCATED);
    if (!(st0 = view->backend->enter(view, false))) {
      st0 = view->eventFunc(view, event);
      st1 = view->backend->leave(view, false);
    }
    view->stage = PUGL_VIEW_STAGE_REALIZED;

  } else if (event->type == PUGL_UNREALIZE) {
    assert(view->stage >= PUGL_VIEW_STAGE_REALIZED);
    if (!(st0 = view->backend->enter(view, false))) {
      st0 = view->eventFunc(view, event);
      st1 = view->backend->leave(view, false);
    }
    view->stage = PUGL_VIEW_STAGE_ALLOCATED;

  } else if (event->type == PUGL_CONFIGURE) {
    if (configureChanged(&view->lastConfigure, &event->configure)) {
      const PuglViewStage oldStage = view->stage;
      view->stage                  = PUGL_VIEW_STAGE_CONFIGURING;
      st0                          = view->eventFunc(view, event);
      view->stage                  = oldStage;
      trackConfigure(view, &event->configure);
    }
    if (view->stage == PUGL_VIEW_STAGE_REALIZED) {
      view->stage = PUGL_VIEW_STAGE_CONFIGURED;
    }

  } else if (event->type == PUGL_BLANK) {
    assert(view->stage == PUGL_VIEW_STAGE_CONFIGURED);
    if (!(st0 = view->backend->enter(view, true))) {
      st0         = view->eventFunc(view, event);
      view->stage = PUGL_VIEW_STAGE_BLANKED;
    }

  } else if (event->type == PUGL_DAMAGE) {
    assert(view->stage == PUGL_VIEW_STAGE_BLANKED);
    if (!(st0 = view->eventFunc(view, event))) {
      st0 = view->backend->expose(view, &event->damage);
    }

  } else if (event->type == PUGL_EXPOSE) {
    assert(view->stage == PUGL_VIEW_STAGE_BLANKED);
    st0 = view->eventFunc(view, event);

  } else if (event->type == PUGL_FLUSH) {
    assert(view->stage == PUGL_VIEW_STAGE_BLANKED);
    st0         = view->backend->leave(view, true);
    st1         = view->eventFunc(view, event);
    view->stage = PUGL_VIEW_STAGE_CONFIGURED;

  } else if (event->type) {
    st0 = view->eventFunc(view, event);
    if (event->type == PUGL_CLOSE) {
      view->closed = true;
    }
  }

  return st0 ? st0 : st1;
}
