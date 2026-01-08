#include "surf_dx_texture.h"
#include "sstl/sstl_assert.h"
#include "surf_dx_context.h"
#include "surf/surf_image_info.h"
#include "DDSTextureLoader.h"

NAMESPACE_SURF_DX

// ----------------------------------------------------------------------------------------------

surf_dx_texture::surf_dx_texture(surf_pixel_format fmt) : surf_texture(fmt)
{
	m_tile_flags = tile_flag_none;
	m_filtering = surf_gl_image_filtering_linear;
    m_usage = D3D11_USAGE_DEFAULT;
    m_cpu_access = 0;
    m_bind_flags = D3D11_BIND_SHADER_RESOURCE;
}

// ----------------------------------------------------------------------------------------------
// release texture id and free its memory

surf_dx_texture::~surf_dx_texture()
{
	free();
}

void surf_dx_texture::mark_name(const char* name) {
	if (m_texture) {
		DX::SetName(m_texture, name);
	}
}

void surf_dx_texture::set_tile_flags(surf_tile_flags flags) {
	m_tile_flags = flags;
	size_t sampler_idx = 0;
	if (m_filtering == surf_gl_image_filtering_nearest) {
		sampler_idx = 1;
	}
	else if (m_filtering == surf_gl_image_filtering_linear_mipmap_linear ||
		m_filtering == surf_gl_image_filtering_linear_mipmap_nearest) {
		if (m_have_mips) {
			sampler_idx = 2;
		}
	}
	m_sampler = render_ctx->samplers[flags & 3][sampler_idx];
}

void surf_dx_texture::set_filtering(surf_gl_image_filtering flags) {
	m_filtering = flags;
	set_tile_flags(m_tile_flags);
}

surf_gl_image_filtering surf_dx_texture::check_filtering(surf_gl_image_filtering f) {
	return f;
}
// ----------------------------------------------------------------------------------------------

static inline DXGI_FORMAT convert_format(surf_pixel_format format) {
    switch (format) {
        case surf_pixel_format_rgba8:
            return DXGI_FORMAT_B8G8R8A8_UNORM;
		case surf_pixel_format_rgba8_direct:
			return DXGI_FORMAT_R8G8B8A8_UNORM;
		case surf_pixel_format_rgb8:
			sstl_assert(false && "unsupported format");
		case surf_pixel_format_rgbx8:
			return DXGI_FORMAT_B8G8R8X8_UNORM;
		case surf_pixel_format_rgba4:
            return DXGI_FORMAT_B4G4R4A4_UNORM;
        case surf_pixel_format_rgb565:
            return DXGI_FORMAT_B5G6R5_UNORM;
        case surf_pixel_format_a8:
            return DXGI_FORMAT_R8_UNORM;
        default:
            break;
    }
    sstl_assert(false && "unknown format");
    return DXGI_FORMAT_B8G8R8A8_UNORM;
}

void surf_dx_texture::free() {
	if (render_ctx) {
		for (size_t i = 0; i < 4; ++i) {
			if (render_ctx->crnt_texture_units[i].get() == this) {
				bind_zero(i);
				render_ctx->crnt_texture_units[i].reset();
			}
		}
	}
	m_resource.Reset();
	m_sampler.Reset();
	m_texture.Reset();
}
void surf_dx_texture::bind(int slot) {
	if (!m_sampler) {
		set_tile_flags(m_tile_flags);
		sstl_assert(m_sampler);
	}
	if (render_ctx->crnt_sampler[slot] != m_sampler) {
		render_ctx->d3dContext->PSSetSamplers(slot, 1, m_sampler.GetAddressOf());
		render_ctx->crnt_sampler[slot] = m_sampler;
	}
    
	render_ctx->d3dContext->PSSetShaderResources(slot, 1, m_resource.GetAddressOf());    
}

