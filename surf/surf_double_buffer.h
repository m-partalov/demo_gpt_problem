#ifndef SURF_DOUBLE_BUFFER_H_
#define SURF_DOUBLE_BUFFER_H_

#include "surf_defs.h"
#include "surf_gl.h"

NAMESPACE_SURF

class surf_double_buffer
{
public:
    surf_double_buffer(float width, float height, float scale);
    
    inline  bool is_initialized() {return m_initialized; }
    bool initialize(surf_context_ptr ctx, bool depth, bool stencil, bool reduce_bpp);
    void bind(surf_context_ptr ctx,bool need_swap=true,bool no_clear=false);
    void unbind(surf_context_ptr ctx);

    void render_previous_target(surf_context_ptr ctx);
    void render_previous_target(surf_context_ptr ctx, const surf::surf_rect& to,
                                surf_draw_image_flags flags = 0);
    void render_previous_target(surf_context_ptr ctx, const surf::surf_rect& to,
                                const surf::surf_rect& from,surf_draw_image_flags flags = 0);
    
    //surf_rendertarget_ptr&  current_target();
    const surf_image_ptr&  previous_image();
    bool is_odd() const { return m_current_target; }
    surf::surf_rect get_rect() const;
    surf::surf_rect get_src_rect() const;
    surf::surf_nsize real_size() const;

    const surf_rendertarget_ptr& get_target() const;
    void set_use_two_targets(bool use) { m_two_targets = use; }
private:
    surf_rendertarget_ptr   m_render_target[2];
    surf_image_ptr          m_targets_images[2];
    size_t                  m_current_target;
    size_t                  m_previous_target;
    float                  m_width;
    float                  m_height;
    bool                    m_initialized;
    float                   m_scale;
    size_t  m_num_passes;
    bool                    m_two_targets;
};

typedef sstl::shared_ptr<surf_double_buffer> surf_double_buffer_ptr;

END_NAMESPACE_SURF

#endif

