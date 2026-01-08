#ifndef SURF_MATERIAL_H
#define SURF_MATERIAL_H

#include "surf_defs.h"
#include <stdint.h>

NAMESPACE_SURF

class surf_material {
public:
    surf_material();
    static const surf_string mat_color_ambient ;
    static const surf_string mat_color_diffuse ;
    static const surf_string mat_color_emissive ;
    static const surf_string mat_color_specular ;
    static const surf_string mat_value_alphacheck ;
    static const surf_string mat_value_draw_two_side ;
    static const surf_string mat_value_vert_colors ;
    static const surf_string mat_value_disable_light ;
    static const surf_string mat_value_not_use_fog;
    static const surf_string mat_value_depth_offset;
    static const surf_string mat_value_priority;
    
    static const uint32_t mat_color_ambient_hash ;
    static const uint32_t mat_color_diffuse_hash ;
    static const uint32_t mat_color_emissive_hash ;
    static const uint32_t mat_value_alphacheck_hash ;
    static const uint32_t mat_value_draw_two_side_hash ;
    static const uint32_t mat_value_vert_colors_hash ;
    static const uint32_t mat_value_disable_light_hash ;
    static const uint32_t mat_value_not_use_fog_hash;
    static const uint32_t mat_value_depth_offset_hash;
    static const uint32_t mat_value_priority_hash;

    static const surf::surf_color default_diffuse;
    static const surf::surf_color default_ambient;
    static const surf::surf_color default_emissive;
    static const surf::surf_color default_specular;

    typedef std::map<surf_string,surf_color> colors_map;
    typedef std::map<surf_string,surf_val>  values_map;
    
    typedef std::map<uint32_t, surf_color> colors_hash_map;
    typedef std::map<uint32_t, surf_val>   values_hash_map;
    
    const surf_color* get_color(const char* name) const ;
    surf_val    get_value(const char* name) const ;
    const surf_color* get_color(const surf_string& name) const ;
    surf_val    get_value(const surf_string& name) const ;
    const surf_color* get_color(const uint32_t name_djb2_hash) const ;
    surf_val get_value(const uint32_t name_djb2_hash) const ;
    bool have_value(const surf_string& name) const ;
    bool have_value(const uint32_t name_hash) const ;
    
    void set_color(const surf_string& name, const surf_color& color);
    void set_value(const surf_string& name, const surf_val value);
    
    colors_hash_map::const_iterator hash_colors_begin()const {return m_hash_colors.begin();}
    values_hash_map::const_iterator hash_values_begin()const {return m_hash_values.begin();}
    colors_hash_map::const_iterator hash_colors_end()  const {return m_hash_colors.end();}
    values_hash_map::const_iterator hash_values_end()  const {return m_hash_values.end();}
    
    colors_map::const_iterator  colors_begin()  const {return m_colors.begin(); }
    values_map::const_iterator  values_begin()  const {return m_values.begin(); }
    colors_map::const_iterator  colors_end()    const {return m_colors.end(); }
    values_map::const_iterator  values_end()    const {return m_values.end(); }

    colors_map::const_iterator  colors_find(const surf_string& name) const {return m_colors.find(name);}
    values_map::const_iterator  values_find(const surf_string& name) const {return m_values.find(name);}

    void remove_value(const surf_string& name);
    
    void update();
    const surf_color& get_ambient_color() const { return m_ambient; }
    const surf_color& get_diffuse_color() const { return m_diffuse; }
    
    bool get_draw_two_side() const { return m_draw_two_side; }
    bool get_disable_lighting() const { return m_disable_lighting; }
    surf_val get_alpha_ref() const { return  m_alpha_ref; }
    bool use_fog() const { return m_use_fog; }
    surf_val get_depth_offset() const { return m_depth_offset; }
    surf_val get_priority() const { return m_priority; }
    void enable_blend();
    void disable_blend();
    bool is_blend_enable() const;
    
    bool get_vert_colors() const { return m_vert_colors; }
    
private:
    bool            m_blend_enable;
    colors_map      m_colors;
    values_map      m_values;
    colors_hash_map m_hash_colors;
    values_hash_map m_hash_values;
    surf_color      m_ambient;
    surf_color      m_diffuse;
    bool            m_draw_two_side;
    bool            m_vert_colors;
    bool            m_disable_lighting;
    surf_val        m_alpha_ref;
    bool            m_use_fog;
    surf_val        m_depth_offset;
    surf_val        m_priority;
};


inline const surf_color* surf_material::get_color(const uint32_t name_djb2_hash) const {
    colors_hash_map::const_iterator it = m_hash_colors.find(name_djb2_hash);
    if (it != m_hash_colors.end()) {
        return &it->second;
    }
    return 0;
}

inline surf_val    surf_material::get_value(const uint32_t name_djb2_hash) const {
    values_hash_map::const_iterator it = m_hash_values.find(name_djb2_hash);
    if (it != m_hash_values.end()) {
        return it->second;
    }
    return surf_val(0);
}

END_NAMESPACE_SURF

#endif // SURF_MATERIAL_H
