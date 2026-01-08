/*
 * FTGL - OpenGL font library
 *
 * Copyright (c) 2001-2004 Henry Maddocks <ftgl@opengl.geek.nz>
 * Copyright (c) 2008 Sam Hocevar <sam@zoy.org>
 * Copyright (c) 2008 Sean Morrison <learner@brlcad.org>
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */


#ifndef __FTTextureFont__
#define __FTTextureFont__

#include "surf/surf_defs.h"

#include "FTInternals.h"
#include "FTFace.h"
#include "FTBBox.h"
#include "FTTextureGlyph.h"
#include "FTCharToGlyphIndexMap.h"

#include "../surf_render_interface.h"


#ifdef __cplusplus
#include <vector>

enum FTOutlineType
{
    FTOutlineTypeNone,
    FTOutlineTypeInternal,
    FTOutlineTypeExternalSingle,
    FTOutlineTypeExternalDouble,
    FTOutlineTypeExternalTriple,
};

/**
 * FTTextureFont is a specialisation of the FTFont class for handling
 * Texture mapped fonts
 *
 * @see     FTFont
 */
class  FTGL_EXPORT FTTextureFont 
{
    public:
       
        /**
         * Open and read a font from a buffer in memory. Sets Error flag.
         * The buffer is owned by the client and is NOT copied by FTGL. The
         * pointer must be valid while using FTGL.
         *
         * @param pBufferBytes  the in-memory buffer
         * @param bufferSizeInBytes  the length of the buffer in bytes
         */
        FTTextureFont(surf::surf_render_interface* render_ctx,
                      surf::surf_graphics_server& graphics_server,
                      surf::surf_smile_service_ptr smile_service,
                      const FTFacePtr& face,const unsigned int size,
                      const unsigned int res = 72);

    
        FTTextureFont(surf::surf_render_interface* render_ctx,
                      surf::surf_graphics_server& graphics_server,
                      surf::surf_smile_service_ptr smile_service,
                      const FTFacePtr& face,const unsigned int size,
                  FTOutlineType outlineType,
                  bool outlineSoft,
                  int innerOfsX,int innerOfsY,
                  const unsigned int res = 72);
    
    
        /**
         * Destructor
         */
        virtual ~FTTextureFont();

    
        /**
         * Queries the Font for errors.
         *
         * @return  The current error code.
         */
        FT_Error Error() const;
    
        void PreRender();
        
        
        void PostRender();
    
        /**
         * Get the bounding box for a string.
         *
         * @param string  A char buffer.
         * @param len  The length of the string. If < 0 then all characters
         *             will be checked until a null character is encountered
         *             (optional).
         * @param position  The pen position of the first character (optional).
         * @param spacing  A displacement vector to add after each character
         *                 has been checked (optional).
         * @return  The corresponding bounding box.
         */
        FTBBox BBox(const unsigned char *string, const int len = -1,
                            const surf::surf_point& position = surf::surf_point(),
                            const surf::surf_point& spacing = surf::surf_point(),
                            bool alignNumerical=false
                    );
   
        FTBBox BBox(const unsigned short* string, const int len = -1,
                            const surf::surf_point& position = surf::surf_point(),
                            const surf::surf_point& spacing = surf::surf_point(),
                            bool alignNumerical=false
                    );
        
        surf::surf_point Render(const unsigned char *s, int len, surf::surf_point position, const surf::surf_point& spacing, int renderMode,
                                const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester,
                                const surf::surf_color& up_color, const surf::surf_color& down_color, float gradient_center = 0.0f, float gradient_height = 0.0f);
        surf::surf_point Render(const unsigned short *s, int len, surf::surf_point position, const surf::surf_point& spacing, int renderMode,
                                const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester,
                                const surf::surf_color& up_color, const surf::surf_color& down_color);
    
        void RenderUnderline( const surf::surf_point& position, float length, int renderMode );
        /**
         * Gets the line spacing for the font.
         *
         * @return  Line height
         */
        float LineHeight() const;
    
        /**
         * Get the advance for a string.
         *
         * @param string  'C' style string to be checked.
         * @param len  The length of the string. If < 0 then all characters
         *             will be checked until a null character is encountered
         *             (optional).
         * @param spacing  A displacement vector to add after each character
         *                 has been checked (optional).
         * @return  The string's advance width.
         */
        float Advance(const unsigned char* string, const int len = -1, const float spaceing = 0.0f);
        float Advance(const unsigned short* string, const int len = -1, const float spaceing = 0.0f);
        float Advance(const unsigned char* first, const unsigned char* second);
    
        /**
         * Retrieves outline width
         */
        int GetOutlineWidth() const;
    protected:
    
        surf::surf_render_interface*    m_render_ctx;
    
        /**
         * Check that the glyph at <code>chr</code> exist. If not load it.
         *
         * @param chr  character index
         * @return <code>true</code> if the glyph can be created.
         */
        FTTextureGlyph* CheckGlyph(const unsigned int* chr, const int size);
        
        /* Internal generic BBox() implementation */
        template <typename T>
        inline FTBBox BBoxI(const T *s, const int len, const surf::surf_point& position, const surf::surf_point& spacing, bool alignNumerical);
        
