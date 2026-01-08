//
//  surf_batching.h
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//


#ifndef SURF_METAL_BATCHING_H
#define SURF_METAL_BATCHING_H

#define RENDERTARGETS_SUPPORTED

#include "../surf_config.h"
#ifdef USE_METAL_RENDER

#include "../../surf_transform2d.h"
#include "../../surf_matrix4.h"
#include "../../surf_3d_camera.h"
#include "../../surf_buffer.h"
#include "surf/surf_image_info.h"
#include "sqf/sqf_direct_texture.h"
#include "surf_metal_buffer_pull.h"
#include "../surf_render_interface.h"
#include "../surf_texture.h"

#import <simd/simd.h>
#import <semaphore.h>

#ifdef __OBJC__
@class metal_hadrware_impl;
@class MTLRenderPipelineColorAttachmentDescriptor;
@class MTLVertexDescriptor;
@protocol MTLRenderCommandEncoder;
@protocol MTLBuffer;
@protocol MTLSamplerState;
#else
struct metal_hadrware_impl;
struct MTLRenderPipelineColorAttachmentDescriptor;
struct MTLVertexDescriptor;
struct MTLBuffer;
struct MTLSamplerState;
#endif
struct batch_data;
struct render_context;


NAMESPACE_SURF_METAL

struct AttachementsDescriptor;

class surf_metal_ibuffer;
class surf_metal_vbuffer;

struct surf_metal_shader_program;
typedef sstl::shared_ptr<surf_metal_shader_program> surf_metal_shader_program_ptr;
class surf_metal_texture;
typedef sstl::intrusive_ptr<surf_metal_texture> surf_metal_texture_ptr;

class surf_metal_texture;
typedef sstl::intrusive_ptr<surf_metal_texture> surf_gl_texture_ptr;

static const size_t MAX_TEXTURE_UNITS = 8;

struct simple_vertex
{
    float x, y;
    float tx, ty;
    float color[4];
};
static const size_t vertex_size = sizeof(simple_vertex);

struct vertex3d
{
    float x, y, z;
    float tx, ty;
    float color[4];
};
static const size_t vertex3d_size = sizeof(vertex3d);

typedef uint16_t index;

typedef struct
{
    simd::float4x4 modelViewProjectionMatrix;
    simd::float4x4 modelViewMatrix;
    simd::float3x3 normalMatrix;
} Uniforms;
struct surf_metal_buffer_pull_impl;
typedef sstl::shared_ptr<surf_metal_buffer_pull> surf_metal_buffer_pull_ptr;

typedef std::vector<uint16_t> index_vector;

class surf_gl_buffer;


struct surf_batching : surf_render_interface
{
    metal_hadrware_impl* m_impl;
private:
    render_context* m_ctx;
public:
    void set_render_ctx(render_context* ctx);
#ifdef __OBJC__
    id<MTLRenderCommandEncoder> encoder();
#endif
    bool have_encoder() const { return m_ctx != 0; }
    typedef void (surf_transform::*transform_func_t)(surf_val, surf_val, surf_val&, surf_val&) const;
    void update_current_state();
    
    

    surf_batching();
    ~surf_batching();
    
    
    

    void reset();
    void begin_frame(const surf::surf_nsize& screen_size,bool draw_frame) override;
    void end_frame(bool draw_frame) override;
    void init();
    void ResetMatrix();
    void SetBlendEnabled(const bool enabled);
    void SetBlendType(surf::surf_blend_type type);
    void SetAlphaTest(bool enabled, float alphaRef);
    void set_clip_rect(bool enabled, const surf::surf_nrect& rect) override;
    
	void beginShadow(const surf::surf_color& clr, const surf::surf_size& offset);
	void endShadow();

    surf_gl_texture_ptr GenerateTexture(surf_pixel_format fmt);
   
