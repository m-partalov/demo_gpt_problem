#ifndef SURF_DX_MESH_H_INCLUDED
#define SURF_DX_MESH_H_INCLUDED

#include "surf_dx_context.h"
#include "surf_dx_shader.h"
#include <surf/surf_3d_camera.h>
#include <surf/surf_mesh.h>

NAMESPACE_SURF_DX

class surf_dx_mesh : public surf_mesh {
public:
	surf_dx_mesh(const surf_string &name);
	~surf_dx_mesh();

	virtual void    render(surf_context_ptr ctx, const surf_matrix4x4& pos) override;
	virtual surf_mesh_ptr clone() const;
};

END_NAMESPACE_SURF_DX

#endif /*SURF_DX_MESH_H_INCLUDED*/
