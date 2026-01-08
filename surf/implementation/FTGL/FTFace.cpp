/*
 * FTGL - OpenGL font library
 *
 * Copyright (c) 2001-2004 Henry Maddocks <ftgl@opengl.geek.nz>
 * Copyright (c) 2008 Sam Hocevar <sam@zoy.org>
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


#include "FTFace.h"
#include "FTLibrary.h"

#include FT_TRUETYPE_TABLES_H


FTFace::FTFace()
:   ftFace(0),
    numGlyphs(0),
    err(0)
{
    

}



FTFace::~FTFace()
{

    if(ftFace)
    {
        FT_Done_Face(ftFace);
        ftFace = 0;
    }
}

bool FTFace::load() {
    const FT_Long DEFAULT_FACE_INDEX = 0;
    
    err = FT_New_Memory_Face(*FTLibrary::Instance().GetLibrary(),
                             (FT_Byte const *)m_data.data(), (FT_Long)m_data.size(),
                             DEFAULT_FACE_INDEX, &ftFace);
    if(err)
    {
        ftFace = 0;
        return false;
    }
    
    numGlyphs = (int)ftFace->num_glyphs;
    hasKerningTable = (FT_HAS_KERNING(ftFace) != 0);
    return true;
}

bool FTFace::Attach(const unsigned char *pBufferBytes,
                    size_t bufferSizeInBytes)
{
    FT_Open_Args open;

    open.flags = FT_OPEN_MEMORY;
    open.memory_base = (FT_Byte const *)pBufferBytes;
    open.memory_size = (FT_Long)bufferSizeInBytes;

    err = FT_Attach_Stream(ftFace, &open);
    return !err;
}





float FTFace::KernAdvance(unsigned int index1, unsigned int index2)
{
    float x = 0.0f;

    if(!hasKerningTable || !index1 || !index2)
    {
        return 0.0f;
    }

    FT_Vector kernAdvance;
    kernAdvance.x = kernAdvance.y = 0;

    err = FT_Get_Kerning(ftFace, index1, index2, ft_kerning_unfitted,
                         &kernAdvance);
    if(err)
    {
        return 0.0f;
    }

    x = static_cast<float>(kernAdvance.x) / 64.0f;
   
    return x;
}



FT_GlyphSlot FTFace::Glyph(unsigned int index, FT_Int load_flags)
{
    err = FT_Load_Glyph(ftFace, index, load_flags);
    if(err)
    {
        return NULL;
    }

    return ftFace->glyph;
}