    void SetShader(const surf::surf_shader_program_ptr& prg);
    void SetTexture(const surf_metal_texture_ptr& texture, bool font, bool premultiplied = true);
    void DrawDebugText();
    void flush() override;
    void SetBrushMode(const float* coordinates, const surf_metal_texture_ptr& tex, surf_brush_mode mode , bool npot) ;
    void SetNoBrush();
    void SetViewport(const surf::surf_viewport* vp);
    void ReleaseTexture(surf_gl_texture_ptr& tex);
    surf_byte*  GetTextureFillBuffer(size_t size);
    void DrawQuad_nc(float x, float y, float w, float h, float tx, float ty, float tw, float th);
    void DrawQuad(float x, float y, float w, float h, float tx, float ty, float tw, float th);
    void DrawQuad(const float* t, const float* v);
    void DrawQuad(const float* t, const float* v,const surf_image_corners_color& colors);
    void BeginDrawText();
    void EndDrawText();
    
    void SetTextureUnit(const surf_gl_texture_ptr& texture, unsigned int unit);
    void set_color(const surf_color& c) override;
    void push_color( ) override;
    void pop_color( ) override;
    void SetColor(float r, float g, float b, float a);
    void finish();
    void deinit();
    void clear(const surf::surf_color& clr, bool depth, float depth_val ) override;
    void clear_depth(float depth_val) override;
    void SetDepthState(bool test, bool write);
    void SetCullEnabled(bool enabled);
    void SetColorMask(const bool r, const bool g, const bool b, const bool a);
    
    void set_ibuffer( surf_metal_ibuffer* buffer ) ;
    void set_vbuffer( surf_metal_vbuffer* buffer) ;
    
    
    static size_t GetMaxTextureUnits();
    void AddQuad();
    
    void begin_batch(batch_data* pr, bool mode3d = false);
    void begin_draw_lines(bool mode3d);
    template <class Ctr> void draw_lines(const Ctr& begin, const Ctr& end) {
        size_t amount = std::distance(begin,end);
        if (!amount) return;
        
        begin_draw_lines(false);
        if (!vertexes.has_storage(amount)) {
            flush();
            vertexes.alloc_new();
        }
        simple_vertex* vtx = vertexes.pointer();
        for( Ctr i = begin; i != end; ++i ) {
            crnt_transform.transform(i->x,i->y,vtx->x,vtx->y);
            vtx->color[0] = crnt_color[0];\
            vtx->color[1] = crnt_color[1];\
            vtx->color[2] = crnt_color[2];\
            vtx->color[3] = crnt_color[3];
            ++vtx;
        }
        vertexes.mark_used(amount);
        
        primitivesAmount+=amount/2;
    }
    template <class Ctr> void DrawLines(const Ctr& points) {
        endShadow();
        sstl_assert( (points.size() & 1) == 0 );
        SetNoBrush();
        
        if (vertexes3d.used_elements() != 0) flush();
        begin_draw_lines(false);
        typename Ctr::const_iterator begin = points.begin();
        typename Ctr::const_iterator end = points.end();
        while (begin!=end) {
            size_t dist = std::distance(begin,end);
            size_t batch = dist > MAX_VERTICES/2 ? MAX_VERTICES/2 : dist;
            typename Ctr::const_iterator xend = begin;
            std::advance(xend,batch);
            this->draw_lines(begin,xend);
            begin = xend;
        }
    }
    void DrawLines(const std::vector<surf_vector3>::const_iterator& begin, const std::vector<surf_vector3>::const_iterator& end);
    void Draw3dLines(const std::vector<surf_vector3>& points);
    void DrawImage3d(const surf_vector3* positions, const surf_point* tex) ;
    void DrawRect(const surf_point& pos, const surf_size& size, const surf_color& clr);
    void build_shaders();
    surf_metal_shader_program_ptr GetShader(const sqc::sqc_string& name, surf::surf_vshader_ptr vert_shader, surf::surf_fshader_ptr frag_shader);
    surf_metal_shader_program_ptr GetFont();
    surf_metal_shader_program_ptr GetBasic();
    surf_metal_shader_program_ptr GetBrush(surf::surf_brush_mode mode);
    surf_metal_shader_program_ptr get_default_shader();
    void update_depth_state();
    
