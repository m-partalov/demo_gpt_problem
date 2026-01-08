#ifndef SURF_GRADIENT_RECT_H
#define SURF_GRADIENT_RECT_H

#include "surf/surf_gl.h"

NAMESPACE_SURF


class surf_gradient_rect : public surf_object {
public:
    surf_gradient_rect();

    void create(surf_graphics_server&);

    void draw( surf_context_ptr ctx, surf_rect const &rect ) ;

    void set_colors(const surf::surf_color* colors, std::size_t count);

    void update(int gradient_aproximation_count, const surf_val& interpolation_balance, int pair_exclusion = -1);
    
    void set_horizontal(bool flag);
    
    static surf_color interpolate_lin(const surf_color& color1, const surf_color& color2, const surf_val& progress);
    static surf_color interpolate_cos(const surf_color& color1, const surf_color& color2, const surf_val& progress);
    static surf_color interpolate_lincos(const surf_color& color1, const surf_color& color2, const surf_val& progress, const surf_val& balance);
    static surf_color interpolate_bezie(const surf_color& color1, const surf_color& color2, const surf_val& progress, const surf_val& balance);
    
private:
    surf_image_ptr m_image;
    surf_image_points m_points;
    const surf_color* m_colors;
    std::size_t m_count;
    std::vector<surf_image_corners_color> m_corners_colors;
    bool m_is_horizontal;
};

END_NAMESPACE_SURF

#endif // SURF_GRADIENT_RECT_H
