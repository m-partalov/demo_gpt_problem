#ifndef SURF_DX_RENDERTARGET_H_INCLUDED
#define SURF_DX_RENDERTARGET_H_INCLUDED

#include "../../surf_gl.h"
#include "surf_dx_context.h"
#include "../surf_rendertarget_impl.h"


NAMESPACE_SURF_DX

struct surf_dx_rendertarget_impl : surf_rendertarget_impl {
    /// attributes
    
    /// generated
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_buffer_texture;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_depth_texture;
    
    /// stored state
    
	surf_dx_rendertarget_impl( surf_image_ptr image, surf_graphics_server* server, surf_pixel_format f, unsigned int w, unsigned int h)
		:surf_rendertarget_impl(server,f,w,h)
    {
		this->image = image;
        //memset(old_proj_matrix, 0, sizeof(old_proj_matrix));
    }
	~surf_dx_rendertarget_impl() {
        
    }

	bool create( bool enable_depth_renderbuffer);
    
	virtual void bind() override;
	virtual void unbind(bool final) override;

	virtual void get_raw_data(unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data) override;
	virtual void get_raw_data(unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data,
		surf_pixel_format format) override;
	virtual void discard(bool color, bool depth) override;
	virtual void clear(float r, float g, float b, float a, bool depth, float depth_val) override;
	virtual void set_external_image(const surf_image_ptr& image) override;
	virtual void reset_matrix() override;

private:
	void set_render_targets();
};

surf_rendertarget_ptr create_target_impl(surf_graphics_server* serv,
	surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode
	);

END_NAMESPACE_SURF_DX

#endif /*SURF_DX_RENDERTARGET_H_INCLUDED*/