    const AttachementsDescriptor* getAttachementDescriptor(uint32_t& hash);

    surf::surf_matrix4x4 p_matrix;
    surf::surf_matrix4x4 vp_matrix;
    surf::surf_matrix4x4 m_depth_fix_matrix;
    bool blend_enabled;
    uint32_t color_mask : 4;

    surf_nrect  crntClipRect;
    bool crntClipEnabled;
    bool need_initialize;

    index_vector indices;
    index_vector quad_indices;
    index_vector line_indices;
    index_vector triangle_indices;
    std::vector<surf::surf_color> colors;
    std::vector<surf::surf_vector2> tex_coords;
    
    surf_metal_vertex_pool_t<simple_vertex> vertexes;
    surf_metal_vertex_pool_t<vertex3d> vertexes3d;
    surf_metal_vertex_pool_t<float> tex2coords;
    
    surf_metal_buffer_pull  uniforms_buffer_pool;
    
    size_t m_texture_offset;
    surf_metal_shader_program_ptr m_external_shader;
    surf_vbuffer_ptr		m_current_v_buffer;
    surf_metal_texture_ptr m_empty_image;
    
#ifdef __OBJC__
    id<MTLBuffer>   m_empty_buffer;
    id<MTLSamplerState> m_samplers[3][2][2][2];
    id <MTLSamplerState> get_sampler(surf::surf_draw_image_flags tile,bool mipmaps,surf::surf_gl_image_filtering filtering);
#else
    MTLBuffer*      m_empty_buffer;
    MTLSamplerState* m_samplers[3][2][2];
#endif

    bool m_depth_test;
    bool m_write;
    
    static const size_t MAX_VERTICES = 1024*4;
    static const size_t VERTICES_PER_QUAD = 4;
    static const size_t INDICES_PER_QUAD = 6;
    static const size_t QUAD_VERTEXES = 4;
    
    bool draw_with_brush;
    bool brush_drawn;
    size_t primitivesAmount;
    float crnt_color[4];
    float prev_color[4];
    
    batch_data* crnt_batch;
    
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
    
    bool shadow_draw;
    surf_color shadow_color;
    surf_size shadow_offset;
    
    shadowInfo prevShadow;
    
    simple_vertex* shadow_v_start;
    surf_brush_mode brush_mode;
    bool crnt_alpha_test;
    float crnt_alpha_ref;
    bool crnt_cull_enabled;
    bool crnt_depth_enabled;
    bool crnt_depth_write_enabled;
    surf_metal_texture_ptr debug_texture;
    surf_byte*  m_texture_fill_buffer;
    size_t m_texture_fill_buffer_size;
    
    surf_fshader_ptr simple_pixel_shader;
    surf_fshader_ptr simple_pixel_shader_at;
    surf_fshader_ptr no_tex_pixel_shader;
    surf_fshader_ptr brush_pixel_shader_additive;
    surf_fshader_ptr brush_pixel_shader_additive_at;
    surf_fshader_ptr brush_pixel_shader_mask_alpha;
    surf_fshader_ptr brush_pixel_shader_mask_alpha_at;
    surf_fshader_ptr brush_pixel_shader_mask_alpha_inv;
    surf_fshader_ptr brush_pixel_shader_mask_alpha_inv_at;
    surf_fshader_ptr brush_pixel_shader_multiply;
    surf_fshader_ptr brush_pixel_shader_multiply_at;
    surf_fshader_ptr brush_pixel_shader_overlay;
    surf_fshader_ptr brush_pixel_shader_overlay_at;
    surf_fshader_ptr font_pixel_shader;
    surf_fshader_ptr font_pixel_shader_at;
    
