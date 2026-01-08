#include "surf_dx_server.h"
#include "surf_dx_buffer.h"
#include "surf_dx_shader.h"
#include "surf_dx_mesh.h"
#include "surf_dx_rendertarget.h"


NAMESPACE_SURF_DX


surf_dx_server::surf_dx_server(surf_image_loader &l, surf_font_loader &f, surf::surf_smile_service_ptr smile_service) : surf_graphics_server(l, f, smile_service)
{
	init();
}

surf_dx_server::~surf_dx_server() {
	if (render_ctx) {
		render_ctx->deinit();
	}
}

surf_render_api surf_dx_server::get_api() const {
	return surf_render_api_directx;
}


void surf_dx_server::init_system() {
	surf_info() << "Init DirectX renderer";

	m_renderer = "DX11 renderer";

	Microsoft::WRL::ComPtr<IDXGIDevice1> pDXGIDevice;
	HRESULT hr = render_ctx->d3dDevice.As(&pDXGIDevice);
	if (SUCCEEDED(hr) && pDXGIDevice) {
		Microsoft::WRL::ComPtr<IDXGIAdapter> pDXGIAdapter;
		hr = pDXGIDevice->GetAdapter(pDXGIAdapter.ReleaseAndGetAddressOf());
		if (SUCCEEDED(hr) && pDXGIAdapter) {
			DXGI_ADAPTER_DESC descr = { 0 };
			if (SUCCEEDED(pDXGIAdapter->GetDesc(&descr))) {
				m_renderer = DX::wstring_to_str(descr.Description);
				surf_info() << "DX: Description: " << m_renderer;
				surf_info() << "DX: VendorId: " << descr.VendorId;
				surf_info() << "DX: DeviceId: " << descr.DeviceId;
				surf_info() << "DX: SubSysId: " << descr.SubSysId;
				surf_info() << "DX: Revision: " << descr.Revision;
				surf_info() << "DX: DedicatedVideoMemory:  " << descr.DedicatedVideoMemory;
				surf_info() << "DX: DedicatedSystemMemory: " << descr.DedicatedSystemMemory;
				surf_info() << "DX: SharedSystemMemory:    " << descr.SharedSystemMemory;
			}
		}
	}

	render_ctx->init();
	if (render_ctx->is_4444_unsupported) {
		image_loader.set_format_unsupported(surf_pixel_format_rgba4);
	}
	if (render_ctx->is_565_unsupported) {
		image_loader.set_format_unsupported(surf_pixel_format_rgb565);
	}

}

surf_render_interface* surf_dx_server::get_render_interface() {
	return render_ctx;
}

const surf_render_interface* surf_dx_server::get_render_interface() const {
	//return &gl;
	return render_ctx;
}

void    surf_dx_server::finish() {

}

surf_ibuffer_ptr    surf_dx_server::create_ibuffer(const void* data, size_t size, surf_primitives_type prim_type)  {
	D3D11_BUFFER_DESC indexBufferDesc = { 0 };

	size_t count = size / sizeof(short);


	indexBufferDesc.ByteWidth = sizeof(short) * count;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	indexBufferDesc.Usage = D3D11_USAGE_IMMUTABLE;

	D3D11_SUBRESOURCE_DATA indexDataDesc = { 0 };

	indexDataDesc.pSysMem = data;

	Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;

	if (FAILED(render_ctx->d3dDevice->CreateBuffer(&indexBufferDesc, &indexDataDesc, indexBuffer.GetAddressOf()))) {
		return surf_ibuffer_ptr();
	}
	return surf_ibuffer_ptr(new surf_dx_ibuffer(size, prim_type, indexBuffer));
}
surf_vbuffer_ptr    surf_dx_server::create_vbuffer(const void* data, size_t size)  {
	D3D11_BUFFER_DESC bufferDesc = { 0 };

	size_t count = size / sizeof(short);


	bufferDesc.ByteWidth = size;
	bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;

	D3D11_SUBRESOURCE_DATA dataDesc = { 0 };

	dataDesc.pSysMem = data;
	Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;

	if (FAILED(render_ctx->d3dDevice->CreateBuffer(&bufferDesc, &dataDesc, buffer.GetAddressOf()))) {
		return surf_vbuffer_ptr();
	}
	return surf_vbuffer_ptr(new surf_dx_vbuffer(size,buffer));
}
surf_uniforms_buffer_ptr surf_dx_server::create_uniforms_buffer(size_t size) {
	return surf_uniforms_buffer_ptr(new surf_dx_ubuffer(size));
}
/*
surf_uniforms_buffer_ptr surf_dx_server::create_uniforms_buffer(size_t size)  {
	D3D11_BUFFER_DESC uBufferDesc = { 0 };

	static const size_t align = 4 * 4 * 16;

	uBufferDesc.ByteWidth = ((size + align - 1) / align) * align + align;
	uBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	uBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	uBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;


	Microsoft::WRL::ComPtr<ID3D11Buffer> uBuffer;

	if (FAILED(render_ctx->d3dDevice->CreateBuffer(&uBufferDesc, nullptr, uBuffer.GetAddressOf()))) {
		return surf_uniforms_buffer_ptr();
	}
	
	return surf_uniforms_buffer_ptr(new surf_dx_ubuffer(size,uBuffer));
};
*/

