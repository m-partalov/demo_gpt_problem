#ifndef SURF_DX_TEXTURE_H_INCLUDED
#define SURF_DX_TEXTURE_H_INCLUDED

#include <sstl/sstl_shared_ptr.h>
#include "../surf_texture.h"
#include "../surf_config.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <wrl.h>
#include <d3d11_1.h>

NAMESPACE_SURF_DX

/// diect x texture management wrapper
class surf_dx_texture : public surf_texture
{
    public:
    
        explicit surf_dx_texture(surf_pixel_format fmt);
        virtual ~surf_dx_texture();
    
		virtual void mark_name(const char* name) override;

		virtual void set_tile_flags(surf_tile_flags flags) override;
		virtual void set_filtering(surf_gl_image_filtering flags) override;
		virtual surf_gl_image_filtering check_filtering(surf_gl_image_filtering f) override;

		virtual void create_compressed(const surf_image_info& info) override;
		
		virtual void allocate(unsigned int w, unsigned int h, const void *data) override;
		virtual void update(unsigned int x, unsigned int y, unsigned int w, unsigned int h, const void* data) override;
		virtual void complete_upload() override;


		virtual void* lock() override;
		virtual void unlock() override;


		void free();
        
        bool is_direct() { return false; }
    
        const Microsoft::WRL::ComPtr<ID3D11Texture2D>& get_texture() const {
            return m_texture;
        }
        const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& get_resource() const {
            return m_resource;
        }
        const Microsoft::WRL::ComPtr<ID3D11SamplerState>& get_sampler() const {
            return m_sampler;
        }
    
        void set_sampler(const Microsoft::WRL::ComPtr<ID3D11SamplerState>& sampler ) {
            m_sampler = sampler;
        }
    
        void add_bind_flag( UINT flg ) {
            m_bind_flags |= flg;
        }
    
    
        void bind(int slot);
        static void bind_zero(int slot);
    protected:
    
        D3D11_USAGE m_usage;
        UINT        m_cpu_access;
        UINT        m_bind_flags;
    
        Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_resource;
        Microsoft::WRL::ComPtr<ID3D11SamplerState> m_sampler;
    
		surf_tile_flags m_tile_flags;
		surf_gl_image_filtering m_filtering;
        // prohibit copying
    
        surf_dx_texture(const surf_dx_texture&);
        surf_dx_texture const &operator=(surf_dx_texture const&);

};

typedef sstl::intrusive_ptr<surf_dx_texture> surf_dx_texture_ptr;

END_NAMESPACE_SURF_DX

// ----------------------------------------------------------------------------------------------

#endif /*SURF_DX_TEXTURE_H_INCLUDED*/