    surf::surf_vshader_ptr simple_vertex_shader;
    surf::surf_vshader_ptr vertex3d_shader;
    surf::surf_vshader_ptr brush_vertex_shader;
    surf::surf_vshader_ptr brush_vertex3d_shader;
    
    std::map<uint32_t,AttachementsDescriptor> m_attachement_descr;
    
    MTLVertexDescriptor*    simple_vertex_descriptor;
    MTLVertexDescriptor*    vertex3d_descriptor;
    MTLVertexDescriptor*    brush_vertex_descriptor;
    MTLVertexDescriptor*    vertex3d_brush_descriptor;
    
    surf_metal_texture_ptr m_brush;
    surf_metal_texture_ptr crnt_texture_units[MAX_TEXTURE_UNITS];
    bool crnt_texture_font;
    bool crnt_mode3d;
    bool build_shaders_required;
    typedef std::map<sqc::sqc_string, surf_metal_shader_program_ptr> shader_program_map;
    shader_program_map shader_programs;
    
    
    /// implement interface
    virtual bool is_need_invert_vertical_target_image() const override { return false; }
    
    //virtual void begin_frame( const surf_nsize& size, bool draw ) override;
    //virtual void end_frame( bool draw ) override;
    virtual void begin_marked_group( const char* name ) override;
    virtual void end_marked_group(const char*) override;
    //virtual void clear(const surf_color &clr, bool depth, float depth_val) override;
    //virtual void clear_depth( float depth_val ) override;
    virtual void clear_stencil( unsigned int mask, int val ) override {};
    virtual void reset_to_2d() override {}
    
    virtual surf_texture_ptr create_texture(surf_pixel_format fmt) override;
    virtual void release_texture( surf_texture_ptr& texture ) override;
    virtual void set_texture( const surf_texture_ptr& texture, bool is_font , bool premultiplied = true ) override;
    virtual void set_texture_unit( const surf_texture_ptr& texture, unsigned int slot ) override;
    virtual surf::surf_nsize calc_texture_size(const surf_nsize& size, bool allow_npot) const override { return size; }
    virtual bool check_error(const surf_string& texture_name, surf_pixel_format format) override { return false; }
    
    virtual void begin_shadow( const surf_color& color, const surf_size& offset ) override;
    virtual void end_shadow() override;
    virtual void push_shadow( ) override;
    virtual void pop_shadow( ) override;

    virtual void begin_draw_text() override {
        BeginDrawText();
    }
    virtual void end_draw_text() override {
        EndDrawText();
    }
    virtual void draw_quad( const float* text_coords, const float* vertexes , const surf_image_corners_color* colors = 0 ) override {
        if (colors) {
            DrawQuad(text_coords, vertexes, *colors);
        } else {
            DrawQuad(text_coords, vertexes);
        }
    }
    virtual void draw_quad_3d( const surf_vector2* text_coords, const surf_vector3* vertexes ) override {
        DrawImage3d(vertexes, text_coords);
    }
    virtual void draw_quad_nc(float x, float y, float w, float h, float tx, float ty, float tw, float th) override {
        DrawQuad_nc(x, y, w, h, tx, ty, tw, th);
    }
    virtual void draw_quad(float x, float y, float w, float h, float tx, float ty, float tw, float th) override {
        DrawQuad(x, y, w, h, tx, ty, tw, th );
    }
    virtual void draw_triangles( const surf_texture_ptr& texture, const surf_image_point* points, size_t amount ) override;
    virtual void draw_lines( const std::vector<surf_vector2>& data) override {
        DrawLines(data);
    }
    virtual void draw_lines_3d( const std::vector<surf_vector3>& data ) override {
        DrawLines(data);
    }
    virtual void draw_debug_text() override {
        DrawDebugText();
    }
    
