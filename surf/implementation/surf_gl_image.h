//
//  surf_gl_image.h
//  aCountry
//
//  Created by Андрей Куницын on 3/20/12.
//  Copyright (c) 2012 __MyCompanyName__. All rights reserved.
//

#ifndef aCountry_surf_gl_image_h
#define aCountry_surf_gl_image_h

#include <string.h>
#include <stdio.h>
#include <algorithm>

#include "surf/surf_defs.h"
#include "surf_render_interface.h"
#include "surf_texture.h"


#include "sstl/sstl_profiler.h"
#include "../surf_defs.h"
#include "../surf_image_info.h"

//#define SURF_DEBUG_IMAGES


NAMESPACE_SURF

surf_byte*  get_texture_fill_buffer(size_t size);

/// opengl image filtering mode
/**
 * @internal
 */


/// opengl image management wrapper
/**
 *  @internal
 */
class surf_gl_image;
using surf_gl_image_ptr = sstl::intrusive_ptr<surf_gl_image>;
class surf_gl_image : public sstl::intrusive_ref_counter {

private:
#ifdef SURF_DEBUG_IMAGES
    static surf_gl_image* m_head_link;
    surf_gl_image*  m_link_prev;
    surf_gl_image*  m_link_next;
#endif
    surf_texture_ptr    texture;
    bool    premultiplied_alpha;
    static const surf_nsize m_empty_tex_size;
public:
    surf_render_interface*   render_ctx;



    surf_gl_image( const surf_string& n,  surf_graphics_server* server);
    ~surf_gl_image() override;
    void bind(int texture_unit = 0);
    
    inline bool managed_by_graphics_server() const {
        return m_managed_by_graphics_server;
    }

	const surf_string& get_texture_name() { return texture_name; }
    
    const surf_texture_ptr& get_texture() const { return texture; }
    bool get_inverted_vertical() const { return inverted_vertical; }
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    inline bool is_premultiplied_alpha() const {
        return premultiplied_alpha;
    }
#endif
    
    
#ifdef SURF_DEBUG_IMAGES
    void dump() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        surf_gl_image* image = this;
        surf_info() << "--------------------------------------";
        surf_info() << "image '" << image->texture_name << "'" ;
        surf_info() << "size: " << image->get_raw_size()
                    << " scale: " << image->m_scale
                    << " bpp: " << get_format_bytes_per_pixel(image->get_format())
                    << " mem: " << image->get_memory();
#endif
    }

    static void dump_all_textures() {
        surf_info() << "--------------- begin dump textures -----------------";
        surf_gl_image* link = m_head_link;
        while ( link ) {
            surf_gl_image* image = link;
            if (!image->managed_by_graphics_server()){
                image->dump();
        }
            link = link->m_link_next;
        }
        link = m_head_link;
        surf_info() << "--------------- managed by server -----------------";
        while ( link ) {
            surf_gl_image* image = link;
            if (image->managed_by_graphics_server()){
                image->dump();
            }
            link = link->m_link_next;
        }
        surf_info() << "--------------- end dump textures -----------------";
    }
#endif
    
    
    void clear();

    surf_pixel_format get_format() const { return texture ? texture->get_format() : surf_pixel_format_unknown; }

#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf_dword get_memory() const;
    bool create( const surf_texture_ptr& texture_ , const surf::surf_nsize& size, surf_val scale );

#endif
    
    bool precalc_memory( surf_image_info const &image_info,
                        surf_create_image_info const &create_info,
                        surf_nsize& texture_raw_size);
    
    inline void set_subimage_data( surf_byte const* data, int x, int y, int w, int h) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        if (texture)
        {
            bind();
            texture->update(x, y, w, h, (unsigned char*) data );
        }
