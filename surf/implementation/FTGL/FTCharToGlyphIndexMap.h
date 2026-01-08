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

#ifndef    __FTCharToGlyphIndexMap__
#define    __FTCharToGlyphIndexMap__

#include <stdlib.h>

#include "ftgles.h"

#include "../../../utils/crc32utils.h"

/**
 * Provides a non-STL alternative to the STL map<unsigned long, unsigned long>
 * which maps character codes to glyph indices inside FTCharmap.
 *
 * Implementation:
 *   - NumberOfBuckets buckets are considered.
 *   - Each bucket has BucketSize entries.
 *   - When the glyph index for the character code C has to be stored, the
 *     bucket this character belongs to is found using 'C div BucketSize'.
 *     If this bucket has not been allocated yet, do it now.
 *     The entry in the bucked is found using 'C mod BucketSize'.
 *     If it is set to IndexNotFound, then the glyph entry has not been set.
 *   - Try to mimic the calls made to the STL map API.
 *
 * Caveats:
 *   - The glyph index is now a signed long instead of unsigned long, so
 *     the special value IndexNotFound (= -1) can be used to specify that the
 *     glyph index has not been stored yet.
 */
struct FTTextureGlyph;
class FTCharToGlyphMap
{
    public:

        typedef unsigned int CharacterCode;
        typedef FTTextureGlyph* GlyphPointer;

        enum
        {
            NumberOfBuckets = 256,
            BucketSize = 256,
        };

        FTCharToGlyphMap()
            : m_Indices(0)
        {
        }

        ~FTCharToGlyphMap()
        {
			if (m_Indices)
            {
                // Free all buckets
                for(int i = 0; i < FTCharToGlyphMap::NumberOfBuckets; ++i)
                {
                    if (m_Indices[i])
                    {
                        delete[] m_Indices[i];
                        m_Indices[i] = 0;
                    }
                }

                // Free main structure
				delete[] m_Indices;
				m_Indices = 0;
            }
        }

        const GlyphPointer find(const unsigned int* codes, const int length) const
        {
            if (length==1 && *codes<NumberOfBuckets*BucketSize)
            {
                if (!m_Indices)
                {
                    return 0;
                }
                
                // Find position of char code in buckets
                div_t pos = div((int)*codes, (int)FTCharToGlyphMap::BucketSize);
                
                if (!m_Indices[pos.quot])
                {
                    return 0;
                }
                
                return m_Indices[pos.quot][pos.rem];
            }
            else
            {
                unsigned int key = crc32utils::crc32(codes, length*sizeof(unsigned int));
                
                std::map<CharacterCode, GlyphPointer>::const_iterator it_found = m_Map.find(key);
                if(it_found!=m_Map.end())
                {
                    return it_found->second;
                }
                
                return 0;
            }
        }

        void insert(const unsigned int* codes, const int length, GlyphPointer g)
        {
            if (length==1 && *codes<NumberOfBuckets*BucketSize)
            {
                if (!m_Indices)
                {
                    m_Indices = new GlyphPointer*[NumberOfBuckets];
                    for(int i = 0; i < NumberOfBuckets; ++i)
                    {
                        m_Indices[i] = 0;
                    }
                }
                
                // Find position of char code in buckets
                div_t pos = div((int)*codes, (int)FTCharToGlyphMap::BucketSize);
                
                if (pos.quot >= NumberOfBuckets)
                {
                    return;
                }
                
                // Allocate bucket if does not exist yet
                if (!m_Indices[pos.quot])
                {
                    m_Indices[pos.quot] = new GlyphPointer[FTCharToGlyphMap::BucketSize];
                    for(int i = 0; i < FTCharToGlyphMap::BucketSize; ++i)
                    {
                        m_Indices[pos.quot][i] = 0;
                    }
                }
                
                m_Indices[pos.quot][pos.rem] = g;
            }
            else
            {
                unsigned int key = crc32utils::crc32(codes, length*sizeof(unsigned int));
                m_Map[key]=g;
            }
        }

    private:
		GlyphPointer** m_Indices;
        std::map<CharacterCode, GlyphPointer> m_Map;
};


#endif  //  __FTCharToGlyphIndexMap__