    virtual void draw_debug_rect(const surf_point& pos, const surf_size& size, const surf_color& clr) override {
        DrawRect(pos, size, clr);
    }

    virtual void reset_matrix() override {
        ResetMatrix();
    }
    
    virtual void set_stencil_test_enabled( bool enabled ) override { }
    virtual bool get_stencil_test_enabled() override { return false; }
    virtual void set_stencil_func( surf_stencil_func func, int val, unsigned int mask ) override { }
    virtual void set_stencil_mask( unsigned int mask ) override { }
    virtual void set_stencil_op( surf_stencil_op fail, surf_stencil_op zfail, surf_stencil_op pass ) override { }
    
    virtual void set_blend_enabled(bool enabled) override {
        SetBlendEnabled(enabled);
    }
    virtual void set_blend_type( surf_blend_type type ) override {
        SetBlendType(type);
    }
    virtual void set_brush_mode(const float* coordinates, const surf_texture_ptr& tex, surf_brush_mode mode ) override;
    virtual void set_no_brush() override {
        SetNoBrush();
    }
    virtual void set_viewport( const surf_viewport* view_port  ) override {
        SetViewport(view_port);
    }
    virtual void set_line_width( float w ) override {
        // ?
    }
    //virtual void set_clip_rect( bool enabled, const surf_nrect& rect ) override;
    //virtual void set_color( const surf_color& color ) override;
    virtual void set_depth_test( bool enable_test, bool enable_write ) override {
        SetDepthState(enable_test, enable_write);
    }
    virtual void set_polygon_offset( surf_val factor, surf_val units) override {
        /// ?
    }
    virtual void set_face_cull( bool enable ) override {
        SetCullEnabled(enable);
    }
    virtual void set_color_mask( bool red,  bool green,  bool blue,  bool alpha) override {
        SetColorMask(red, green, blue, alpha);
    }
    virtual void set_projection_matrix( const surf_matrix4x4& m ) override {
        flush();
        p_matrix = m;
        vp_matrix = m_depth_fix_matrix * p_matrix * crnt_view_matrix;
    }
    virtual void set_view_matrix( const surf_matrix4x4& m) override {
        flush();
        crnt_view_matrix = m;
        vp_matrix = m_depth_fix_matrix * p_matrix * crnt_view_matrix;
    }
    virtual void set_alpha_test( bool enabled, surf_val value ) override {
        SetAlphaTest(enabled, value);
    }
	virtual bool is_alpha_test_enabled() const override {
        return crnt_alpha_test;
    }
    virtual surf_val get_alpha_test_ref_value() const override {
        return crnt_alpha_ref;
    }
    virtual void set_line_smooth( bool enabled ) override {
        ///
    }
    virtual void set_shader( const surf_shader_program_ptr& shader ) override {
        SetShader( shader );
    }
    
    virtual surf_shader_program_ptr get_shader() const override;
    
    virtual size_t get_max_vertexes() const override {
        return 1024;
    }
    virtual size_t get_max_texture_units() const override {
        return MAX_TEXTURE_UNITS;
    }
    
    virtual bool    get_last_graphics_error(surf_string& error_msg) override;
    virtual bool    get_first_graphics_error(surf_string& error_msg) override;
    
    void draw_quad_nc_gradient(float x, float y, float w, float h, float tx, float ty, float tw, float th, const surf_color& up_color, const surf_color& down_color) override
    {
        DrawQuad_nc(x, y, w, h, tx, ty, tw, th);
    }
private:
    unsigned int m_flush_counter = 0;
public:
    unsigned int pop_flush_counter() override
    {
        unsigned int flush_counter = m_flush_counter;
        m_flush_counter = 0;
        return flush_counter;
    }
};

extern surf_batching& render_ctx;

END_NAMESPACE_SURF_METAL

#endif /*USE_METAL_RENDER*/
#endif /* SURF_METAL_BATCHING_H */
