#include "surf_material.h"
#include "sstl/sstl_hash.h"

NAMESPACE_SURF

const surf_string surf_material::mat_color_ambient       = "mAmbient";
const surf_string surf_material::mat_color_diffuse       = "mDiffuse";
const surf_string surf_material::mat_color_emissive      = "mEmissive";
const surf_string surf_material::mat_color_specular      = "mSpecular";
const surf_string surf_material::mat_value_alphacheck    = "mAlphaCheck";
const surf_string surf_material::mat_value_draw_two_side = "mDrawTwoSide";
const surf_string surf_material::mat_value_vert_colors = "export_with_color_attr";
const surf_string surf_material::mat_value_disable_light = "mDisableLight";
const surf_string surf_material::mat_value_not_use_fog = "mDisableFog";
const surf_string surf_material::mat_value_depth_offset = "mDepthOffset";
const surf_string surf_material::mat_value_priority = "mPriority";

const uint32_t surf_material::mat_color_ambient_hash        = sstl::djb2_hash(mat_color_ambient.c_str());
const uint32_t surf_material::mat_color_diffuse_hash        = sstl::djb2_hash(mat_color_diffuse.c_str());
const uint32_t surf_material::mat_color_emissive_hash       = sstl::djb2_hash(mat_color_emissive.c_str());
const uint32_t surf_material::mat_value_alphacheck_hash     = sstl::djb2_hash(mat_value_alphacheck.c_str());
const uint32_t surf_material::mat_value_draw_two_side_hash  = sstl::djb2_hash(mat_value_draw_two_side.c_str());
const uint32_t surf_material::mat_value_vert_colors_hash  = sstl::djb2_hash(mat_value_vert_colors.c_str());
const uint32_t surf_material::mat_value_disable_light_hash  = sstl::djb2_hash(mat_value_disable_light.c_str());
const uint32_t surf_material::mat_value_not_use_fog_hash  = sstl::djb2_hash(mat_value_not_use_fog.c_str());
const uint32_t surf_material::mat_value_depth_offset_hash   = sstl::djb2_hash(mat_value_depth_offset.c_str());
const uint32_t surf_material::mat_value_priority_hash   = sstl::djb2_hash(mat_value_priority.c_str());

const surf::surf_color surf_material::default_diffuse = surf::surf_color(0,0,0,1);
const surf::surf_color surf_material::default_specular = surf::surf_color(0,0,0,1);
const surf::surf_color surf_material::default_ambient = surf::surf_color(1,1,1,1);
const surf::surf_color surf_material::default_emissive = surf::surf_color(1,1,1,1);

surf_material::surf_material() : m_diffuse(default_diffuse)
,m_ambient(default_ambient)
,m_draw_two_side(false)
,m_vert_colors(false)
,m_disable_lighting(false)
,m_alpha_ref(0.0f)
,m_use_fog(true)
,m_depth_offset(0.0f)
,m_blend_enable(false)
,m_priority(0.0f)
{
    
}

void surf_material::enable_blend()
{
    m_blend_enable = true;
}

void surf_material::disable_blend()
{
    m_blend_enable = false;
}

bool surf_material::is_blend_enable() const
{
    return m_blend_enable;
}

void surf_material::set_color(const surf::surf_string& name, const surf::surf_color& color) {
    m_colors[name] = color;
    m_hash_colors[sstl::djb2_hash(name.c_str())] = color;
}

void surf_material::set_value(const surf::surf_string& name, const surf::surf_val value){
    m_values[name] = value;
    m_hash_values[sstl::djb2_hash(name.c_str())] = value;
}

const surf::surf_color* surf_material::get_color(const char* name) const {
    colors_map::const_iterator it = m_colors.find(name);
    if (it != m_colors.end()) {
        return &it->second;
    }
    return 0;
}

surf_val surf_material::get_value(const char* name) const{
    values_map::const_iterator it = m_values.find(name);
    if (it != m_values.end()) {
        return it->second;
    }
    return surf_val(0);
}

const surf::surf_color* surf_material::get_color(const surf_string& name) const {
    colors_map::const_iterator it = m_colors.find(name);
    if (it != m_colors.end()) {
        return &it->second;
    }
    return 0;
}

surf_val surf_material::get_value(const surf_string& name) const{
    values_map::const_iterator it = m_values.find(name);
    if (it != m_values.end()) {
        return it->second;
    }
    return surf_val(0);
}



bool surf_material::have_value(const surf_string& name) const {
    return m_values.find(name)!=m_values.end();
}
bool surf_material::have_value(const uint32_t name_hash) const {
    return m_hash_values.find(name_hash)!=m_hash_values.end();
}

void surf_material::remove_value(const surf_string& name) {
    uint32_t hash = sstl::djb2_hash(name.c_str());
    {
        values_hash_map::iterator it = m_hash_values.find(hash);
        if (it != m_hash_values.end()) {
            m_hash_values.erase(it);
        }
    }
    {
        colors_hash_map::iterator it = m_hash_colors.find(hash);
        if (it!=m_hash_colors.end()) {
            m_hash_colors.erase(it);
        }
    }
    {
        values_map::iterator it = m_values.find(name);
        if (it!=m_values.end()) {
            m_values.erase(it);
        }
    }
    {
        colors_map::iterator it = m_colors.find(name);
        if (it!=m_colors.end()) {
            m_colors.erase(it);
        }
    }
}



void surf_material::update() {
    const surf::surf_color* cAmbient = this->get_color(mat_color_ambient_hash);
    const surf::surf_color* cDiffuse = this->get_color(mat_color_diffuse_hash);
    surf::surf_color ambient = cAmbient ? *cAmbient : default_ambient;
    const surf::surf_color* cEmissive = this->get_color(mat_color_emissive_hash);
    if (cEmissive) {
        ambient *= (*cEmissive);
    }
    if (!cDiffuse) {
        cDiffuse = &default_diffuse;
    }

    m_ambient = ambient;
    m_diffuse = *cDiffuse;
    
    m_disable_lighting = have_value(mat_value_disable_light_hash);

    m_draw_two_side = have_value(mat_value_draw_two_side_hash);

    m_vert_colors = have_value(mat_value_vert_colors_hash);
    
    m_alpha_ref = get_value(mat_value_alphacheck_hash);
    
    m_use_fog = !have_value(mat_value_not_use_fog_hash);

    m_depth_offset = get_value(mat_value_depth_offset_hash);

    m_priority = get_value(mat_value_priority_hash);
}

END_NAMESPACE_SURF
