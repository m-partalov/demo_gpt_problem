#include "surf_gradient_rect.h"

NAMESPACE_SURF

surf_gradient_rect::surf_gradient_rect()
: m_image()
, m_points()
, m_corners_colors()
, m_colors(NULL)
, m_count(0)
, m_is_horizontal(false)
{
}

void surf_gradient_rect::create(surf_graphics_server &graphics_server) {
    m_image = graphics_server.get_empty_image();
}

void surf_gradient_rect::draw(surf_context_ptr ctx, const surf_rect &rect)
{
    std::size_t count = m_corners_colors.size();
    
    surf_size size;
    if(m_is_horizontal)
        size = surf_size(rect.cx / m_corners_colors.size(), rect.cy);
    else
        size = surf_size(rect.cx, rect.cy / m_corners_colors.size());
    
    

    for (std::size_t i = 0; i < m_corners_colors.size(); ++i)
    {
        if(m_is_horizontal)
            m_image->draw(ctx,
                          surf_rect(std::ceil(rect.x + i * std::ceil(size.cx)),
                                    rect.y,
                                    std::ceil(size.cx),
                                    size.cy),
                          surf_rect(),
                          m_corners_colors[i]);
        else
            m_image->draw(ctx,
                          surf_rect(rect.x,
                                    std::floor(rect.y + rect.cy - (i+1)*rect.cy / count) ,
                                    rect.cx,
                                    std::ceil(rect.cy / count)),
                          surf_rect(),
                          m_corners_colors[i]);

    }
}

surf_color surf_gradient_rect::interpolate_lin(const surf_color& color1, const surf_color& color2, const surf_val& progress)
{
    const surf_val& f = progress;
    
    const surf_val& r = color1.r * (1.f-f) + color2.r * f;
    const surf_val& g = color1.g * (1.f-f) + color2.g * f;
    const surf_val& b = color1.b * (1.f-f) + color2.b * f;
    const surf_val& a = color1.a * (1.f-f) + color2.a * f;
    
    
    return surf_color(r, g, b, a);
}

surf_color surf_gradient_rect::interpolate_cos(const surf_color& color1, const surf_color& color2, const surf_val& progress)
{
    const surf_val& ft = progress * 3.1415927f;
    const surf_val& f = 0.5f * (1.f - std::cos(ft));
    
    const surf_val& r = color1.r * (1.f-f) + color2.r * f;
    const surf_val& g = color1.g * (1.f-f) + color2.g * f;
    const surf_val& b = color1.b * (1.f-f) + color2.b * f;
    const surf_val& a = color1.a * (1.f-f) + color2.a * f;
    
    
    return surf_color(r, g, b, a);
}

surf_color surf_gradient_rect::interpolate_lincos(const surf_color& color1, const surf_color& color2, const surf_val& progress, const surf_val& balance)
{
    const surf_color& one=interpolate_lin(color1, color2, progress);
    const surf_color& two=interpolate_cos(color1, color2, progress);
    
    const surf_val& r = (1.f-balance)*one.r + balance*two.r;
    const surf_val& g = (1.f-balance)*one.g + balance*two.g;
    const surf_val& b = (1.f-balance)*one.b + balance*two.b;
    const surf_val& a = (1.f-balance)*one.a + balance*two.a;
    
    return surf_color(r, g, b, a);
}

surf_color surf_gradient_rect::interpolate_bezie(const surf_color& color1, const surf_color& color2, const surf_val& progress, const surf_val& balance)
{
    const surf_val& t = progress;
    
    const surf_val& P1 = balance;
    const surf_val& P2 = (1.f-balance);
    const surf_val& P3 = 1.f;
    
    const surf_val& f = 3*t*std::pow(1.f-t, 2)*P1+3*std::pow(t, 2)*(1.f-t)*P2+std::pow(t, 3)*P3;
    
    const surf_val& r = color1.r * (1.f-f) + color2.r * f;
    const surf_val& g = color1.g * (1.f-f) + color2.g * f;
    const surf_val& b = color1.b * (1.f-f) + color2.b * f;
    const surf_val& a = color1.a * (1.f-f) + color2.a * f;
    
    return surf_color(r, g, b, a);
}

void surf_gradient_rect::set_colors(const surf::surf_color* colors, std::size_t count)
{
    m_colors=colors;
    m_count=count;
}

void surf_gradient_rect::update(int gradient_aproximation_count, const surf_val& interpolation_balance, int pair_exclusion)
{
    surf_color_vector colors;

    {
        surf_color color_prev;
        surf_color color_curr;
     
        int pair_index = 0;
        bool valid_pair=false;
        for(std::size_t index = 0; index< m_count; ++index)
        {
            
            color_prev=color_curr;
            color_curr = m_colors[index];
            
            if(valid_pair)
            {
                if(pair_index==pair_exclusion)
                {
                    //nothing to do - this is the exclusion
                }
                else
                {
                    for(int i=0; i<gradient_aproximation_count; ++i)
                    {
                        const surf_val& progress = surf_val(1+i)/(1+gradient_aproximation_count);
                        
                        const surf_color& interpolated = interpolate_lincos(color_prev, color_curr, progress, interpolation_balance);
                        
                        colors.push_back(interpolated);
                    }
                    
                    colors.push_back(color_curr);
                }
                
                ++pair_index;
            }
            else
            {
                colors.push_back(color_curr);
                valid_pair=true;
            }
        }
    }

    {
        m_corners_colors.clear();
        
        surf_color color_prev;
        surf_color color_curr;
        
        bool valid_pair=false;
        for(surf_color_vector::const_iterator it = colors.begin(); it!= colors.end(); ++it)
        {
            color_prev=color_curr;
            color_curr = *it;
            
            if(valid_pair)
            {
                surf_image_corners_color prev_curr;
                
                if(m_is_horizontal){
                    prev_curr[0] = color_prev;             prev_curr[2] = color_curr;
                    prev_curr[1] = color_prev;             prev_curr[3] = color_curr;
                }
                else{
                    prev_curr[0] = color_prev;             prev_curr[2] = color_prev;
                    prev_curr[1] = color_curr;             prev_curr[3] = color_curr;
                }
                m_corners_colors.push_back(prev_curr);
            }
            else
            {
                valid_pair=true;
            }
        }
    }
}

void surf_gradient_rect::set_horizontal(bool flag) {
    m_is_horizontal = flag;
}

END_NAMESPACE_SURF
