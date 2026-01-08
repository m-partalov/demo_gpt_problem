#include "surf_font_loader.h"

#ifndef SQC_OBJECT_DISABLE_DRAWING
#include "implementation/FTGL/FTFace.h"
#endif

NAMESPACE_SURF

surf_font_content_ptr surf_font_loader::load_font(const char *name)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    FTFacePtr result(new FTFace());
    if (!load_font_file(name, result->get_data())) {
        return surf_font_content_ptr();
    }
    if (!result->load()) {
        return surf_font_content_ptr();
    }
    return result;
#else
    return surf_font_content_ptr();
#endif
}

END_NAMESPACE_SURF

