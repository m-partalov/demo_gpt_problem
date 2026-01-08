#pragma once

#include "surf_defs.h"

NAMESPACE_SURF

class surf_context_state {
    friend class surf_context;
public:
    surf_context_state()
        : color(1.,1.,1.,1.) {
  }
protected:
    surf_color      color;
    surf_transform  transform;
    bool            clip_enabled;
    surf_rect       clip_rect;
};

END_NAMESPACE_SURF