#endif
    }

    static int calc_mip_levels(surf_nsize size) {
        int levels = 1;
        while (true) {
            if (size.cx>1)
                size.cx = size.cx / 2;
            if (size.cy>1)
                size.cy = size.cy / 2;
            if (size.cx == 1 && size.cy==1)
                break;
            ++levels;
        }
        return levels;
    }
    
    bool set_image_data( surf_image_info const &image_info, surf_create_image_info const &create_info );
    
    //-------------------------------------------------------
    void draw( surf_point const &p1,
              surf_point const &p2,
              surf_point const &p3,
              surf_point const &p4,
              surf_rect const &_rect_from, 
              surf_draw_image_flags tile ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        bool rotate = (tile & draw_image_rotated) == draw_image_rotated;
        bool mirror = (tile & draw_image_mirrored) == draw_image_mirrored;
        bool v_mirror = (tile & draw_image_v_mirrored) == draw_image_v_mirrored;

        surf::surf_rect rect_from = _rect_from;
        
        bind();
        
        if (!texture)
            return;
        
        rect_from *= (1.0f/m_scale);
        
        surf_point top_left = p1;
        surf_point bottom_left = p2;
        surf_point top_right = p3;
        surf_point bottom_right = p4;
        
        if( mirror ) {
            std::swap( top_left, top_right );
            std::swap( bottom_left, bottom_right );
        }
        
        if( v_mirror ) {
            std::swap( top_left, bottom_left );
            std::swap( top_right, bottom_right );
        }       
                        
        float vertices[8] = { top_left.x, top_left.y,
                                bottom_left.x, bottom_left.y, 
                                top_right.x, top_right.y, 
                                bottom_right.x, bottom_right.y };
        
        const surf_nsize& texture_raw_size = texture ? texture->get_size() : m_empty_tex_size;
        
        float xl  = (rect_from.x) / texture_raw_size.cx ;
        float yt  = (rect_from.y) / texture_raw_size.cy;
        float xr  = (rect_from.x + rect_from.cx) / texture_raw_size.cx;
        float yb  = (rect_from.y + rect_from.cy) / texture_raw_size.cy;
        
        float coordinates[8] = { xl, yt, xl, yb, xr, yt, xr, yb };
        
        if( rotate ) 
        {
            coordinates[0] = xr;
            coordinates[1] = yt;
            coordinates[2] = xl;
            coordinates[3] = yt;
            coordinates[4] = xr;
            coordinates[5] = yb;
            coordinates[6] = xl;
            coordinates[7] = yb;
        }
        
        render_ctx->draw_quad( coordinates, vertices  );
#endif
    }

    
   ///
   /// Быстрое изменение данных в текстуре. Если текстура имеет меньший размер (get_raw_size()),
   /// чем необходимо, или неподходящий формат, используйте clear() и set_image_data
   ///
   bool reset_image_data(surf_image_info const &image_info ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
       sstl_assert(texture);
       sstl_assert(image_info.size.cx <= texture->get_size().cx && image_info.size.cy <= texture->get_size().cy);
       
       surf_byte const *raw = image_info.get_data();
       
       sstl_assert(raw);
   
       texture_size = image_info.size;
   
       bind();
          
       return reset_image_data_impl(raw);
#else
       return true;
#endif
    }

#ifndef SQC_OBJECT_DISABLE_DRAWING
    void* lock_image_memory()
    {
        if (texture) return texture->lock();
        return 0;
    }
    
    void unlock_image_memory()
    {
        if (texture) texture->unlock();
    }
    
    void override_have_alpha(bool have_alpha){
        m_override_have_alpha = have_alpha;
    }
    
    static bool is_power_of_two(int number)
    {
        return ((number - 1) & number) == 0;
    }
    
    //-------------------------------------------------------
    
    bool is_npot_texture() const  {
        return texture ? texture->is_npot() : false;
    }
