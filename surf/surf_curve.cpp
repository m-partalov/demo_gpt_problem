#include "surf_curve.h"
#include "surf_context.h"

NAMESPACE_SURF

void surf_curve::clear() {
    data.clear();
    m_crnt = surf_point();
}
void surf_curve::move_to( surf_point const &point ) {
    m_crnt = point;
}

void surf_curve::line_to( surf_point const &point ) {
    data.push_back( m_crnt );
    data.push_back( point );
    m_crnt = point;
}

void surf_curve::offset( surf_point const &point ) {
    m_crnt += point;
    for( data_ctr::iterator i = data.begin(); i != data.end(); ++i ) {
        *i += point;
    }
}

void surf_curve::draw( surf_context_ptr ctx ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (data.size()<2) return;
    if (ctx) ctx->reset_to_2d();
    ctx->m_render_ctx->set_blend_enabled(true);
    ctx->m_render_ctx->draw_lines( data );
#endif
}

END_NAMESPACE_SURF
