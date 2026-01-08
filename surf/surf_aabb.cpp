#include "surf_aabb.h"
#include "surf_mesh.h"
#include "surf_matrix4.h"
#include "surf_curve3d.h"
#include "surf_gl.h"
#include "surf_math.h"

NAMESPACE_SURF

void surf_aabb::draw(surf_curve3d& c, const surf_matrix4x4& tr) const {
#ifndef SQC_OBJECT_DISABLE_DRAWING

    c.move_to( tr.transform_point( near_left_bottom() ) );
    c.line_to( tr.transform_point( near_right_bottom() ) );
    c.line_to( tr.transform_point( far_right_bottom() ) );
    c.line_to( tr.transform_point( far_left_bottom() ) );
    c.line_to( tr.transform_point( near_left_bottom() ) );

    c.line_to( tr.transform_point( near_left_top() ) );
    c.line_to( tr.transform_point( near_right_top() ) );
    c.line_to( tr.transform_point( far_right_top() ) );
    c.line_to( tr.transform_point( far_left_top() ) );
    c.line_to( tr.transform_point( near_left_top() ) );

    c.move_to( tr.transform_point( near_right_bottom() ) );
    c.line_to( tr.transform_point( near_right_top() ) );
    c.move_to( tr.transform_point( far_right_bottom() ) );
    c.line_to( tr.transform_point( far_right_top() ) );
    c.move_to( tr.transform_point( far_left_bottom() ) );
    c.line_to( tr.transform_point( far_left_top() ) );
    

#endif
}
void surf_aabb::draw_transformed(surf_curve3d& c, const surf_matrix4x4& tr) const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    
    surf_aabb transformed = transform(tr);
    c.move_to( transformed.near_left_bottom() ) ;
    c.line_to( transformed.near_right_bottom() ) ;
    c.line_to( transformed.far_right_bottom() ) ;
    c.line_to( transformed.far_left_bottom() ) ;
    c.line_to( transformed.near_left_bottom() ) ;
    
    c.line_to( transformed.near_left_top() ) ;
    c.line_to( transformed.near_right_top() ) ;
    c.line_to( transformed.far_right_top() ) ;
    c.line_to( transformed.far_left_top() ) ;
    c.line_to( transformed.near_left_top() ) ;
    
    c.move_to( transformed.near_right_bottom() ) ;
    c.line_to( transformed.near_right_top() ) ;
    c.move_to( transformed.far_right_bottom() ) ;
    c.line_to( transformed.far_right_top() ) ;
    c.move_to( transformed.far_left_bottom() ) ;
    c.line_to( transformed.far_left_top() ) ;
    
    
#endif
}
void surf_aabb::draw(surf::surf_context_ptr ctx, const surf_matrix4x4& tr) const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->set_width(1.0f);
    surf_curve3d c;
    draw(c,tr);
    c.draw(ctx);
#endif
}

void surf_aabb::draw(surf_context_ptr ctx, const surf_vector3 &pos, const surf_vector2& dir) const {
    draw(ctx, surf_matrix4x4::translate(pos.x,pos.y,pos.z) *surf_matrix4x4::rotate_z(atan2f(dir.y,dir.x )));
}


surf_aabb surf_aabb::transform(const surf_matrix4x4& tr ) const {
    surf_aabb res;
    res.flb = res.nrt = tr.transform_point(center());
    res.extend(tr.transform_point(near_left_bottom()));
    res.extend(tr.transform_point(near_right_bottom()));
    res.extend(tr.transform_point(near_left_top()));
    res.extend(tr.transform_point(near_right_top()));
    res.extend(tr.transform_point(far_left_bottom()));
    res.extend(tr.transform_point(far_right_bottom()));
    res.extend(tr.transform_point(far_left_top()));
    res.extend(tr.transform_point(far_right_top()));
    return res;
}

surf_aabb surf_aabb::transform_aligned(const surf_matrix4x4 & tr) const
{
	surf::surf_vector3 min;
	surf::surf_vector3 max;

	float e, f;
	for(surf_dword i = 0; i < 3; ++i)
	{
		min[i] = max[i] = tr.matrix[3 * 4 + i];
		for(surf_dword j = 0; j < 3; ++j)
		{
			e = tr.matrix[j * 4 + i] * flb[j];
			f = tr.matrix[j * 4 + i] * nrt[j];
			if(e < f)
			{
				min[i] += e;
				max[i] += f;
			}
			else
			{
				min[i] += f;
				max[i] += e;
			}
		}
	}

	return surf_aabb(min, max);
}

END_NAMESPACE_SURF

