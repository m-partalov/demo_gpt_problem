#include "surf_curve3d.h"
#include "surf_gl.h"
#include "implementation/surf_render_interface.h"

NAMESPACE_SURF

void surf_curve3d::clear() {
    data.clear();
    m_crnt = surf_vector3();
}
void surf_curve3d::move_to( surf_vector3 const &point ) {
    m_crnt = point;
}

void surf_curve3d::line_to( surf_vector3 const &point ) {
    data.push_back( m_crnt );
    data.push_back( point );
    m_crnt = point;
}

void surf_curve3d::offset( surf_vector3 const &point ) {
    m_crnt += point;
    for( data_ctr::iterator i = data.begin(); i != data.end(); ++i ) {
        *i += point;
    }
}




void surf_curve3d::draw( surf_context_ptr ctx ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->reset_to_2d();
    ctx->m_render_ctx->set_blend_enabled(true);
    ctx->m_render_ctx->draw_lines_3d( data );
#endif
}

END_NAMESPACE_SURF
