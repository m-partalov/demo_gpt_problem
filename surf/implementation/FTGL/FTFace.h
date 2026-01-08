/*
 * FTGL - OpenGL font library
 *
 * Copyright (c) 2001-2004 Henry Maddocks <ftgl@opengl.geek.nz>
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

#ifndef     __FTFace__
#define     __FTFace__

#define generic GenericFromFreeTypeLibrary

#include "ft2build.h"
#include FT_FREETYPE_H
#include FT_GLYPH_H

#include "ftgles.h"
//#include "FTSize.h"
#include "FTPoint.h"
#include <sstl/sstl_shared_ptr.h>
#include <surf/surf_gl.h>

class FTSize;
typedef sstl::intrusive_ptr<FTSize> FTSizePtr;

/**
 * FTFace class provides an abstraction layer for the Freetype Face.
 *
 * @see "Freetype 2 Documentation"
 *
 */
class FTFace : public surf::surf_font_content
{
    public:
        
        /**
         * Read face data from an in-memory buffer. Error is set.
         *
         * @param pBufferBytes  the in-memory buffer
         * @param bufferSizeInBytes  the length of the buffer in bytes
         */
        FTFace();

        /**
         * Destructor
         *
         * Disposes of the current Freetype Face.
         */
        ~FTFace() override;

    
        sstl::sstl_buffer& get_data() { return m_data; }
    
        bool load();
    
        /**
         * Attach auxilliary data to font (e.g., font metrics) from memory
         *
         * @param pBufferBytes  the in-memory buffer
         * @param bufferSizeInBytes  the length of the buffer in bytes
         * @return          <code>true</code> if file has opened
         *                  successfully.
         */
        bool Attach(const unsigned char *pBufferBytes,
                    size_t bufferSizeInBytes);

        /**
         * Get the freetype face object..
         *
         * @return pointer to an FT_Face.
         */
        FT_Face Face() const { return ftFace; }

        
        /**
         * Get the number of character maps in this face.
         *
         * @return character map count.
         */
        unsigned int CharMapCount() const;

          /**
         * Gets the kerning vector between two glyphs
         */
        float KernAdvance(unsigned int index1, unsigned int index2);

        bool HaveKerning() const { return hasKerningTable; }
        /**
         * Loads and creates a Freetype glyph.
         */
        FT_GlyphSlot Glyph(unsigned int index, FT_Int load_flags);

        /**
         * Gets the number of glyphs in the current face.
         */
        unsigned int GlyphCount() const { return numGlyphs; }

        /**
         * Queries for errors.
         *
         * @return  The current error code.
         */
        FT_Error Error() const { return err; }

    private:
        /**
         * The Freetype face
         */
        FT_Face ftFace;

        sstl::sstl_buffer m_data;
        /**
         * The number of glyphs in this face
         */
        int numGlyphs;

        /**
         * This face has kerning tables
         */
        bool hasKerningTable;


        /**
         * Current error code. Zero means no error.
         */
        FT_Error err;
};

typedef sstl::intrusive_ptr<FTFace> FTFacePtr;

#endif  //  __FTFace__