void surf_dx_texture::bind_zero(int slot) {
	if (!render_ctx) return;
    ID3D11SamplerState* ss = 0;
	render_ctx->d3dContext->PSSetSamplers(slot, 1, &ss);
	render_ctx->crnt_sampler[slot].Reset();
    
    ID3D11ShaderResourceView* vw = 0;
	render_ctx->d3dContext->PSSetShaderResources(slot, 1, &vw);
}


void surf_dx_texture::allocate(unsigned int w, unsigned int h, const void *data) {
   
	m_raw_size.cx = w;
	m_raw_size.cy = h;

	sstl_assert(render_ctx);
	sstl_assert(!m_texture);
    
	//surf_info() << "allocate texture " << w << "x" << h << ":" << format;
    
    D3D11_TEXTURE2D_DESC desc;
    desc.Width = static_cast<UINT>( w );
    desc.Height = static_cast<UINT>( h );
    desc.MipLevels = static_cast<UINT>( 1 );
    desc.ArraySize = static_cast<UINT>( 1 );
    desc.Format = convert_format(get_format());
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.Usage = m_usage;
    desc.BindFlags = m_bind_flags;
    desc.CPUAccessFlags = m_cpu_access;
    desc.MiscFlags = 0;
    
	UINT bpp = get_format_bytes_per_pixel(get_format());
    
    D3D11_SUBRESOURCE_DATA initData;
    initData.pSysMem = data;
    initData.SysMemPitch = static_cast<UINT>( w * bpp );
    initData.SysMemSlicePitch = static_cast<UINT>( w * h * bpp );
	sqc_assert(!m_texture);
	HRESULT hr = render_ctx->d3dDevice->CreateTexture2D(&desc,
                                    data ? &initData : 0,
									m_texture.GetAddressOf()
                                    );
	if (SUCCEEDED(hr) && m_texture)
    {
        
        {
           sqc_assert(!m_resource);
		   hr = render_ctx->d3dDevice->CreateShaderResourceView(m_texture.Get(),
                                                     NULL,
													 m_resource.GetAddressOf()
                                                     );
            if ( FAILED(hr) )
            {
				surf_error() << "failed create resource view";
                return;
            }
        }
		if (render_ctx->crnt_texture_units[0].get() == this) {
			bind(0);
		}
		return;
    } else {
		volatile int x = 0;
		surf_error() << "failed allocate texture";
		return ;
	}

}

void surf_dx_texture::update(unsigned int x, unsigned int y, unsigned int w, unsigned int h, const void* data) {
    if (!m_texture) {
        return;
    }
    sstl_assert(m_format != surf::surf_pixel_format_unknown);
    
	int bpp = get_format_bytes_per_pixel(m_format);
    
    
    D3D11_BOX box;
    box.left = x;
    box.top = y;
    box.front = 0;
    box.right = x + w;
    box.bottom = y + h;
    box.back = 1;
    
	render_ctx->d3dContext->UpdateSubresource(m_texture.Get(),
                                                     0,&box,data,w*bpp,0);
    
    
    
}


void surf_dx_texture::create_compressed(const surf_image_info& info) {
	sstl_assert(!m_texture);
	m_format = info.format;
	m_raw_size = info.size;
	Microsoft::WRL::ComPtr<ID3D11Resource> resource = 0;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> resource_view = 0;
	if (SUCCEEDED(DirectX::CreateDDSTextureFromMemory(render_ctx->d3dDevice.Get(), info.get_data(), info.get_data_size(), resource.GetAddressOf(), resource_view.GetAddressOf()))) {
		if (resource) {
			if (SUCCEEDED(resource.As(&m_texture))) {
				D3D11_TEXTURE2D_DESC descr;
				m_texture->GetDesc(&descr);
				m_have_mips = descr.MipLevels > 1;
			}
		}
		m_resource = resource_view;
	}

}


void surf_dx_texture::complete_upload() {

}


void* surf_dx_texture::lock() {
	return 0;
}
void surf_dx_texture::unlock() {

}

END_NAMESPACE_SURF_DX