#pragma once

#include "surf_defs.h"

NAMESPACE_SURF

struct surf_font_content : public sstl::intrusive_ref_counter
{
    ~surf_font_content() override {}
};
typedef sstl::intrusive_ptr<surf_font_content> surf_font_content_ptr;

END_NAMESPACE_SURF
