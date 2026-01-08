
#include "surf_dx_rendertarget.h"
#include "../surf_gl_image.h"

NAMESPACE_SURF_DX

static inline DXGI_FORMAT convert_format(surf_pixel_format fmt,int& bpp) {
    switch (fmt) {
            
        case surf_pixel_format_rgba8:
            bpp = 4;
            return DXGI_FORMAT_B8G8R8A8_UNORM;
            break;
		case surf_pixel_format_rgb8:
			sstl_assert(false && "unsupported format");
        case surf_pixel_format_rgbx8:
            bpp = 4;
            return DXGI_FORMAT_B8G8R8X8_UNORM;
            break;
        case surf_pixel_format_rgba4:
            bpp = 2;
            return DXGI_FORMAT_B4G4R4A4_UNORM;
            break;
        case surf_pixel_format_rgb565:
            bpp = 2;
            return DXGI_FORMAT_B5G6R5_UNORM;
            break;
        case surf_pixel_format_a8:
            bpp = 1;
            return DXGI_FORMAT_R8_UNORM;
            break;
        default:
            break;
    }
    sstl_assert(false && "unknown format");
    return DXGI_FORMAT_B8G8R8A8_UNORM;
}


bool surf_dx_rendertarget_impl::create(bool enable_depth_renderbuffer) {
    
	bool use_as_texture = bool(this->image);
    render_ctx->flush();
    sstl_assert(m_memory == 0 && "already created");
    
	surf_info() << "allocate rt " << width << "x" << height << ":" << m_format;
    
    ID3D11Texture2D* texture_ptr = 0;
    if (!use_as_texture) {
        int bpp = 0;
        
        D3D11_TEXTURE2D_DESC desc;
        desc.Width = static_cast<UINT>( width );
		desc.Height = static_cast<UINT>( height );
        desc.MipLevels = static_cast<UINT>( 1 );
        desc.ArraySize = static_cast<UINT>( 1 );
        desc.Format = convert_format(m_format,bpp);
        desc.SampleDesc.Count = 1;
        desc.SampleDesc.Quality = 0;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET;
		desc.CPUAccessFlags = 0;
        desc.MiscFlags = 0;
        
        if (FAILED( render_ctx->d3dDevice->CreateTexture2D( &desc,
                                                                  0,
                                                                  &m_buffer_texture
                                                                  )) || !m_buffer_texture) {
			return false;
		}
		memory_allocated(width * height * bpp);
        texture_ptr = m_buffer_texture.Get();
    } else {
		const surf_gl_image_ptr& image_impl = image->get_impl();
		sstl_assert(image_impl);
		if (!image_impl)
			return false;
		surf_dx_texture_ptr texture = sstl::static_pointer_cast<surf_dx_texture>(image_impl->get_texture());
		sstl_assert(texture);
		if (!texture)
			return false;
        texture_ptr = texture->get_texture().Get();
    }
	sqc_assert(texture_ptr);
	if (!texture_ptr)
		return false;
    
    
    
    if (FAILED( render_ctx->d3dDevice->CreateRenderTargetView(
                                                texture_ptr,
                                                nullptr,
                                                &renderTargetView
                                                        ))) {
	
		return false;
	}
    if (enable_depth_renderbuffer) {
        
        
            D3D11_TEXTURE2D_DESC desc;
            desc.Width = static_cast<UINT>( width );
			desc.Height = static_cast<UINT>( height );
            desc.MipLevels = static_cast<UINT>( 1 );
            desc.ArraySize = static_cast<UINT>( 1 );
            desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
            desc.SampleDesc.Count = 1;
            desc.SampleDesc.Quality = 0;
            desc.Usage = D3D11_USAGE_DEFAULT;
            desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
            desc.CPUAccessFlags = 0;
            desc.MiscFlags = 0;
            
            if (FAILED(render_ctx->d3dDevice->CreateTexture2D( &desc,
                                                                      0,
                                                                      &m_depth_texture
                                                                      ))) {
				return false;
			}
            CD3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc(D3D11_DSV_DIMENSION_TEXTURE2D);
            if (FAILED(render_ctx->d3dDevice->CreateDepthStencilView(
                                                        m_depth_texture.Get(),
                                                        &depthStencilViewDesc,
                                                        &depthStencilView
                                                                     ) )) {
				return false;
			}
			memory_allocated(width * height * 4);
            
    }
    
    return true;
}


