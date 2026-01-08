//
//  surf_statistics_graph.h
//  Created by Rustam Ahtiamov on 09/07/2013.
//
//

#ifndef SURF_STATISTICS_GRAPH_H_
#define SURF_STATISTICS_GRAPH_H_

#include "surf_defs.h"
#include "sstl/sstl_time.h"

NAMESPACE_SURF

class surf_statistics_graph{
protected:
public:
    surf_statistics_graph();

    void init(size_t values_max_count, size_t height, surf_graphics_server& server);
    void set_max_value(surf_val max_value);
    void set_red_value(surf_val red_value);
    void add_value(surf_val value);
    void draw(surf_context_ptr ctx) const;
protected:
    std::vector<surf_val> m_values;
    
    surf_val        m_max_value;
    surf_val        m_red_value;
    surf_val        m_height;
    
    size_t          m_values_max_count;
    
    surf_image_ptr  m_empty_image;
};

END_NAMESPACE_SURF

#endif

