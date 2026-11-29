// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef PUGL_SRC_STUB_H
#define PUGL_SRC_STUB_H

#include <pugl/attributes.h>
#include <pugl/pugl.h>

#include <stdbool.h>
#include <stddef.h>

PUGL_BEGIN_DECLS

static inline PuglStatus
puglStubAttach(PuglView* const view)
{
  (void)view;
  return PUGL_SUCCESS;
}

static inline void
puglStubDetach(PuglView* const view)
{
  (void)view;
}

static inline PuglStatus
puglStubCreate(PuglView* const view)
{
  (void)view;
  return PUGL_SUCCESS;
}

static inline void
puglStubDestroy(PuglView* const view)
{
  (void)view;
}

static inline PuglStatus
puglStubEnter(PuglView* const view, const bool expose)
{
  (void)view;
  (void)expose;
  return PUGL_SUCCESS;
}

static inline PuglStatus
puglStubDamage(PuglView* const view, const PuglDamageEvent* const damage)
{
  (void)view;
  (void)damage;
  return PUGL_SUCCESS;
}

static inline PuglStatus
puglStubLeave(PuglView* const view, const bool expose)
{
  (void)view;
  (void)expose;
  return PUGL_SUCCESS;
}

static inline void*
puglStubGetContext(PuglView* const view)
{
  (void)view;
  return NULL;
}

PUGL_END_DECLS

#endif // PUGL_SRC_STUB_H