        float Advance(FTTextureGlyph *leftGlypht, const FTTextureGlyph* rightGlypht);
    
        /* Internal generic Advance() implementation */
        template <typename T>
        inline float AdvanceI(const T *s, const int len, const float& spacing);
        
        /* Internal generic Render() implementation */
        template <typename T,bool NoComplex>
        inline surf::surf_point RenderI(const T* s, int len, surf::surf_point position, const surf::surf_point& spacing, int mode, const surf::surf_color& ctx_color,
                                        int& super_counter, surf::iface_pen_result_requester* pen_result_requester, const surf::surf_color& up_color,
                                        const surf::surf_color& down_color, float gradient_center = 0.0f, float gradient_height = 0.0f);
        
        void RenderUnderlineI( const surf::surf_point& position, float length, int renderMode );
        /**
         * Current face object
         */
        FTFacePtr face;
        
        /**
         * Current size object
         */
        FTSizePtr charSize;
    
        float height_correction;
    
        /**
         * The default glyph loading flags.
         */
        FT_Int load_flags;
        
        /**
         * Current error code. Zero means no error.
         */
        FT_Error err;
    
    
        /**
         * A structure to hold the glyphs
         */
        struct GlyphVector {
            static const size_t shunk_initial_size = 64;
            struct shunk {
                FTTextureGlyph* data;
                size_t capacity;
                size_t size;
                explicit shunk(size_t size) : data(new FTTextureGlyph[size]),capacity(size),size(0) {}
                ~shunk() { delete [] data; }
            };

            typedef std::vector<shunk*> shunks_list;
            shunks_list shunks;
            size_t all_size;
            GlyphVector() : all_size(0) {}
            FTTextureGlyph* add();
            ~GlyphVector();
            void alloc();
            size_t size() const { return all_size; }
        };

        GlyphVector glyphs;
        typedef FTCharToGlyphMap CharacterMap;
        CharacterMap charMap;
        
        bool Rasterize( FTTextureGlyph* glyph );

    
    
        /**
         * Creates a 'blank' OpenGL texture object.
         *
         * The format is GL_ALPHA and the params are
         * GL_TEXTURE_WRAP_S = GL_CLAMP
         * GL_TEXTURE_WRAP_T = GL_CLAMP
         * GL_TEXTURE_MAG_FILTER = GL_LINEAR
         * GL_TEXTURE_MIN_FILTER = GL_LINEAR
         * Note that mipmapping is NOT used
         */
        inline void CreateTexture();
    
        void Blur(int w, int h, const std::vector<unsigned char> &in,std::vector<unsigned char> &output) const;
        /**
         * Generates font glyph with outline
         */
        void GenerateOutlineBitmap(const FT_Bitmap &bitmap, int &addWidth, int &addHeight, std::vector<unsigned char> &buf) const;
    
        void GenerateInnerShadowBitmap(const FT_Bitmap &bitmap, std::vector<unsigned char> &buf) const;
    
        /**
         * The maximum texture dimension on this OpenGL implemetation
         */
        unsigned int maximumGLTextureSize;
        
        
    
        struct TextureEntry {
            unsigned int textureWidth;
            unsigned int textureHeight;
            surf::surf_texture_ptr texture;
        };
    
        /**
         *An array of texture ids
         */
        std::vector<TextureEntry> texturesList;
        
         
        /**
         * A value to be added to the height and width to ensure that
         * glyphs don't overlap in the texture
         */
        int padding;
        
        /**
         *
         */
        unsigned int numGlyphs;
        
        /**
         */
        unsigned int remGlyphs;
        
        /**
         */
        int xOffset;
        
        /**
         */
        int yOffset;
    
        int yOffsetNext;
        
        bool preRendered;
        FTOutlineType outlineType;
        bool outlineSoft;
    
        int innerOfsX;
        int innerOfsY;
    

        float KernAdvance(FTTextureGlyph* left, unsigned int index2);
        FTTextureGlyph* GetPlugGlyph();
        surf::surf_graphics_server& m_graphics_server;
        surf::surf_smile_service_ptr m_smile_service;
		
		void fill_smile_data(FTTextureGlyph* glyph, const unsigned int* sequence, const int length);

public:
        struct smiles_bbox_flag
        {
            smiles_bbox_flag()
            : calculated(false)
            {
            }
            bool calculated;
        };
		struct smiles_bbox_vertical
		{
			smiles_bbox_vertical()
				: lo(0)
				, hi(0)

			{
			}
			surf::surf_val lo;
			surf::surf_val hi;
		};
		const smiles_bbox_vertical& detect_smiles();
    
        FT_GlyphSlot get_glyph_slot(const unsigned char* string);
	private:
		smiles_bbox_flag m_smiles_bbox_flag;
		smiles_bbox_vertical m_smiles_bbox_vertical;
protected:
    void DetectSmilesVerticalMinMax(smiles_bbox_vertical& detected_result);
};

#define FTGLTextureFont FTTextureFont

#endif //__cplusplus



#endif // __FTTextureFont__

