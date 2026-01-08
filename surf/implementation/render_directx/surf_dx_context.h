#ifndef SURF_DX_CONTEXT_H_INCLUDED
#define SURF_DX_CONTEXT_H_INCLUDED

#include "../surf_config.h"


#ifndef BUILD_PRODUCTION

#if defined(DEBUG) || defined(_DEBUG)
# if defined(SQ_DEBUG_DX)
#define DEBUG_DX
#endif
#endif

#endif // !BUILD_PRODUCTION

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <wrl.h>

#include <d3d11_1.h>
//#include <d3d11_3.h>

#include <initguid.h>
#include <d2d1_2.h>

#include "../../surf_defs.h"
#include "../../surf_matrix4.h"
#include "../../surf_transform2d.h"
#include "../surf_render_interface.h"

#include "surf_dx_texture.h"
#include "sstl/sstl_logs.h"

//#define XM_STRICT_VECTOR4 1
#include <DirectXMath.h>
#define RENDERTARGETS_SUPPORTED

NAMESPACE_SURF_DX
    
#if 0
#define LOG_BATCH(X) surf_info() << "[batching] " << X
#else
#define LOG_BATCH(X) do {} while(false)
#endif

class surf_dx_shader_program;
typedef sstl::shared_ptr<surf_dx_shader_program> surf_dx_shader_program_ptr;
class surf_dx_texture;
typedef sstl::intrusive_ptr<surf_dx_texture> surf_dx_texture_ptr;
class surf_dx_vbuffer;
typedef sstl::shared_ptr<surf_dx_vbuffer> surf_dx_vbuffer_ptr;

namespace DX {
	static std::string wstring_to_str(const WCHAR* uBuf) {
		static CHAR cBuf[MAX_PATH];
		WideCharToMultiByte(CP_UTF8, 0, uBuf, -1, cBuf, MAX_PATH, 0, 0);
		return cBuf;
	}

