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


#include "FTSize.h"
#include "FTFace.h"

FTSize::FTSize(const FTFacePtr& face,unsigned int size, unsigned int res)
:   m_face(face),
    ftSize(0),
    size(size)
{
    FT_New_Size(face->Face(),&ftSize);
    FT_Activate_Size(ftSize);
    FT_Set_Char_Size(m_face->Face(), 0L, size * 64, res, res);
}


FTSize::~FTSize()
{
    if (ftSize) {
        FT_Done_Size(ftSize);
        ftSize = 0;
    }
}

bool FTSize::activate() {
    if (ftSize) {
        FT_Error err = FT_Activate_Size(ftSize);
        return !err;
    }
    return false;
}


unsigned int FTSize::CharSize() const
{
    return size;
}


float FTSize::Ascender() const
{
    return ftSize == 0 ? 0.0f : static_cast<float>(ftSize->metrics.ascender) / 64.0f;
}


float FTSize::Descender() const
{
    return ftSize == 0 ? 0.0f : static_cast<float>(ftSize->metrics.descender) / 64.0f;
}


float FTSize::Height() const
{
    if(0 == ftSize)
    {
        return 0.0f;
    }

    if(FT_IS_SCALABLE((m_face->Face())))
    {
        return (m_face->Face()->bbox.yMax - m_face->Face()->bbox.yMin) * ((float)ftSize->metrics.y_ppem / (float)m_face->Face()->units_per_EM);
    }
    else
    {
        return static_cast<float>(ftSize->metrics.height) / 64.0f;
    }
}


float FTSize::Width() const
{
    if(0 == ftSize)
    {
        return 0.0f;
    }

    if(FT_IS_SCALABLE(m_face->Face()))
    {
        return (m_face->Face()->bbox.xMax - m_face->Face()->bbox.xMin) * (static_cast<float>(ftSize->metrics.x_ppem) / static_cast<float>(m_face->Face()->units_per_EM));
    }
    else
    {
        return static_cast<float>(ftSize->metrics.max_advance) / 64.0f;
    }
}



