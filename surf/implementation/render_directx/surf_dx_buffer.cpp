#include "surf_dx_buffer.h"
#include <surf/surf_buffer.h>
#include <surf/surf_gl.h>


NAMESPACE_SURF_DX

surf_dx_vbuffer::surf_dx_vbuffer(size_t size, const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) : surf_vbuffer(size), m_buffer(buffer) {}
void    surf_dx_vbuffer::set_debug_name(const char* name) {
	if (m_buffer) {
		DX::SetName(m_buffer, name);
	}
}

surf_dx_ibuffer::surf_dx_ibuffer(size_t size, surf_primitives_type prim_type, const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) : surf_ibuffer(size, prim_type), m_buffer(buffer) {}

void    surf_dx_ibuffer::set_debug_name(const char* name) {
	if (m_buffer) {
		DX::SetName(m_buffer, name);
	}
}

void surf_dx_ibuffer::bind() {
	render_ctx->SetIBuffer(m_buffer);
	if (get_primitives_type() == surf_primitives_type_triangles) {
		render_ctx->d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}
	else if (get_primitives_type() == surf_primitives_type_triangles_strip) {
		render_ctx->d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	}
}

surf_dx_ubuffer::surf_dx_ubuffer(size_t size) : surf_uniforms_buffer(size) {
	m_data.resize(size / 4);
}

void    surf_dx_ubuffer::set_debug_name(const char*) {}
void* surf_dx_ubuffer::lock(bool readonly) {
	return &m_data[0];
}
void surf_dx_ubuffer::unlock() {

}
/*
surf_dx_ubuffer::surf_dx_ubuffer(size_t size, const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) : surf_uniforms_buffer(size), m_buffer(buffer) {
	m_mapped.pData = 0;
}
void    surf_dx_ubuffer::set_debug_name(const char* name) {
	if (m_buffer) {
		DX::SetName(m_buffer, name);
	}
}
void* surf_dx_ubuffer::lock(bool readonly) {
	if (FAILED(render_ctx->d3dContext->Map(m_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m_mapped))) {
		return 0;
	}
	return m_mapped.pData;
}
void surf_dx_ubuffer::unlock() {
	if (m_mapped.pData) {
		render_ctx->d3dContext->Unmap(m_buffer.Get(), 0);
	}
}*/



END_NAMESPACE_SURF_DX