#endif
    
    bool draw_tiled_texture_npot(surf_rect const &rect_to, surf_rect const &_rect_from, surf_draw_image_flags tile ,const surf_image_corners_color* colors)
    {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        if(!(tile & tile_flag_both) || (is_power_of_two(_rect_from.cx) && is_power_of_two(_rect_from.cy)))
        {
            return false;
        }
        
        const surf_nsize& texture_raw_size = texture ? texture->get_size() : m_empty_tex_size;
        
        int horizontalTileRepeatCount = tile & tile_flag_horz
            ? static_cast<int>(rect_to.cx / texture_raw_size.cx)
            : 1;
        
        int verticalTileRepeatCount = tile & tile_flag_vert
            ? static_cast<int>(rect_to.cy / texture_raw_size.cy)
            : 1;
        
        if(horizontalTileRepeatCount == 0)
        {
            horizontalTileRepeatCount = 1;
        }
        
        if(verticalTileRepeatCount == 0)
        {
            verticalTileRepeatCount = 1;
        }
        
        float rectToWidth = rect_to.cx / static_cast<float>(horizontalTileRepeatCount);
        float rectToHeight = rect_to.cy / static_cast<float>(verticalTileRepeatCount);
        
        surf_rect base_rect(0, 0, rectToWidth, rectToHeight);
        float coordinates[8];
        
        calc_texture_coordinates(coordinates, rect_to, _rect_from, tile);
        
        tile &= ~tile_flag_both;
        
        for(float x = rect_to.x; x < rect_to.x + rect_to.cx;)
        {
            float nextX = x + rectToWidth;
            
            for(float y = rect_to.y; y < rect_to.y + rect_to.cy;)
            {
                float nextY = y + rectToHeight;
                surf_rect rect(x, y, nextX > rect_to.cx ? rect_to.cx : nextX, nextY > rect_to.cy ? rect_to.cy : nextY);
                
                float vertices[8];
                calc_vertices(vertices, rect_to, tile);

                draw(coordinates, vertices, tile, colors);
                
                y = nextY;
            }
            
            x = nextX;
        }
#endif // SQC_OBJECT_DISABLE_DRAWING
        
        return true;
    }
    
    void draw(surf_rect const &rect_to, surf_rect const &_rect_from, surf_draw_image_flags tile ,const surf_image_corners_color* colors)
    {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        
        surf_rect rect_from(_rect_from);
        rect_from /= m_scale;
        
        if(draw_tiled_texture_npot(rect_to, rect_from, tile, colors)) {
            return;
        }
        
        float vertices[8];
        calc_vertices(vertices, rect_to, tile);
        
        float coordinates[8];
        if (texture)
            calc_texture_coordinates(coordinates, rect_to, rect_from, tile);
        
        draw(coordinates, vertices, tile, colors);
        
#endif // !SQC_OBJECT_DISABLE_DRAWING
    }
    
    void draw(surf_image_corners const &to, surf_image_corners const &from, surf_draw_image_flags tile ,const surf_image_corners_color* colors)
    {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        const surf_nsize& texture_raw_size = texture ? texture->get_size() : m_empty_tex_size;
        float coordinates[8];
        surf_val iw = 1.0f / texture_raw_size.cx;
        surf_val ih = 1.0f / texture_raw_size.cy;
        for (size_t i=0;i<from.size();++i) {
            float x0  = (from[i].x) * iw ;
            float y0  = (from[i].y) * ih ;
            if (  inverted_vertical ) {
                y0 = 1.0f - y0;
            }
            coordinates[i*2+0] = x0;
            coordinates[i*2+1] = y0;
        }
        
        draw(coordinates, &(to[0].x), tile, colors);
        
#endif // !SQC_OBJECT_DISABLE_DRAWING
    }
    
    void draw(const surf_image_points& points) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        if (points.empty()) {
            return;
        }
        size_t first = 0;
        size_t last = 0;
        size_t step = (render_ctx->get_max_vertexes()/3)*3;
        
        set_tile_flags(tile_flag_none);
        
        while (last!=points.size()) {
            last = std::min(points.size(),last+step);
            bind();
            render_ctx->draw_triangles( texture, &points[first],last-first);
            first = last;
        }
#endif // !SQC_OBJECT_DISABLE_DRAWING
    }
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    void draw(const float* texture_coordinates, const float* vertices, const surf_image_corners_color* colors)
    {
        if (colors) {
            render_ctx->draw_quad( texture_coordinates, vertices, colors );
        } else {
            render_ctx->draw_quad( texture_coordinates, vertices );
        }
    }
    
    void set_tile_flags(surf_draw_image_flags tile)  {
        if ( (tile & tile_flag_both) != current_tiled ) {
            render_ctx->flush();

            if (tile & tile_flag_both) {
                if (texture && texture->is_npot()) {
                    //sstl_assert(false && "setup tile flags for non POT texture");
                    return;
                }
            }
            
            bind();

            texture->set_tile_flags( surf_tile_flags(tile) );
            
            current_tiled = tile & tile_flag_both;
        }
    }


    void draw(const float* texture_coordinates, const float* vertices, surf_draw_image_flags tile, const surf_image_corners_color* colors)
    {
        bind();
        
        set_tile_flags(tile);
        
        draw(texture_coordinates,vertices,colors);
    }
#endif // SQC_OBJECT_DISABLE_DRAWING
  
