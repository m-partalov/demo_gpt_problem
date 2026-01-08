#ifndef SURF_CURVE3D_H
#define SURF_CURVE3D_H

#include "surf_vector3.h"

NAMESPACE_SURF

class surf_curve3d : public surf_object {
public:
    void clear();

    void move_to( surf_vector3 const &point );
    void move_to( surf_val x, surf_val y, surf_val z ) { move_to(surf_vector3(x,y,z)); }
    void line_to( surf_vector3 const &point );
    void line_to( surf_val x, surf_val y, surf_val z ) { line_to(surf_vector3(x,y,z)); }
    void reserve( size_t num_lines ) { data.reserve(num_lines*2); }

    void offset( surf_vector3 const &offset );

    void draw( surf_context_ptr ctx );

    typedef std::vector<surf_vector3> data_ctr;
    const data_ctr& get_data() {return data;}

private:
    data_ctr data;
    surf_vector3  m_crnt;
};

END_NAMESPACE_SURF

#endif // SURF_CURVE3D_H