surf_mesh_ptr surf_dx_server::create_mesh(const surf_string& name) {
	return surf_mesh_ptr(new surf_dx_mesh(name));
}

surf_fshader_ptr    surf_dx_server::create_fshader(const surf_string& name) {
	return surf_fshader_ptr(new surf_dx_fshader(name));
}
surf_vshader_ptr    surf_dx_server::create_vshader(const surf_string& name) {
	return surf_vshader_ptr(new surf_dx_vshader(name));
}
surf_shader_program_ptr surf_dx_server::create_shader_program(const surf_string& name) {
	return surf_shader_program_ptr(new surf_dx_shader_program(name));
}

inline unsigned int next_pot(unsigned int val) {
	val--;
	val = (val >> 1) | val;
	val = (val >> 2) | val;
	val = (val >> 4) | val;
	val = (val >> 8) | val;
	val = (val >> 16) | val;
	val++;
	return val;
}


surf_rendertarget_ptr surf_dx_server::create_target(surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode) {
	surf_rendertarget_ptr res = create_target_impl(this, w, h, format, mode);
	if (res) return res;
	if (format == surf_pixel_format_rgba4) {
		surf_info() << "try to change pixel format rgba4->rgba8";
		return create_target(w, h, surf_pixel_format_rgba8, mode);
	}
	else if (format == surf_pixel_format_rgb8) {
		surf_info() << "try to change pixel format rgb8->rgba8";
		return create_target(w, h, surf_pixel_format_rgba8, mode);
	}
	else if (mode == surf_rendertarget_mode_target) {
		surf_info() << "try to create with texture ";
		return create_target(w, h, format, surf_rendertarget_mode_image);
	}
	return res;
}

bool surf_dx_server::is_compressed_format_supported(surf_compressed_texture_format fmt) const {
	UINT fmtSupport = 0;
	
	switch (fmt) {
		// DXGI_FORMAT_BC1_UNORM
	case surf_compressed_texture_DXT1:
		if (SUCCEEDED(render_ctx->d3dDevice->CheckFormatSupport(DXGI_FORMAT_BC1_UNORM, &fmtSupport))) {
			return fmtSupport & D3D11_FORMAT_SUPPORT_TEXTURE2D;
		}
		break;
		// DXGI_FORMAT_BC3_UNORM
	case surf_compressed_texture_DXT5:
		if (SUCCEEDED(render_ctx->d3dDevice->CheckFormatSupport(DXGI_FORMAT_BC3_UNORM, &fmtSupport))) {
			return fmtSupport & D3D11_FORMAT_SUPPORT_TEXTURE2D;
		}
		break;
	default:
		break;
	}
	return false;
}
bool surf_dx_server::is_feature_supported(surf_render_feature feature) const {
	switch (feature) {
	case surf_render_feature_alpha_test:
		return false;
	case surf_render_feature_binary_shader:
		return true;
	default:
		break;
	}
	return false;
}




END_NAMESPACE_SURF_DX