void surf_dx_rendertarget_impl::bind() {
    render_ctx->flush();
    render_ctx->SetTexture(surf_dx_texture_ptr(),false);
    render_ctx->d3dContext->OMSetRenderTargets(
                                   1,
                                   renderTargetView.GetAddressOf(),
                                   depthStencilView.Get()
                                   );
	render_ctx->crnt_renderTargetView = renderTargetView;
	render_ctx->crnt_depthStencilView = depthStencilView;
	render_ctx->SetDrawToRT(true);
    render_ctx->crnt_rt_size.cx = width;
    render_ctx->crnt_rt_size.cy = height;
	render_ctx->ResetMatrix();
    render_ctx->SetBlendEnabled(false);
}
void surf_dx_rendertarget_impl::unbind(bool) {
    render_ctx->flush();
    render_ctx->SetTexture(surf_dx_texture_ptr(),false);
    render_ctx->SetBlendEnabled(false);

	set_render_targets();
	render_ctx->crnt_renderTargetView = render_ctx->renderTargetView;
	render_ctx->crnt_depthStencilView = render_ctx->depthStencilView;

    render_ctx->SetDrawToRT(false);
}
void surf_dx_rendertarget_impl::reset_matrix() {
	render_ctx->ResetMatrix();
}

void surf_dx_rendertarget_impl::clear(float r, float g, float b, float a, bool depth, float depth_val) {
        render_ctx->flush();
		const float midnightBlue[] = { r, g, b, a };
        render_ctx->d3dContext->ClearRenderTargetView(
                                                    renderTargetView.Get(),
                                                    midnightBlue
                                                    );
        
        if (depth && depthStencilView) {
            render_ctx->d3dContext->ClearDepthStencilView(
                                                    depthStencilView.Get(),
                                                    D3D11_CLEAR_DEPTH,
                                                    depth_val,
                                                    0
                                                    );
        }
}

void surf_dx_rendertarget_impl::get_raw_data(unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data) {
	ID3D11Texture2D* texture_ptr = 0;
	if (this->image) {

		const surf_gl_image_ptr& image_impl = image->get_impl();
		sstl_assert(image_impl);
		if (!image_impl)
			return ;
		surf_dx_texture_ptr texture = sstl::static_pointer_cast<surf_dx_texture>(image_impl->get_texture());
		sstl_assert(texture);
		if (!texture)
			return;

		texture_ptr = texture->get_texture().Get();
	}
	else {
		texture_ptr = m_buffer_texture.Get();
	}

	if (!texture_ptr)
		return;

	render_ctx->flush();
	unsigned char* buffer = static_cast<unsigned char*>(data);
	// CPU Access buffer
	D3D11_TEXTURE2D_DESC StagedDesc = { 0 };
	texture_ptr->GetDesc(&StagedDesc);
	StagedDesc.Width = w;
	StagedDesc.Height = h;
	StagedDesc.MipLevels = 1;
	StagedDesc.ArraySize = 1;
	StagedDesc.Usage = D3D11_USAGE_STAGING;
	StagedDesc.BindFlags = 0;
	StagedDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	StagedDesc.MiscFlags = 0;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> CPUAccessBuffer;
	if (FAILED(render_ctx->d3dDevice->CreateTexture2D(&StagedDesc, NULL, CPUAccessBuffer.GetAddressOf())) || !CPUAccessBuffer) {
		surf_error() << "get_raw_data failed create temp texture";
		return;
	}

	D3D11_BOX box;
	box.left = x;
	box.top = y;
	box.front = 0;
	box.right = x + w;
	box.bottom = y + h;
	box.back = 1;

	set_render_targets();

	ID3D11DeviceContext1* immediate = NULL;
	ID3D11DeviceContext1* ctx = render_ctx->d3dContext.Get();
	render_ctx->d3dDevice->GetImmediateContext1(&immediate);
	if (immediate != NULL) {
		ctx = immediate;
	}

	ctx->CopySubresourceRegion1(CPUAccessBuffer.Get(), 0, 0, 0, 0, texture_ptr, 0, &box, 0);
	ctx->Flush();

	D3D11_MAP mapType = D3D11_MAP_READ;
	D3D11_MAPPED_SUBRESOURCE mappedBuffer = { 0 };
	if (FAILED(ctx->Map(CPUAccessBuffer.Get(), 0, mapType, 0, &mappedBuffer))) {
		if (immediate) {
			immediate->Release();
		}
		return;
	}

	render_ctx->d3dContext->OMSetRenderTargets(
		1,
		renderTargetView.GetAddressOf(),
		depthStencilView.Get()
		);

	if (!mappedBuffer.pData) {
		if (immediate) {
			immediate->Release();
		}
		return;
	}
	const surf_byte* src = static_cast<const surf_byte*>(mappedBuffer.pData);
	for (int yy = 0; yy<h; ++yy) {
		::memcpy(buffer, src, w * 4);
		for (int xx = 0; xx<w; ++xx) {
			//std::swap(buffer[xx * 4 + 0], buffer[xx * 4 + 2]);
		}
		src += mappedBuffer.RowPitch;
		buffer += w * 4;
	}
	ctx->Unmap(CPUAccessBuffer.Get(), 0);
	if (immediate) {
		immediate->Release();
	}
}

