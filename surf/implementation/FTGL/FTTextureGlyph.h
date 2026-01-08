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

#include "ftgles.h"
#include "FTBBox.h"


#ifndef __FTTextureGlyph__
#define __FTTextureGlyph__

#ifdef __cplusplus

#include "surf/surf_defs.h"
#include "sstl/sstl_memory.h"


/**
 * FTTextureGlyph is a specialisation of FTGlyph for creating texture
 * glyphs.
 */
struct FTTextureGlyph 
{
    public:
    
    FTTextureGlyph()
        : advance()
        , bBox()
        , corner()
        , width()
        , height()
        , uv()
        , textureIndex()
        , rasterized()
        , glyphIndex()
        , kerinig()
        , image()
        , emoji()
    {
    }
    ~FTTextureGlyph()
    {
    }
    
        float advance;
        
        /**
         * The bounding box of this glyph.
         */
        FTBBox bBox;
        

        /**
         * Vector from the pen position to the topleft corner of the pixmap
         */
        surf::surf_point corner;
    
        int width;
        int height;
        
        /**
         * The texture co-ords of this glyph within the texture.
         */
        surf::surf_point uv[2];
    
        /**
         * The texture index that this glyph is contained in.
         */
        size_t textureIndex;
    
        bool   rasterized;
    
        unsigned int glyphIndex;

        typedef std::map<unsigned int,float> kerning_t;
        kerning_t kerinig;
        surf::surf_image_ptr image;
        bool emoji;
};

#endif //__cplusplus



#endif  //  __FTTextureGlyph__