	static inline std::string HRESULT_to_str(HRESULT hr) {
		WCHAR uBuf[MAX_PATH];
		UINT ret = FormatMessageW(
			FORMAT_MESSAGE_FROM_SYSTEM | // System wide message.
			FORMAT_MESSAGE_IGNORE_INSERTS, // No inserts.
			NULL, // Message is not in a module.
			hr, // Message identifier.
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language.
			uBuf, // Buffer to hold the text string.
			MAX_PATH, // The function will allocate at least this much for pBuffer.
			NULL // No inserts.
			);
		return wstring_to_str(uBuf);
	}
	struct failed_exception {
		HRESULT hr;
		explicit failed_exception(HRESULT hr) : hr(hr) {}
	};
	inline void ThrowIfFailed(HRESULT hr)
	{
		if (FAILED(hr))
		{
			surf_error() << "[DX error] ThrowIfFailed " << HRESULT_to_str(hr);
			// Set a breakpoint on this line to catch Win32 API errors.
			throw failed_exception(hr);
		}
	}
	template <class T>
	static inline void SetName(T obj, const char* name) {
#ifdef DEBUG_DX
		if (obj)
			obj->SetPrivateData(WKPDID_D3DDebugObjectName, strlen(name), name);
#endif // DEBUG_DX
	}
}
    

    struct VertexShaderConstantBuffer
    {
		surf::surf_matrix4x4 vpMatrix;
	};

	struct PixelShaderConstantBuffer
	{
		float	alphaRef;
		float   ___align[3];
	};
    
    // Vertex struct holding position tex coord and color information.
    struct vertex_simple
    {
        float x,y;
        float tx,ty;
        unsigned char color[4];
        
        static const int InputElementCount = 3;
        static const D3D11_INPUT_ELEMENT_DESC InputElements[InputElementCount];
    };

	struct vertex3d
	{
		float x, y, z;
		float tx, ty;
		unsigned char color[4];

		static const int InputElementCount = 3;
		static const D3D11_INPUT_ELEMENT_DESC InputElements[InputElementCount];
	};
    
    
    struct dx_context_data : public surf_render_interface {
		dx_context_data();
		~dx_context_data();

		static const size_t MAX_TEXTURE_UNITS = 4;

		/// interface implementation
		virtual bool is_need_invert_vertical_target_image() const override { return false; }

		//virtual void begin_frame(const surf_nsize& size, bool draw) = 0;
		//virtual void end_frame(bool draw) = 0;
		virtual void begin_marked_group(const char*) override {}
		virtual void end_marked_group(const char*) override {}
		
		//virtual void clear(const surf_color &clr, bool depth, float depth_val) = 0;
		//virtual void clear_depth(float depth_val) = 0;
		virtual void reset_to_2d() override;
		virtual void flush() override {
			flush_impl(false);
		}
		virtual void clear_stencil(unsigned int mask, int val) override {}
		virtual void set_stencil_test_enabled(bool enabled) override {}
		virtual bool get_stencil_test_enabled() override { return false; }
		virtual void set_stencil_func(surf_stencil_func func, int val, unsigned int mask) override {}
		virtual void set_stencil_mask(unsigned int mask) override {}
		virtual void set_stencil_op(surf_stencil_op fail, surf_stencil_op zfail, surf_stencil_op pass) override {}

		virtual surf_texture_ptr create_texture(surf_pixel_format fmt) override {
			return GenerateTexture(fmt);
		}
		virtual void release_texture(surf_texture_ptr& texture) override {
			texture.reset();
		}
		virtual void set_texture(const surf_texture_ptr& texture, bool is_font, bool premultiplied ) override {
			if (texture) {
				SetTexture(sstl::static_pointer_cast<surf_dx_texture>(texture), is_font, premultiplied);
			}
			else {
				SetTexture(surf_dx_texture_ptr(), is_font, premultiplied);
			}
		}
		virtual void set_texture_unit(const surf_texture_ptr& texture, unsigned int slot) override{
			if (texture) {
				SetTextureUnit(sstl::static_pointer_cast<surf_dx_texture>(texture), slot);
			}
			else {
				SetTextureUnit(surf_dx_texture_ptr(), slot);
			}
		}

		virtual surf_nsize calc_texture_size(const surf_nsize& size, bool allow_npot) const override{
			return size;
		}
		
		virtual bool check_error(const surf_string& texture_name, surf_pixel_format format) override {
			return false;
		}

		virtual void begin_shadow(const surf_color& color, const surf_size& offset) override{
			beginShadow(color, offset);
		}
		virtual void end_shadow() override{
			endShadow();
		}

		virtual void push_shadow() override;
		virtual void pop_shadow() override;

		virtual void begin_draw_text() override{
			BeginDrawText();
		}
		virtual void end_draw_text() override{
			EndDrawText();
		}
			virtual void draw_quad(const float* text_coords, const float* vertexes, const surf_image_corners_color* colors = 0) override{
			if (colors) {
				DrawQuad(text_coords, vertexes, *colors);
			}
			else {
				DrawQuad(text_coords, vertexes);
			}
		}
		virtual void draw_quad_3d(const surf_vector2* text_coords, const surf_vector3* vertexes) override{
			DrawImage3d(vertexes, text_coords);
		}
		virtual void draw_quad_nc(float x, float y, float w, float h, float tx, float ty, float tw, float th) override {
			DrawQuad_nc(x, y, w, h, tx, ty, tw, th);
		}
        
        void draw_quad_nc_gradient(float x, float y, float w, float h, float tx, float ty, float tw, float th, const surf_color& up_color, const surf_color& down_color) override
        {
            DrawQuad_nc_gradient(x, y, w, h, tx, ty, tw, th, up_color, down_color);
        }
        
		virtual void draw_quad(float x, float y, float w, float h, float tx, float ty, float tw, float th) override{
			DrawQuad(x, y, w, h, tx, ty, tw, th);
		}
		virtual void draw_triangles(const surf_texture_ptr& texture, const surf_image_point* points, size_t amount) override;
		virtual void draw_lines(const std::vector<surf_vector2>& data) override {
			DrawLines(data);
		}
		virtual void draw_lines_3d(const std::vector<surf_vector3>& data) override {
			DrawLines(data);
		}
		virtual void draw_debug_text() override {
			DrawDebugText();
		}
		virtual void draw_debug_rect(const surf_point& pos, const surf_size& size, const surf_color& clr) override;

		virtual void reset_matrix() override{ ResetMatrix(); }

		virtual void set_blend_enabled(bool enabled) override {
			SetBlendEnabled(enabled);
		}
		virtual void set_blend_type(surf_blend_type type) override{
			SetBlendType(type);
		}
		virtual void set_brush_mode(const float* coordinates, const surf_texture_ptr& tex, surf_brush_mode mode) override{
			if (tex) {
				SetBrushMode(coordinates, sstl::static_pointer_cast<surf_dx_texture>(tex), mode, tex->is_npot());
			}
			else {
				SetBrushMode(coordinates, surf_dx_texture_ptr(), mode, false);
			}
		}
		virtual void set_no_brush() override{
			SetNoBrush();
		}
		virtual void set_viewport(const surf_viewport* view_port) override;
		virtual void set_line_width(float w)override;
		//virtual void set_clip_rect(bool enabled, const surf_nrect& rect) = 0;
		//virtual void set_color(const surf_color& color) = 0;
		virtual void set_depth_test(bool enable_test, bool enable_write) override {
			SetDepthState(enable_test, enable_write);
		}
		virtual void set_polygon_offset(surf_val factor, surf_val units) override;
		virtual void set_face_cull(bool enable) override {
			SetCullEnabled(enable);
		}
		virtual void set_color_mask(bool red, bool green, bool blue, bool alpha) override;
		virtual void set_projection_matrix(const surf_matrix4x4& m) override;
		virtual void set_view_matrix(const surf_matrix4x4& m) override;
		virtual void set_alpha_test(bool enabled, surf_val value) override {
			SetAlphaTest(enabled, value);
		}
		virtual bool is_alpha_test_enabled() const override {
			return crnt_alpha_test;
		}
		virtual surf_val get_alpha_test_ref_value() const override {
			return crnt_pixel_constants_data.alphaRef;
		}
		virtual void set_line_smooth(bool enabled) override{}
		virtual void set_shader(const surf_shader_program_ptr& shader) override {
			SetShader(shader);
		}

		virtual surf_shader_program_ptr get_shader() const override;

		virtual size_t get_max_vertexes() const override {
			return MAX_VERTICES;
		}
		virtual size_t get_max_texture_units() const override {
			return MAX_TEXTURE_UNITS;
		}

		virtual bool    get_last_graphics_error(surf_string& error_msg) override {
			return false;
		}
		virtual bool    get_first_graphics_error(surf_string& error_msg) override{
			return false;
		}


        bool need_init_;
        
		bool is_4444_unsupported;
		bool is_4444_rt_unsupported;
		bool is_565_unsupported;
        
        Microsoft::WRL::ComPtr<ID3D11Device1> d3dDevice;
		DWORD m_feature_level;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext1> d3dContext;
        Microsoft::WRL::ComPtr<ID3D11Texture2D> renderTarget;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;

		Microsoft::WRL::ComPtr<ID3D11RenderTargetView> crnt_renderTargetView;
		Microsoft::WRL::ComPtr<ID3D11DepthStencilView> crnt_depthStencilView;

        Microsoft::WRL::ComPtr<ID2D1Device1> d2dDevice;
        Microsoft::WRL::ComPtr<ID2D1DeviceContext1> d2dContext;
		
		void init_device();
        
		unsigned int pop_flush_counter() override { return 0; }

#ifdef DEBUG_DX
        Microsoft::WRL::ComPtr<ID3D11Debug> m_debug;
#endif
        
		surf_nsize window_size;
        bool    rotate_landscape;
		bool	need_rotate_landscape;
        
		bool draw_to_rt;
        surf_nsize crnt_rt_size;
		bool crnt_clip_enabled;
		surf_rect crnt_clip_rect;
		bool crnt_cull_enabled;

		

        
        Microsoft::WRL::ComPtr<ID3D11InputLayout> simpleInputLayout;
        Microsoft::WRL::ComPtr<ID3D11Buffer> simpleVertexBuffer;
        
		Microsoft::WRL::ComPtr<ID3D11InputLayout> input3dLayout;
		Microsoft::WRL::ComPtr<ID3D11Buffer> vertex3dBuffer;

		Microsoft::WRL::ComPtr<ID3D11InputLayout> input3dBrushLayout;
        
        Microsoft::WRL::ComPtr<ID3D11Buffer> vertexConstantBuffer;
		Microsoft::WRL::ComPtr<ID3D11Buffer> pixelConstantBuffer;
        
        // Constants.
        static const size_t MAX_VERTICES = 2048;
        static const size_t VERTEXES_PER_QUAD = 4;
        static const size_t INDEXES_PER_QUAD = 6;
        
        struct batch_data {
            Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;
            D3D_PRIMITIVE_TOPOLOGY  primitives;
        };
       
        
        Microsoft::WRL::ComPtr<ID3D11Buffer> tex2CoordBuffer;
        
        Microsoft::WRL::ComPtr<ID3D11SamplerState> samplers[4][3];
        
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState[2][2];
        
        Microsoft::WRL::ComPtr<ID3D11RasterizerState> defaultRastState[2][2];
        Microsoft::WRL::ComPtr<ID3D11RasterizerState> clipRastState[2][2];
       
		bool blend_enabled;
		
       
        batch_data  batch_simple;
        batch_data  batch_line;
		batch_data  batch_triangles;
        
        void reset();
        void begin_frame(const surf::surf_nsize& screen_size,bool draw) override;
        void end_frame(bool) override;
        void init();
		void deinit();
		void trim();

		void setup();
        
        /// shaders
        Microsoft::WRL::ComPtr<ID3D11PixelShader> simplePixelShader;
		Microsoft::WRL::ComPtr<ID3D11PixelShader> simplePixelShaderAT;
        Microsoft::WRL::ComPtr<ID3D11PixelShader> noTexPixelShader;
        Microsoft::WRL::ComPtr<ID3D11PixelShader> fontPixelShader;
		Microsoft::WRL::ComPtr<ID3D11PixelShader> fontPixelShaderAT;
        Microsoft::WRL::ComPtr<ID3D11PixelShader> brushPixelShader[ surf_brush_mode_custom ];
		Microsoft::WRL::ComPtr<ID3D11PixelShader> brushPixelShaderAT[surf_brush_mode_custom];
        
        Microsoft::WRL::ComPtr<ID3D11VertexShader> simpleVertexShader;
		Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex3dShader;
		Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex3dBrushShader;

        Microsoft::WRL::ComPtr<ID3D11VertexShader> brushVertexShader;
        Microsoft::WRL::ComPtr<ID3D11InputLayout> brushInputLayout;
        
        void bindBasic();
        void bindFont();
        void bindBrush(surf_brush_mode mode);
        
        
        
        batch_data* crnt_batch;
        unsigned char  crnt_color[4];
		unsigned char  prev_color[4];
        
        surf_dx_texture_ptr crnt_texture_units[MAX_TEXTURE_UNITS];
		Microsoft::WRL::ComPtr<ID3D11SamplerState> crnt_sampler[MAX_TEXTURE_UNITS];
        Microsoft::WRL::ComPtr<ID3D11PixelShader>   crnt_pixel_shader;
		bool crnt_alpha_test;
		VertexShaderConstantBuffer	crnt_vertex_constants_data;
		PixelShaderConstantBuffer	crnt_pixel_constants_data;
        Microsoft::WRL::ComPtr<ID3D11InputLayout>   crnt_input_layout;
        Microsoft::WRL::ComPtr<ID3D11VertexShader>   crnt_vertex_shader;
        
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> crnt_depth_state;
		Microsoft::WRL::ComPtr<ID3D11RasterizerState>	crnt_rast_state;
		unsigned crnt_color_mask;

		void update_blend_state();
		std::map<uint32_t, Microsoft::WRL::ComPtr<ID3D11BlendState1> > blend_states;
		uint32_t crnt_blend_state_hash;

		Microsoft::WRL::ComPtr<ID3D11Buffer>		crnt_i_buffer;
		surf_dx_vbuffer_ptr		crnt_v_buffer;
        
		surf_dx_shader_program_ptr	crnt_shader;

		void SetShader(const surf_shader_program_ptr& prg);

		int GetMaxTextureUnits() const { return 4; }
        bool crnt_premultiplied;
        
        /// text support

		struct shadowInfo
		{
			shadowInfo()
				:draw(false)
			{
			}
			shadowInfo(bool d, const surf_color& c, const surf_size& o)
				: draw(d)
				, color(c)
				, offset(o)
			{
			}
			bool        draw;
			surf_color  color;
			surf_size   offset;
		};
		shadowInfo prevShadow;


        size_t shadow_v_index;
        bool shadow_draw;
        surf_color shadow_color;
        surf_size  shadow_offset;
        bool crnt_texture_font;
        
        void EndDrawText();
        void BeginDrawText();

        void beginShadow( const surf_color& clr, const surf_size& offset);
		void endShadow();
        
        /// brush support
        bool draw_with_brush;
        surf_brush_mode brush_mode;
        surf_dx_texture_ptr brush_texture;
        bool brush_drawed;
        void SetBrushMode(const float* coordinates, const surf_dx_texture_ptr& tex, surf_brush_mode mode , bool npot);
        void SetNoBrush();

		/// mesh suport
		void SetIBuffer(const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer);
		void SetVBuffer(const surf_vbuffer_ptr& buffer);
		bool ResolveLayout();

        void clear(const surf_color& clr, bool depth, float depth_val ) override;
        void clear_depth(float depth_val) override;
        
        void ResetMatrix();
        
        /// state data
        surf_matrix4x4    p_matrix;
		surf_matrix4x4    vp_fix_matrix;
		void update_matrix();
		
        void flush_impl(bool overflow);
	
        
        /// internal
        surf_dx_texture_ptr debug_texture;
        void DrawDebugText();
        surf_dx_texture_ptr GenerateTexture( surf_pixel_format fmt );
        
        surf_byte*  GetTextureFillBuffer( size_t size );
        void SetBlendEnabled(bool enabled);
		void SetBlendType(surf_blend_type type);
		void SetAlphaTest(bool enabled, float value);
        
        /// vertex data
        size_t stored_vertexes;
        size_t offset_vertexes;
        size_t used_indices;
		bool crnt_mode3d;
		
		vertex_simple* map_vertexes();
        vertex_simple* vertexes_data;
		vertex3d* map_vertexes3d();
		vertex3d* vertexes3d_data;

        static const size_t vertex_size = sizeof(vertex_simple);
		static const size_t vertex3d_size = sizeof(vertex3d);
        float* tex2coords_data;
        float* map_tex2coords();
        size_t stored_tex2coords;
        size_t offset_tex2coords;
        
        void set_color( const surf_color& clr ) override {
            float r = clr.r;
            float g = clr.g;
            float b = clr.b;
            float a = clr.a;
            
            if(r > 1.0)
                r = 1.0;
            if(g > 1.0)
                g = 1.0;
            if(b > 1.0)
                b = 1.0;
            if(a > 1.0)
                a = 1.0;
            crnt_color[0] = r*a*255.0f;
            crnt_color[1] = g*a*255.0f;
            crnt_color[2] = b*a*255.0f;
            crnt_color[3] = a*255.0f;
        }

		void push_color()
		{
			prev_color[0] = crnt_color[0];
			prev_color[1] = crnt_color[1];
			prev_color[2] = crnt_color[2];
			prev_color[3] = crnt_color[3];
		}

		void pop_color()
		{
			crnt_color[0] = prev_color[0];
			crnt_color[1] = prev_color[1];
			crnt_color[2] = prev_color[2];
			crnt_color[3] = prev_color[3];
		}
        
        void set_clip_rect( bool enabled, const surf_nrect& rect ) override;
		void SetDrawToRT(bool rt);
		void SetCullEnabled(bool enabled);

        bool begin_batch( batch_data* data , size_t num_vertexes, bool mode3d);
        
#define COPY_COLOR \
    vtx->color[0]=crnt_color[0]; \
    vtx->color[1]=crnt_color[1]; \
    vtx->color[2]=crnt_color[2]; \
    vtx->color[3]=crnt_color[3]
        
		void SetDepthState(bool test, bool write);

        void SetTextureUnit(const surf_dx_texture_ptr& texture, int unit);
        void SetTexture(const surf_dx_texture_ptr& tex,bool font,bool premultiplied = true);
        
		inline void pre_DrawQuad_font() {
			if (shadow_draw) {
				sstl_assert(shadow_v_index >= offset_vertexes);
				sstl_assert(shadow_v_index <= stored_vertexes);
				size_t active_vertexes = stored_vertexes - shadow_v_index;

				LOG_BATCH("DrawQuad_font shadow " << stored_vertexes << "+" << active_vertexes );
				if ((stored_vertexes + active_vertexes + VERTEXES_PER_QUAD * 2) > MAX_VERTICES) {
					EndDrawText();
					shadow_draw = false;
					flush_impl(true);
					shadow_draw = true;
					BeginDrawText();
				}
			}
		}

        void DrawQuad_nc( float x, float y,float w, float h, float tx, float ty, float tw, float th ) {
            SetNoBrush();
            
			pre_DrawQuad_font();

			begin_batch( &batch_simple , VERTEXES_PER_QUAD * (shadow_draw ? 2:1) , false);
            
            size_t indx = stored_vertexes;
			LOG_BATCH( "DrawQuad_nc append " << stored_vertexes << "+" << VERTEXES_PER_QUAD );
            stored_vertexes+=VERTEXES_PER_QUAD;
			
            vertex_simple* vtx = map_vertexes()+indx;
            crnt_transform.transform_nc(x,y,vtx->x,vtx->y);         /// tl
            vtx->tx=tx;vtx->ty=(ty+th);
            COPY_COLOR;
            ++vtx;
            crnt_transform.transform_nc(x+w,y,vtx->x,vtx->y);       /// tr
            vtx->tx=tx+tw;vtx->ty=(ty+th);
            COPY_COLOR;
            ++vtx;
            crnt_transform.transform_nc(x,y+h,vtx->x,vtx->y);      /// bl
            vtx->tx=tx;vtx->ty=ty;
            COPY_COLOR;
            ++vtx;
            crnt_transform.transform_nc(x+w,y+h,vtx->x,vtx->y);     /// br
            vtx->tx=tx+tw;vtx->ty=ty;
            COPY_COLOR;
            ++vtx;
            
            used_indices += INDEXES_PER_QUAD;
            //AddQuad(indx);
        }
        
        void set_src_color_to_byte_color(unsigned char* dest_color, const surf_color& color)
        {
            dest_color[0] = color.r * color.a * 255.0f;
            dest_color[1] = color.g * color.a * 255.0f;
            dest_color[2] = color.b * color.a * 255.0f;
            dest_color[3] = color.a * color.a * 255.0f;
        }
        
        void DrawQuad_nc_gradient(float x, float y, float w, float h, float tx, float ty, float tw, float th,
                                  const surf_color& up_color, const surf_color& down_color)
        {
            SetNoBrush();
            
            pre_DrawQuad_font();

            begin_batch( &batch_simple , VERTEXES_PER_QUAD * (shadow_draw ? 2:1) , false);
            
            size_t indx = stored_vertexes;
            LOG_BATCH( "DrawQuad_nc append " << stored_vertexes << "+" << VERTEXES_PER_QUAD );
            stored_vertexes+=VERTEXES_PER_QUAD;
            
            vertex_simple* vtx = map_vertexes()+indx;
            crnt_transform.transform_nc(x,y,vtx->x,vtx->y);         /// tl
            vtx->tx=tx;vtx->ty=(ty+th);
            set_src_color_to_byte_color(vtx->color, down_color);
            ++vtx;
            crnt_transform.transform_nc(x+w,y,vtx->x,vtx->y);       /// tr
            vtx->tx=tx+tw;vtx->ty=(ty+th);
            set_src_color_to_byte_color(vtx->color, down_color);
            ++vtx;
            crnt_transform.transform_nc(x,y+h,vtx->x,vtx->y);      /// bl
            vtx->tx=tx;vtx->ty=ty;
            set_src_color_to_byte_color(vtx->color, up_color);
            ++vtx;
            crnt_transform.transform_nc(x+w,y+h,vtx->x,vtx->y);     /// br
            vtx->tx=tx+tw;vtx->ty=ty;
            set_src_color_to_byte_color(vtx->color, up_color);
            ++vtx;
            
            used_indices += INDEXES_PER_QUAD;
        }
        
        void DrawQuad( float x, float y,float w, float h, float tx, float ty, float tw, float th ) {
            SetNoBrush();
			pre_DrawQuad_font();

            begin_batch( &batch_simple , VERTEXES_PER_QUAD * (shadow_draw ? 2:1) , false);
            
//            SetNoBrush();
            
            size_t indx = stored_vertexes;
			LOG_BATCH( "DrawQuad append " << stored_vertexes << "+" << VERTEXES_PER_QUAD );
            stored_vertexes+=VERTEXES_PER_QUAD;
			vertex_simple* vtx = map_vertexes()+indx;
            
            crnt_transform.transform(x,y,vtx->x,vtx->y);         /// tl
            vtx->tx=tx;vtx->ty=ty+th;
            COPY_COLOR;
            ++vtx;
            crnt_transform.transform(x+w,y,vtx->x,vtx->y);       /// tr
            vtx->tx=tx+tw;vtx->ty=ty+th;
            COPY_COLOR;
            ++vtx;
            crnt_transform.transform(x,y+h,vtx->x,vtx->y);      /// bl
            vtx->tx=tx;vtx->ty=ty;
            COPY_COLOR;
            ++vtx;
            crnt_transform.transform(x+w,y+h,vtx->x,vtx->y);     /// br
            vtx->tx=tx+tw;vtx->ty=ty;
            COPY_COLOR;
            ++vtx;
            
            used_indices += INDEXES_PER_QUAD;
        }


#define VERTEX(func,i)\
crnt_transform.func(v[i*2],v[i*2+1],vtx->x,vtx->y);\
vtx->tx = t[i*2];\
vtx->ty = t[i*2+1];\
COPY_COLOR;\
++vtx;
        
#ifdef __GNUC__
#define likely(x) __builtin_expect((x),1)
#else
#define likely(x) x
#endif
        
        void DrawQuad( const float* t, const float* v ) {
			endShadow();
            if (draw_with_brush && brush_drawed) SetNoBrush();
//
            begin_batch( &batch_simple , VERTEXES_PER_QUAD , false);
            
            size_t indx = stored_vertexes;
			LOG_BATCH( "DrawQuad_ff append " << stored_vertexes << "+" << VERTEXES_PER_QUAD );
            stored_vertexes+=VERTEXES_PER_QUAD;
			vertex_simple* vtx = map_vertexes()+indx;
            
            if ( likely( !crnt_transform.is_complex() ) ) {
                VERTEX(transform_nc,0)
                VERTEX(transform_nc,1)
                VERTEX(transform_nc,2)
                VERTEX(transform_nc,3)
            } else {
                VERTEX(transform,0)
                VERTEX(transform,1)
                VERTEX(transform,2)
                VERTEX(transform,3)
            }
            used_indices += INDEXES_PER_QUAD;
            if (draw_with_brush) brush_drawed = true;
            //AddQuad(indx);
        }
        
#undef VERTEX
        
        void DrawQuad(const float* t, const float* v,const surf_image_corners_color& colors) {
			endShadow();
            if (draw_with_brush && brush_drawed) SetNoBrush();
//            beginPrimitives( &elementsQuads );
//            if ( vertexes_size + QUAD_VERTEXES > MAX_VERTICES ) flush();
//            size_t indx = vertexes_size;
//            vertexes_size += QUAD_VERTEXES;
            
            begin_batch( &batch_simple , VERTEXES_PER_QUAD , false);
            
            size_t indx = stored_vertexes;
			LOG_BATCH( "DrawQuad_ff_c append " << stored_vertexes << "+" << VERTEXES_PER_QUAD );
            stored_vertexes+=VERTEXES_PER_QUAD;
			vertex_simple* vtx = map_vertexes()+indx;
            
#define VERTEX(i)\
{crnt_transform.transform(v[i*2],v[i*2+1],vtx->x,vtx->y);\
vtx->tx = t[i*2];\
vtx->ty = t[i*2+1];\
const float premul = colors[i].a;\
vtx->color[0]=colors[i].r*crnt_color[0]*premul;\
vtx->color[1]=colors[i].g*crnt_color[1]*premul;\
vtx->color[2]=colors[i].b*crnt_color[2]*premul;\
vtx->color[3]=crnt_color[3]*premul;}\
++vtx;\

            VERTEX(0)
            VERTEX(1)
            VERTEX(2)
            VERTEX(3)
            
#undef VERTEX
            used_indices += INDEXES_PER_QUAD;
            if (draw_with_brush) brush_drawed = true;
            //AddQuad(indx);
        }

		void DrawImage3d(const surf_vector3* positions, const surf_point* tex) {
			endShadow();
			if (draw_with_brush && brush_drawed) SetNoBrush();
			begin_batch(&batch_simple, VERTEXES_PER_QUAD,true);

			size_t indx = stored_vertexes;
			LOG_BATCH("DrawImage3d append " << stored_vertexes << "+" << VERTEXES_PER_QUAD);
			stored_vertexes += VERTEXES_PER_QUAD;
			vertex3d* vtx = map_vertexes3d() + indx;

#define VERTEX(i)\
        vtx->x = positions[i].x;\
        vtx->y = positions[i].y;\
        vtx->z = positions[i].z;\
        vtx->tx = tex[i].x;\
        vtx->ty = tex[i].y;\
        COPY_COLOR;\
        ++vtx;\

			VERTEX(0)
				VERTEX(1)
				VERTEX(2)
				VERTEX(3)

#undef VERTEX
			used_indices += INDEXES_PER_QUAD;
			if (draw_with_brush) brush_drawed = true;
		}


		template < class Ctr >
    void DrawLines( const Ctr& begin, const Ctr& end ) {
        size_t amount = std::distance(begin,end);
        if (!amount) return;
        
        if ( stored_vertexes + amount > MAX_VERTICES ) flush_impl(true);
        size_t indx = stored_vertexes;
		LOG_BATCH( "DrawQuad lines " << stored_vertexes << "+" << amount );
        stored_vertexes+=amount;
        vertex_simple* vtx = map_vertexes()+indx;
        for( Ctr i = begin; i != end; ++i ) {
            crnt_transform.transform(i->x,i->y,vtx->x,vtx->y);
            COPY_COLOR;
            ++vtx;
        }
        used_indices += amount;
    }
    
    template < class Ctr >
    void DrawLines( const Ctr& points ) {
		endShadow();
        sstl_assert( (points.size() & 1) == 0 );
        SetNoBrush();
        SetTexture(surf_dx_texture_ptr(),false);
		begin_batch( &batch_line, points.size() , false); /// @todo
        typename Ctr::const_iterator begin = points.begin();
        typename Ctr::const_iterator end = points.end();
        while (begin!=end) {
            size_t dist = std::distance(begin,end);
			size_t batch = dist > (MAX_VERTICES - stored_vertexes) ? (MAX_VERTICES - stored_vertexes) : dist;
            typename Ctr::const_iterator xend = begin;
            std::advance(xend,batch);
            this->DrawLines(begin,xend);
            begin = xend;
        }
    }
    };
    
    
    
    /*
    void DrawLines( const std::vector<surf_vector3>::const_iterator& begin, const std::vector<surf_vector3>::const_iterator& end ) {
        size_t amount = std::distance(begin,end);
        if (!amount) return;
        
        if ( vertexes3d_size + amount > MAX_VERTICES ) flush();
        size_t indx = vertexes3d_size;
        vertexes3d_size+=amount;
        vertex3d* vtx = &vertexes3d[indx];
        for( std::vector<surf_vector3>::const_iterator i = begin; i != end; ++i ) {
            /// @todo
            crnt_transform.transform(i->x,i->y,vtx->x,vtx->y);
            vtx->z = i->z;
            COPY_COLOR;
            ++vtx;
        }
        
        primitivesAmount+=amount/2;
    }*/

	extern dx_context_data* render_ctx;
    
END_NAMESPACE_SURF_DX

#endif /*SURF_DX_CONTEXT_H_INCLUDED*/