void surf_dx_rendertarget_impl::get_raw_data(unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data,
	surf_pixel_format format) {

}

void surf_dx_rendertarget_impl::discard(bool color, bool depth) {
}

void surf_dx_rendertarget_impl::set_external_image(const surf_image_ptr& image)
{
}


void surf_dx_rendertarget_impl::set_render_targets() {
	render_ctx->d3dContext->OMSetRenderTargets(
		1,
		render_ctx->renderTargetView.GetAddressOf(),
		render_ctx->depthStencilView ? render_ctx->depthStencilView.Get() : nullptr
	);
}

surf_rendertarget_ptr create_target_impl(surf_graphics_server* serv,
												surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode
												) {
	bool depht_buffer = mode & surf_rendertarget_enable_depth_buffer;
    if(depht_buffer)
        mode = surf_rendertarget_mode(mode ^ surf_rendertarget_enable_depth_buffer);
    
	if (format == surf_pixel_format_rgba4 && (render_ctx->is_4444_unsupported||render_ctx->is_4444_rt_unsupported)) {
		format = surf_pixel_format_rgba8;
	}
	if (format == surf::surf_pixel_format_rgb565 && render_ctx->is_565_unsupported) {
		format = surf_pixel_format_rgba8;
	}
	if (format == surf::surf_pixel_format_rgb8) {
		format = surf_pixel_format_rgbx8;
	}
    
    surf::surf_val scale = 1.0f;
	if (mode == surf_rendertarget_mode_image_gui) {
        scale = 2.0f;
    }
    w = w*scale;
    h = h*scale;
    
    surf_verbose() << "create_target " << w << "x" << h << " scale:" << scale;
    
    surf_image_ptr image;
    surf_gl_image_ptr gl_img;

    if (mode!=surf_rendertarget_mode_target) {
        gl_img = new surf_gl_image("rendertarget", serv);
		surf_dx_texture_ptr texture = render_ctx->GenerateTexture(format);
		texture->add_bind_flag(D3D11_BIND_RENDER_TARGET);
		texture->allocate(w, h, 0);
		gl_img->create(texture,surf_nsize(w,h),1.0f/scale);

		image = sstl::make_shared<surf_image>( serv, gl_img );
    }
    
    
	surf_dx_rendertarget_impl* impl = new surf_dx_rendertarget_impl( image,serv,  format, w,h);
	if (!impl->create(depht_buffer) ) {
        delete impl;
        return surf_rendertarget_ptr();
    }

    return surf_rendertarget_ptr( new surf_rendertarget( impl , scale ) );
    
}



END_NAMESPACE_SURF_DX