#ifndef SQC_OBJECT_DISABLE_DRAWING
    void calc_texture_coordinates(float* out_coordinates, const surf_rect& rect_to, const surf_rect& _rect_from, surf_draw_image_flags tile)
    {
        const surf_nsize& texture_raw_size = texture ? texture->get_size() : m_empty_tex_size;
        float x0  = (_rect_from.x) / texture_raw_size.cx ;
        float y0  = (_rect_from.y) / texture_raw_size.cy;
        float x1  = (_rect_from.x + _rect_from.cx) / texture_raw_size.cx;
        float y1  = (_rect_from.y + _rect_from.cy) / texture_raw_size.cy;
        
        if (  inverted_vertical ) {
            y0 = 1.0f - y0;
            y1 = 1.0f - y1;
            //std::swap(y0,y1);
		}
        
        if( tile & tile_flag_horz) {
            x0 = 0.f;
            x1 = rect_to.cx / texture_raw_size.cx;
        }
        
        if( tile & tile_flag_vert ) {
            y0 = 0.f;
            y1 = rect_to.cy / texture_raw_size.cy;
        }
        
        
        

        if( tile & draw_image_rotated )
        {
            /**
             *   (0)x1y0---(2)x1y1
             *    |         |
             *   (1)x0y0---(3)x0y1
             */
            out_coordinates[0] = x1;
            out_coordinates[1] = y0;
            out_coordinates[2] = x0;
            out_coordinates[3] = y0;
            out_coordinates[4] = x1;
            out_coordinates[5] = y1;
            out_coordinates[6] = x0;
            out_coordinates[7] = y1;
        }
        else
        {
            /**
             *   (0)x0y0---(2)x1y0
             *    |         |
             *   (1)x0y1---(3)x1y1
             */
            
            out_coordinates[0] = x0;
            out_coordinates[1] = y0;
            out_coordinates[2] = x0;
            out_coordinates[3] = y1;
            out_coordinates[4] = x1;
            out_coordinates[5] = y0;
            out_coordinates[6] = x1;
            out_coordinates[7] = y1;
        }
        
        /// surf_image_test::test_rotate_invert
        if( tile & draw_image_mirrored ) {
            /// 0 <-> 2
            /// 1 <-> 3
            std::swap( out_coordinates[0*2+0], out_coordinates[2*2+0] );
            std::swap( out_coordinates[0*2+1], out_coordinates[2*2+1] );
            std::swap( out_coordinates[1*2+0], out_coordinates[3*2+0] );
            std::swap( out_coordinates[1*2+1], out_coordinates[3*2+1] );
        }
        
        if( tile & draw_image_v_mirrored ) {
            /// 0 <-> 1
            /// 2 <-> 3
            std::swap( out_coordinates[0*2+0], out_coordinates[1*2+0] );
            std::swap( out_coordinates[0*2+1], out_coordinates[1*2+1] );
            std::swap( out_coordinates[2*2+0], out_coordinates[3*2+0] );
            std::swap( out_coordinates[2*2+1], out_coordinates[3*2+1] );
        }
    }
#endif // #ifndef SQC_OBJECT_DISABLE_DRAWING
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    void calc_vertices(float* out_vertices, const surf_rect& rect_to, surf_draw_image_flags tile)
    {

        float vx0  = rect_to.x;
        float vy0  = rect_to.y;
        float vx1  = rect_to.x + rect_to.cx;
        float vy1  = rect_to.y + rect_to.cy;
        
        out_vertices[0] = vx0;
        out_vertices[1] = vy1;
        out_vertices[2] = vx0;
        out_vertices[3] = vy0;
        out_vertices[4] = vx1;
        out_vertices[5] = vy1;
        out_vertices[6] = vx1;
        out_vertices[7] = vy0;

    }
