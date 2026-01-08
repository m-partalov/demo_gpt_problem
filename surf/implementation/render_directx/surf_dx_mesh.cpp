#include "surf_dx_mesh.h"
#include "surf/surf_gl.h"
#include "surf_dx_context.h"
#include "surf_dx_buffer.h"
#include "surf_dx_texture.h"
#include "surf_dx_shader.h"
#include "../surf_gl_image.h"


NAMESPACE_SURF_DX

surf_dx_mesh::surf_dx_mesh(const surf_string& name) : surf_mesh(name) {

}

surf_dx_mesh::~surf_dx_mesh() {
}

void    surf_dx_mesh::render(surf_context_ptr ctx, const surf_matrix4x4& pos) {
	if (!is_valid()) return;
	surf_shader_program_ptr shader = ctx->get_shader();
	if (!shader) return;
	render_ctx->flush();
	render_ctx->SetVBuffer(m_vbuffer);
	sstl::static_pointer_cast<surf_dx_ibuffer>(m_ibuffer)->bind();

	size_t num_indexes = m_ibuffer->indexes_amount();

	UINT startIndex = (UINT)0;
	UINT indexCount = (UINT)num_indexes;

	surf_matrix4x4    wMatrix = pos;
	if (m_auto_orientation == mesh_auto_orientation_rotate_z) {
		if (const surf_viewport* vp = ctx->get_viewport()) {
			vp->make_z_rotated_matrix(wMatrix, m_offset);
		}
	}

	shader->set_uniform_a(uniform_names::vpMatrix_hash, render_ctx->crnt_vertex_constants_data.vpMatrix * wMatrix);
	if (const surf_viewport* vp = ctx->get_viewport()) {
		//shader->set_uniform( GLES2::uniform_names::uCamZ_hash, vp->camZ);
		shader->set_uniform(uniform_names::uCamPos_hash, vp->cam_pos);
	}

	surf_matrix3x3    nMatrix(wMatrix);// = wvMatrix;

	shader->set_uniform(uniform_names::nMatrix_hash, nMatrix);

	if (m_texture) {
		m_texture->get_impl()->bind();
		if (!m_texture->get_impl()->is_npot_texture()) {
			m_texture->get_impl()->set_tile_flags(surf::tile_flag_both);
		}
	}
	sstl::static_pointer_cast<surf_dx_shader_program>(shader)->FlushUniforms();
	if (!render_ctx->ResolveLayout()) {
		return;
	}

	LOG_BATCH("[mesh] DrawIndexed");
	render_ctx->d3dContext->DrawIndexed(indexCount, startIndex, 0);
}

surf_mesh_ptr surf_dx_mesh::clone() const {
	surf_dx_mesh* copy = new surf_dx_mesh(get_name());
	copy->set_buffer(m_vbuffer);
	copy->set_buffer(m_ibuffer);
	copy->set_texture(m_texture);
	copy->set_offset(m_offset);
	copy->set_auto_orientation(m_auto_orientation);
	return surf_mesh_ptr(copy);
}




END_NAMESPACE_SURF_DX

