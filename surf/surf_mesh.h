//
//  surf_mesh.h
//  West3D
//
//  Created by Andrey Kunitsyn on 4/2/13.
//
//

#ifndef __West3D__surf_mesh__
#define __West3D__surf_mesh__

#include "surf_defs.h"
#include "surf_vector3.h"

NAMESPACE_SURF

enum surf_mesh_auto_orientation {
    mesh_auto_orientation_none,
    mesh_auto_orientation_rotate_z
};

class surf_mesh : public surf_object {
public:
    explicit surf_mesh(const surf_string& name);
    ~surf_mesh() override;

    const surf_string& get_name() const { return m_name; }

    bool    is_valid() const ;
    virtual void    set_buffer( const surf_vbuffer_ptr& buf );
    virtual void    set_buffer( const surf_ibuffer_ptr& buf );
    
    void    render(surf_context_ptr ctx, const surf_vector3& pos ) ;
    virtual void    render(surf_context_ptr ctx, const surf_matrix4x4& pos )  = 0;

    size_t  get_memory_usage() const ;
    void    set_texture( const surf_image_ptr& tex );

    const surf::surf_image_ptr&  get_texture() const  { return m_texture; }
    const surf_vbuffer_ptr& get_vbuffer() const  { return m_vbuffer; }
    const surf_ibuffer_ptr& get_ibuffer() const  { return m_ibuffer; }

    void    set_auto_orientation( surf_mesh_auto_orientation ao ) { m_auto_orientation = ao; }
    surf_mesh_auto_orientation  get_auto_orientation() const { return m_auto_orientation; }
    
    void    set_offset( const surf_vector3& o) { m_offset = o; }
    const surf_vector3& get_offset() const { return m_offset; }
    
    //const surf_string& get_name() const  {return m_name;}

    virtual surf_mesh_ptr clone() const = 0;
protected:
    surf_string   m_name;
    surf_vbuffer_ptr    m_vbuffer;
    surf_ibuffer_ptr    m_ibuffer;
    surf_image_ptr      m_texture;
    surf_vector3        m_offset;
    surf_mesh_auto_orientation  m_auto_orientation;
};

END_NAMESPACE_SURF

#endif /* defined(__West3D__surf_mesh__) */