#endif // #ifndef SQC_OBJECT_DISABLE_DRAWING
	//-------------------------------------------------------
    void draw_mask( surf_gl_image_ptr mask, surf_rect const &rect_to, surf_rect const &rect_from, 
				   surf_draw_image_flags tile , surf_point const &brush_offset, 
				   surf_brush_mode mode,const surf_image_corners_color* colors, surf_rect* brush_region) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
		if (!mask->texture) return;
        /// not have idea
        if (!texture) return;
        
        const surf_val brush_scale = 1.0f / mask->m_scale;
        
		bind();
        const surf_nsize& mask_texture_raw_size = mask->texture->get_size();
    	
        float xl = 0.0;
        float yt = 0.0;
        float xr = (float)mask->texture_size.cx / (float)mask_texture_raw_size.cx;
        float yb = (float)mask->texture_size.cy / (float)mask_texture_raw_size.cy;
        
        if (brush_region) {
            xl = brush_region->x / (float)mask_texture_raw_size.cx;
            yt = brush_region->y / (float)mask_texture_raw_size.cy;
            xr = (brush_region->x + brush_region->cx) / (float)mask_texture_raw_size.cx;
            yb = (brush_region->y + brush_region->cy) / (float)mask_texture_raw_size.cy;
        }
        
        bool is_tiled = !(draw_mask_stretched & tile) && (brush_region == 0);
        
        if ( mode & surf_brush_mode_rotate ) {
            if ( is_tiled ) {
                xl  = (-brush_offset.y + rect_to.y + rect_to.cy) / mask_texture_raw_size.cx;
                yb  = (-brush_offset.x + rect_to.x + rect_to.cx) / mask_texture_raw_size.cy;
                yt  = (-brush_offset.x + rect_to.x) / mask_texture_raw_size.cy ;
                xr  = (-brush_offset.y + rect_to.y) / mask_texture_raw_size.cx;
            }
            if (mask->inverted_vertical) {
                yt = 1.0f - yt;
                yb = 1.0f - yb;
            }
            float coordinates[8] = { xl, yt, xr, yt, xl, yb, xr, yb };
            render_ctx->set_brush_mode( coordinates, mask->texture, mode & surf_brush_blend_mask  );
        } else {
            if ( is_tiled ) {
                xl = (-brush_offset.x + rect_to.x ) * brush_scale / mask_texture_raw_size.cx;
                yb = (-brush_offset.y + rect_to.y ) * brush_scale / mask_texture_raw_size.cy;
                xr = (-brush_offset.x + rect_to.x + rect_to.cx) * brush_scale / mask_texture_raw_size.cx;
                yt = (-brush_offset.y + rect_to.y + rect_to.cy) * brush_scale / mask_texture_raw_size.cy;
            }
            if (mask->inverted_vertical) {
                yt = 1.0f - yt;
                yb = 1.0f - yb;
            }
            if (surf_brush_mode_mirror_vertical & mode ) {
                std::swap(yb,yt);
            }
            float coordinates[8] = { xl, yt, xl, yb, xr, yt, xr, yb };
            render_ctx->set_brush_mode( coordinates, mask->texture, mode & surf_brush_blend_mask);
        }
	    
		draw(rect_to,rect_from,tile,colors);
#endif
	}
	
    surf_nsize  get_size() const {
        return texture_size * m_scale;
    }
    
    surf_nsize  get_raw_size() const {
        return texture ? texture->get_size() : surf_nsize(texture_size);
    }
    
  
    bool have_alpha_channel() const { return is_format_have_alpha(get_format()) || m_override_have_alpha;}
    bool have_mips() const { return texture && texture->is_have_mips();}

    surf_val    scale() const { return m_scale; }
    
    void set_filtering( surf_gl_image_filtering f );
    



    inline surf_compressed_texture_format compression() const { return m_compression; }
private:
    surf_string texture_name;
    surf_size  texture_size;
    
    surf_dword  texture_memory;
    bool		inverted_vertical;
	surf_draw_image_flags   current_tiled;
    surf_gl_image_filtering filtering;
    surf_val    m_scale;
    bool        m_managed_by_graphics_server;
    surf_graphics_server* m_server;
    bool        m_override_have_alpha;
    surf_compressed_texture_format m_compression;
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ///
    /// Очищает зону справа и снизу от имеющихся данных.
    /// Иначе могут появиться артефакты из-за усреднения крайних пикселов установленной текстуры
    /// и мусора правее или ниже в реальной текстуре при фильтрации  
    ///
    void reset_image_border()
    {
        surf::surf_nsize texture_raw_size = texture ? texture->get_size() : surf::surf_nsize(texture_size);
        bool right = texture_size.cx!=texture_raw_size.cx;
        bool bottom = texture_size.cy!=texture_raw_size.cy;
        int bpp = get_format_bytes_per_pixel(get_format());

        if (right) {
            int w = std::min(int(texture_raw_size.cx - texture_size.cx),2);    // Не более двух пикселов шириной
            set_subimage_data(get_texture_fill_buffer(w * texture_size.cy * bpp), texture_size.cx , 0, w, texture_size.cy);
        }
        if (bottom) {
            int h = std::min(int(texture_raw_size.cy - texture_size.cy),2);
            set_subimage_data(get_texture_fill_buffer(texture_raw_size.cx * h * bpp), 0 , texture_size.cy,texture_raw_size.cx, h);
        }        
    }
    
    bool reset_image_data_impl( surf_byte const *raw )
    {
        set_subimage_data(raw, 0, 0, texture_size.cx, texture_size.cy);
        texture->complete_upload();
        return true;
    }
#endif
};




END_NAMESPACE_SURF

#endif
