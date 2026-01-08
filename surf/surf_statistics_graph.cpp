//
//  surf_statistics_graph.cpp
//  Created by Rustam Ahtiamov on 09/07/2013.
//
//

#include "surf_statistics_graph.h"

#include "surf_gl.h"

NAMESPACE_SURF

surf_statistics_graph::surf_statistics_graph(){
    m_values_max_count = 60;
    m_max_value = 60.0f;
    m_red_value = 5.0;
    m_height = 60.0f;
}

void surf_statistics_graph::init(size_t values_max_count, size_t height, surf_graphics_server& server){
    m_values.reserve(values_max_count);
    m_height = height;
    m_values_max_count = values_max_count;
    m_max_value = 60.0;
    m_empty_image = server.get_empty_image();
}

void surf_statistics_graph::set_max_value(surf_val max_value){
    m_max_value = max_value;
}

void surf_statistics_graph::set_red_value(surf_val red_value){
    m_red_value = red_value;
}

void surf_statistics_graph::add_value(surf_val value){
    if (m_values.size() >= m_values_max_count ) {
        m_values.erase(m_values.begin());
    }
    m_values.push_back(value);
}

void surf_statistics_graph::draw(surf_context_ptr ctx) const{
    if (!m_empty_image) return;
    surf_transform tr = ctx->get_transform();
    ctx->set_transform( tr.scaled(1.0, m_height / m_max_value) );
    surf_color clr = ctx->get_color();
    ctx->set_color(clr*surf_color(0,0,0,0.5));
    m_empty_image->draw(ctx, surf_rect(0,0,m_values_max_count,m_max_value) );
    ctx->set_color(clr*surf_color(1,0,0,0.5));
    m_empty_image->draw(ctx, surf_rect(0,m_red_value,m_values_max_count,m_max_value/m_height) );
    size_t x = 0;
    if (m_values_max_count > m_values.size()) {
        x = m_values_max_count - m_values.size();
    }
    bool up = false;
    surf_color red_color = clr*surf_color(1,0,0,0.95);
    surf_color green_color = clr*surf_color(0,1,0,0.95);
    ctx->set_color(red_color);
    for (size_t i=0;i<m_values.size();++i) {
        surf_val v = m_values[i];
        if (v>m_max_value) {
            v = m_max_value;
        }
        bool green = v > m_red_value;
        if (green!=up) {
            ctx->set_color(green ? green_color : red_color);
            up = green;
        }
        if (green) {
            m_empty_image->draw(ctx, surf_rect(x,m_red_value,1,v-m_red_value));
        } else {
            m_empty_image->draw(ctx, surf_rect(x,v,1,m_red_value-v));
        }
        ++x;
    }
    ctx->set_transform(tr);
    ctx->set_color(clr);
}


END_NAMESPACE_SURF
