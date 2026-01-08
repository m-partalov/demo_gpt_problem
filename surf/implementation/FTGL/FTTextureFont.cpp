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


#include <cassert>
#include <string> // For memset

#include "ftgles.h"
#include "FTInternals.h"
#include "FTSimpleLayout.h"
#include "FTGLTextureFont.h"
#include "FTTextureGlyph.h"
#include "FTUnicode.h"
#include "FTSize.h"

#include "surf/surf_defs.h"
#include "../surf_texture.h"

#include "surf/surf_smile_service.h"


#if 0
#define DEBUG_FONT_LOG( X ) surf_info() << "[fonts] " << X << surf_endl()
#else
#define DEBUG_FONT_LOG( X ) do {} while(false)
#endif

//
//  FTTextureFontImpl
//

namespace surf {
    surf_byte*  get_texture_fill_buffer(size_t size);
}

static inline unsigned int NextPowerOf2(unsigned int in)
{
     in -= 1;

     in |= in >> 16;
     in |= in >> 8;
     in |= in >> 4;
     in |= in >> 2;
     in |= in >> 1;

     return in + 1;
}

namespace {
    enum {
        outline_positions_count = 8,
        outline_positions_direct_count = 4
    };

    const int outline_positions[outline_positions_count][2] = {
        {-1, 0},
        {0, -1},
        {1, 0},
        {0, 1},
        {-1, -1},
        {1, -1},
        {-1, 1},
        {1, 1}
    };

    static inline unsigned char Blend(unsigned char src, unsigned char dest)
    {
        // Retrieve colors and calculate blending
        float srcColor = (float)src / 255.0f;
        float oldColor = (float)dest / 255.0f;
        
        float newColor = srcColor + oldColor * (1 - srcColor);
        
        if (newColor < 0) {
            newColor = 0;
        }
        
        if (newColor > 1.0f) {
            newColor = 1.0;
        }
        
        // Convert to byte
       return (unsigned char)(newColor * 255.0f);
    }
    
    const unsigned int PLUG_SYMBOL = '*';
}

class height_corrector_creator
{
    std::map<surf::surf_string, surf::surf_val> corrections;
public:
    height_corrector_creator()
    {
        corrections["NanumGothic"]=1.5f;
        corrections["Kozuka Gothic Pro"]=1.25f;
        corrections["STXihei"]=1.25f;
    }
    
    surf::surf_val get_correction(FT_String* psz)
    {
        std::map<surf::surf_string, surf::surf_val>::const_iterator it_found =  corrections.find(psz);
        return it_found==corrections.end()? 1.f: it_found->second;
    }
};

static height_corrector_creator height_corrector;

FTTextureFont::FTTextureFont(surf::surf_render_interface* render_ctx,
                             surf::surf_graphics_server& graphics_server,
                             surf::surf_smile_service_ptr smile_service,
                             const FTFacePtr& face,
                             const unsigned int size,
                             const unsigned int res)
    : m_render_ctx(render_ctx)
    , m_graphics_server(graphics_server)
    , m_smile_service(smile_service)
    , face(face)
    , load_flags(FT_LOAD_DEFAULT)
    , err(0)
    , maximumGLTextureSize(0)
    , padding(2)
    , xOffset(0)
    , yOffset(0)
    , yOffsetNext(0)
    , outlineType(FTOutlineTypeNone)
    , outlineSoft(false)
    , height_correction(height_corrector.get_correction(face->Face()->family_name))
{
    load_flags = FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP;
    remGlyphs = numGlyphs = face->GlyphCount();
    remGlyphs = numGlyphs = 33*2; /// hack
    charSize = new FTSize(face,size,res);
    
    err = face->Error();
}

FTTextureFont::FTTextureFont(surf::surf_render_interface* render_ctx,
                             surf::surf_graphics_server& graphics_server,
                             surf::surf_smile_service_ptr smile_service,
                             const FTFacePtr& face,const unsigned int size,
                             FTOutlineType outlineType,
                             bool outlineSoft,
                             int _innerOfsX,
                             int _innerOfsY,
                             const unsigned int res)
    : m_render_ctx(render_ctx)
    , m_graphics_server(graphics_server)
    , m_smile_service(smile_service)
    , face(face)
    , load_flags(FT_LOAD_DEFAULT)
    , err(0)
    , maximumGLTextureSize(0)
    , padding(2)
    , xOffset(0)
    , yOffset(0)
    , yOffsetNext(0)
    , outlineType(outlineType)
    , outlineSoft(outlineSoft)
    , innerOfsX(_innerOfsX)
    , innerOfsY(_innerOfsY)
    , height_correction(height_corrector.get_correction(face->Face()->family_name))
{
    load_flags = FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP;
    remGlyphs = numGlyphs = face->GlyphCount();
    remGlyphs = numGlyphs = 33*2; /// hack
    charSize = new FTSize(face,size,res);
    err = face->Error();
}

FTTextureFont::~FTTextureFont()
{
    if(texturesList.size())
    {
        texturesList.clear();
    }
}

void FTTextureFont::CreateTexture()
{
    
    TextureEntry entry;
    maximumGLTextureSize = 512;
    
    int glyphs = remGlyphs;
    if (glyphs<10)
        glyphs = 10;
    
    int glyphPadding = padding;
    if (outlineType == FTOutlineTypeInternal) {
    }
    else if (outlineType != FTOutlineTypeNone) {
        glyphPadding += surf::outline_font_width_space_reserve;
    }
    
    const float charHeight = charSize->Height() + padding + GetOutlineWidth() * 2;
    ///const float charWidth = charSize.Width() + padding;
    const float charWidth = charHeight * 0.75f; /// @hack , use height instead width (too big)
    
    entry.textureWidth = NextPowerOf2(glyphs * charWidth + (glyphPadding * 2));
    entry.textureWidth = entry.textureWidth > maximumGLTextureSize ? maximumGLTextureSize : entry.textureWidth;
    
    int h = static_cast<int>((entry.textureWidth - (glyphPadding * 2)) / charWidth + 0.5);
    
    entry.textureHeight = NextPowerOf2(((glyphs / h) + 1) * charHeight);
    entry.textureHeight = entry.textureHeight > maximumGLTextureSize ? maximumGLTextureSize : entry.textureHeight;
    
    unsigned int minHeight = charSize->Height() + glyphPadding * 2;

    entry.textureHeight/=2;

    if ( entry.textureHeight < minHeight )
        entry.textureHeight = NextPowerOf2( minHeight );
    
    entry.texture = m_render_ctx->create_texture(surf::surf_pixel_format_a8);
    if (!entry.texture) return;
 
	entry.texture->allocate(entry.textureWidth,
                            entry.textureHeight,
                            surf::get_texture_fill_buffer(entry.textureWidth*entry.textureHeight));
    entry.texture->set_filtering( surf::surf_gl_image_filtering_linear );
//    entry.texture->update(0, 0, entry.textureWidth, 2, surf::gl.GetTextureFillBuffer((entry.textureWidth)*2), 8, false);
//    entry.texture->update(0, 0, 2, entry.textureHeight, surf::gl.GetTextureFillBuffer((entry.textureHeight)*2), 8, false);
    
	texturesList.push_back(entry);
#ifdef DEBUG_TEX_MEMORY    
    surf::render_ctx->allocate_texture( entry.textureWidth*entry.textureHeight );
#endif
    DEBUG_FONT_LOG( this << " create texture " << texturesList.size()-1 << " : " << entry.textureWidth << "x" << entry.textureHeight );
    return ;
}


int FTTextureFont::GetOutlineWidth() const
{
    int result = 0;
    
    switch(outlineType)
    {
        case FTOutlineTypeExternalSingle:
            result = 1;
            break;
    
        case FTOutlineTypeExternalDouble:
            result = 2;
            break;
            
        case FTOutlineTypeExternalTriple:
            result = 3;
            break;
        
        default:
            break;
    }
            
    if (result && outlineSoft)
        result+=2;
    
    return result;
}

template <typename T>
inline float FTTextureFont::AdvanceI(const T* string, const int len, const float &spacing)
{
    float advance = 0.0f;
    FTUnicodeStringItr<T> ustr(string);
    charSize->activate();
    
    for(int i = 0; (len < 0 && **ustr) || (len >= 0 && i < len); i++)
    {
        FTTextureGlyph* glyph1 = CheckGlyph(*ustr, ustr.curr_glyph_utf32_length());
        ustr++;
        if( glyph1)
        {
            FTTextureGlyph* glyph2 = CheckGlyph(*ustr, ustr.curr_glyph_utf32_length());
            
            float advance_value = Advance(glyph1, glyph2);
            advance += advance_value;
        }
        
        if(**ustr)
        {
            advance += spacing;
        }
    }
    
    return advance;
}

float FTTextureFont::Advance( FTTextureGlyph* leftGlypht, const FTTextureGlyph* rightGlypht)
{
    float val = 0.0f;
    if (leftGlypht)
    {
        val += leftGlypht->advance;
        if (rightGlypht)
        {
            val += KernAdvance(leftGlypht, rightGlypht->glyphIndex);
        }
    }
    return val;
}

float FTTextureFont::Advance(const unsigned char* string, const int len, const float spaceing)
{
    /* The chars need to be unsigned because they are cast to int later */
    return AdvanceI((const unsigned char *)string, len, spaceing);
}
float FTTextureFont::Advance(const unsigned short* string, const int len, const float spaceing)
{
    /* The chars need to be unsigned because they are cast to int later */
    return AdvanceI(string, len, spaceing);
}

float FTTextureFont::Advance(const unsigned char* first, const unsigned char* second)
{
    FTUnicodeStringItr first_iter(first);
    FTUnicodeStringItr second_iter(second);
    FTTextureGlyph* glyph1 = CheckGlyph(*first_iter, first_iter.curr_glyph_utf32_length());
    if( glyph1)
    {
        FTTextureGlyph* glyph2 = CheckGlyph(*second_iter, second_iter.curr_glyph_utf32_length());
        
        float advance_value = Advance(glyph1, glyph2);
        return advance_value;
    }
    
    return 0.0f;
}

inline bool                         possible_platform_specific_glyph(const unsigned int glyphIndex, const unsigned int* codes, const int length)
{
    if(glyphIndex && length == 1)
    {
        switch(*codes)
        {
            case 0x263a: // :)
            case 0x2639: // :(
            
            case 0x203c:  // !!
            case 0xa9:    // (C)
            case 0xae:    // (R)
            case 0x2122:  // TM
            case 0x25aa:  // маленький солидный квадратик
            case 0x25ab:  // маленький полый квадратик
                
            case 0x2195:  // стрелки вверх вниз
            case 0x2194:  // стрелки влево вправо
                
            case 0x2660:  // картишки масть 1
            case 0x2665:  // картишки масть 2
            case 0x2666:  // картишки масть 3
            case 0x2663:  // картишки масть 4
                return true;
        default:
                return false;
        }
    }
    
    switch(*codes)
    {
        case 0:
        case ' ':
        case 0xA0: //non breaking space
        case 0x0A: //перевод строки1
        case 0x0D: //перевод строки2
            return false;
    }
    
    return true;
}

const FTTextureFont::smiles_bbox_vertical& FTTextureFont::detect_smiles()
{
	if (m_smiles_bbox_flag.calculated)
	{
		return m_smiles_bbox_vertical;
	}

	//calculate now
    
    DetectSmilesVerticalMinMax(m_smiles_bbox_vertical);
    
	m_smiles_bbox_flag.calculated = true;

	return m_smiles_bbox_vertical;
}

void FTTextureFont::fill_smile_data(FTTextureGlyph* glyph, const unsigned int* sequence, const int length)
{
	surf::surf_point corner; 
	surf::surf_image_ptr image = m_smile_service->render_code(m_graphics_server, sequence, length, charSize->CharSize(), corner);
	
	const smiles_bbox_vertical& smiles = detect_smiles();

	if (image)
	{
		const surf::surf_val& width = image->get_size().cx;
		const surf::surf_val& height = image->get_size().cy;

		glyph->image = image;
		glyph->corner = corner;

		glyph->width = width;
		glyph->height = height;

		glyph->bBox = FTBBox(0, smiles.lo, width, smiles.hi);
		glyph->advance = width;

        glyph->emoji = FTSimpleLayout::IsEmoji(sequence, length);
        
		//surf_info() << "[smile] image :" << characterCode
		//	<< " width: " << width
		//	<< " height: " << height
		//	<< " corner_x: " << corner.x
		//	<< " corner_y: " << corner.y;

	}
	else
	{
		/* так как я вкрутил реакцию кэширования на изменения суммарной длины full_advance то такая дефолтная инициализации более не нужна, можно просто занулить длину
		//int width = m_smile_service->get_base_size();
		//width *= static_cast<float>(charSize->CharSize()) / 100;
		*/
		int width = 0;

		//surf_info() << "[smile] width: " << width;


		glyph->width = width;
		glyph->bBox = FTBBox(0, smiles.lo, width, smiles.hi);
		glyph->advance = width;

		//surf_info() << "[smile] image is empty:" << characterCode << " get def width: " << width;
		//glyph->bBox = FTBBox(0, smiles.lo, 0, smiles.hi);
		//glyph->advance = 0;
	}
}

void FTTextureFont::DetectSmilesVerticalMinMax(smiles_bbox_vertical& detected_result)
{
    /*
    // старый вариант детектирования на основе пары символов котоыре обязательно должны присуствовать в шрифте,
    // оставил для контроля и сверки часов с новым вараинтом если вдруг в будущем такая нужда возникнет
    
    const unsigned int up = '|';
    //const unsigned int up = 0x0E01;
    FTTextureGlyph* hi = CheckGlyph(&up, 1);
    if (hi)
    {
        detected_result.hi = hi->bBox.Upper().y;
    }
    
    const unsigned int dn = 'y';
    //const unsigned int dn = 0x0E02;
    FTTextureGlyph* lo = CheckGlyph(&dn, 1);
    if (lo)
    {
        detected_result.lo = lo->bBox.Lower().y;
    }
    */

    bool upper_valid = false;
    bool lower_valid = false;
    surf::surf_val upper_value = 0;
    surf::surf_val lower_value = 0;
    
    FT_UInt gindex = 0;
    FT_ULong charcode = FT_Get_First_Char(face->Face(), &gindex);
    while (gindex != 0)
    {
        if (FTSimpleLayout::IsLatin(charcode))
        {
            FT_GlyphSlot ftSlot = face->Glyph(gindex, load_flags);
            if (ftSlot)
            {
                FTBBox bBox(ftSlot);
                
                if (upper_valid)
                {
                    if (upper_value < bBox.Upper().y)
                    {
                        upper_value = bBox.Upper().y;
                        //sqc_info () << "new_hi:" << upper_value << ", code: " << charcode;
                    }
                }
                else
                {
                    upper_value = bBox.Upper().y;
                    //sqc_info () << "new_hi:" << upper_value << ", code: " << charcode;
                    upper_valid = true;
                }
                
                if (lower_valid)
                {
                    if (bBox.Lower().y < lower_value)
                    {
                        lower_value = bBox.Lower().y;
                        //sqc_info () << "new_lo:" << lower_value << ", code: " << charcode;
                    }
                }
                else
                {
                    lower_value = bBox.Lower().y;
                    //sqc_info () << "new_lo:" << lower_value << ", code: " << charcode;
                    lower_valid = true;
                }
            }
        }
                                                                   
        charcode = FT_Get_Next_Char(face->Face(), charcode, &gindex);
    }
    
    if (upper_valid && lower_valid)
    {
        detected_result.hi = upper_value;
        detected_result.lo = lower_value;
    }
}

FTTextureGlyph* FTTextureFont::CheckGlyph(const unsigned int* codes, const int length)
{
    FTTextureGlyph* found = charMap.find(codes, length);
    if(found)
    {
        if ( possible_platform_specific_glyph(found->glyphIndex, codes, length) )
        {
            if (!found->image)
            {
                if (m_smile_service)
                {
					fill_smile_data(found, codes, length);
                }
            }
        }

        return found;
    }
    
	 
    unsigned int glyphIndex = FT_Get_Char_Index(face->Face(), *codes);
	
	/*
	//<test_code>
	if ((characterCode >= 'b' && characterCode <= 'x'))
	{
		glyphIndex = 0;
	}

	if ((characterCode >= 'B' && characterCode <= 'X'))
	{
		glyphIndex = 0;
	}
	//</test_code>
	*/
    
    if ( possible_platform_specific_glyph(glyphIndex, codes, length) )
    {
		if (m_smile_service)
		{
			FTTextureGlyph* added = glyphs.add();

			added->glyphIndex = 0;
			added->textureIndex = 0;
			added->rasterized = false;
			
			fill_smile_data(added, codes, length);

			charMap.insert(codes, length, added);

			return added;
		}
        else
        {
            return GetPlugGlyph();
        }
    }
    
    FT_GlyphSlot ftSlot = face->Glyph(glyphIndex, load_flags);
    if(!ftSlot)
    {
        err = face->Error();
        return 0;
    }
	
    FTTextureGlyph* added = glyphs.add();
    
	added->bBox = FTBBox(ftSlot);
	added->advance = ftSlot->advance.x / 64.0f;
	added->textureIndex = 0;
	added->rasterized = false;
	added->glyphIndex = glyphIndex;
    
    charMap.insert(codes, length, added);
    
    return added;
}

float FTTextureFont::LineHeight() const
{
    return height_correction*charSize->Height();
}


FT_Error FTTextureFont::Error() const
{
    return err;
}

void FTTextureFont::GenerateInnerShadowBitmap(const FT_Bitmap &bitmap, std::vector<unsigned char> &buf) const
{
    int width = bitmap.width;
    int height = bitmap.rows;
    
    buf.resize(width * height);
    std::fill(buf.begin(), buf.end(), 255);
    
    for (int y = 0; y < bitmap.rows; ++y) {
        for (int x = 0; x < bitmap.width; ++x) {
            int xDest = x;
            int yDest = y;
            int offDest = yDest * width + xDest;
            
            buf[offDest] = 255-bitmap.buffer[y * bitmap.width + x];
        }
    }
    
    std::vector<unsigned char> tbuf;
    tbuf.resize(buf.size());
    
    std::vector<unsigned char> tbuf2;
    tbuf2.resize((width+2) * (height+2) );
    std::fill(tbuf2.begin(), tbuf2.end(), 255);
    
    for (int y = 0; y< height; y++) {
        for (int x = 0; x< width; x++) {
            int xDest = x+1;
            int yDest = y+1;
            int offDest = yDest * (width+2) + xDest;
            int offSrc = y * width + x;
            tbuf2[offDest] = buf[offSrc];
        }
    }
            
    for (int y = 1; y< height+1; y++) {
        for (int x = 1 ; x< width+1; x++) {
            
            float c = float(tbuf2[y*(width+2)+x])*0.0 +
            float(tbuf2[(y+1)*(width+2)+(x+1)])*1.0 +
            float(tbuf2[(y-1)*(width+2)+(x+1)])*1.0 +
            float(tbuf2[(y+1)*(width+2)+(x-1)])*1.0 +
            float(tbuf2[(y-1)*(width+2)+(x-1)])*1.0 +
            float(tbuf2[(y+1)*(width+2)+(x+0)])*1.0 +
            float(tbuf2[(y-1)*(width+2)+(x+0)])*1.0 +
            float(tbuf2[(y+0)*(width+2)+(x-1)])*1.0 +
            float(tbuf2[(y+0)*(width+2)+(x+1)])*1.0;
            
            tbuf[(y-1)*width+(x-1)] = c / 8.0;
        }
    }
    
    
    for (int y = 0; y < bitmap.rows; ++y) {
        for (int x = 0; x < bitmap.width; ++x) {
            int xDest = x-innerOfsX;
            int yDest = y+innerOfsY;
            int offDest = yDest * width + xDest;
            int offSrc = y * width + x;
            
            float k = 1;
            if ((xDest < width) && (yDest<height) && (xDest >=0) && (yDest >=0)) {
                k = tbuf[offDest] / 255.0;
            }
            
            buf[offSrc] = k *  bitmap.buffer[y * bitmap.width + x];
        }
    }
    
}

float FTTextureFont::KernAdvance(FTTextureGlyph *left, unsigned int index2)
{
    if (!face->HaveKerning()) return 0.0f;
    
    FTTextureGlyph::kerning_t::const_iterator it = left->kerinig.find(index2);
    if (it==left->kerinig.end())
    {
        float kern = face->KernAdvance(left->glyphIndex,index2);
        left->kerinig.insert(std::make_pair(index2,kern));
        return kern;
    }
    return it->second;
}

void FTTextureFont::Blur(int width, int height, const std::vector<unsigned char> &in,std::vector<unsigned char> &output) const
{
    output.resize(in.size());
    for (int y = 1; y< height-1; y++) {
        for (int x = 1 ; x< width-1; x++) {
            
            float c = float(in[y*width+x])*1.0 +
            float(in[(y+1)*width+(x+1)])*0.5 +
            float(in[(y-1)*width+(x+1)])*0.5 +
            float(in[(y+1)*width+(x-1)])*0.5 +
            float(in[(y-1)*width+(x-1)])*0.5 +
            float(in[(y+1)*width+(x+0)])*1.0 +
            float(in[(y-1)*width+(x+0)])*1.0 +
            float(in[(y+0)*width+(x-1)])*1.0 +
            float(in[(y+0)*width+(x+1)])*1.0;
            
            output[y*width+x] = c/7.0;
        }
    }
    
    for (int y = 1; y< height-1; y++) {
        int x = 0;
            
        float c =
            float(in[y*width+x])*1.0 +
            float(in[(y+1)*width+(x+1)])*0.5 +
            float(in[(y-1)*width+(x+1)])*0.5 +
            float(in[(y+1)*width+(x+0)])*1.0 +
            float(in[(y-1)*width+(x+0)])*1.0 +
            float(in[(y+0)*width+(x+1)])*1.0;
        
        output[y*width+x] = c/5.0;

        x = width-1;
        
        c =
            float(in[y*width+x])*1.0 +
            float(in[(y+1)*width+(x-1)])*0.5 +
            float(in[(y-1)*width+(x-1)])*0.5 +
            float(in[(y+1)*width+(x+0)])*1.0 +
            float(in[(y-1)*width+(x+0)])*1.0 +
            float(in[(y+0)*width+(x-1)])*1.0;
        
        output[y*width+x] = c/5.0;
    }

    {
        for (int x = 1 ; x< width-1; x++) {
            
            int y=0;

            float c = float(in[y*width+x])*1.0 +
            float(in[(y+1)*width+(x+1)])*0.5 +
            float(in[(y+1)*width+(x-1)])*0.5 +
            float(in[(y+1)*width+(x+0)])*1.0 +
            float(in[(y+0)*width+(x-1)])*1.0 +
            float(in[(y+0)*width+(x+1)])*1.0;
            
            output[y*width+x] = c/5.0;

            y = height-1;
            
            c = float(in[y*width+x])*1.0 +
            float(in[(y-1)*width+(x+1)])*0.5 +
            float(in[(y-1)*width+(x-1)])*0.5 +
            float(in[(y-1)*width+(x+0)])*1.0 +
            float(in[(y+0)*width+(x-1)])*1.0 +
            float(in[(y+0)*width+(x+1)])*1.0;
            
            output[y*width+x] = c/5.0;
            
        }
    }
    
}

void FTTextureFont::GenerateOutlineBitmap(const FT_Bitmap &bitmap, int &addWidth, int &addHeight, std::vector<unsigned char> &buf) const
{    
    addWidth = addHeight = surf::outline_font_width_space_reserve * 2;
    
    int width = bitmap.width + addWidth;
    int height = bitmap.rows + addHeight;

    buf.resize(width * height);
    std::fill(buf.begin(), buf.end(), 0);
    
    // Draw first external outline
    if (outlineType == FTOutlineTypeExternalSingle || outlineType == FTOutlineTypeExternalDouble || outlineType == FTOutlineTypeExternalTriple)
    {
        int xOff = 0;
        int yOff = 0;

        for (int y = 0; y < bitmap.rows; ++y)
        {
            for (int x = 0; x < bitmap.width; ++x)
            {
                int xDest = x + xOff + surf::outline_font_width_space_reserve;
                int yDest = y + yOff + surf::outline_font_width_space_reserve;
                int offDest = yDest * width + xDest;
                
                buf[offDest] = Blend(bitmap.buffer[y * bitmap.width + x], buf[offDest]);
            }
        }
    }
    
    
    
    if (outlineType == FTOutlineTypeExternalSingle || outlineType == FTOutlineTypeExternalDouble || outlineType == FTOutlineTypeExternalTriple)
    {
        std::vector<unsigned char> tbuf;
        tbuf.resize(buf.size());
        for (int y = 1; y< height-1; y++)
        {
            for (int x = 1 ; x< width-1; x++)
            {
                
                 float c = float(buf[y*width+x])*1.0 +
                    float(buf[(y+1)*width+(x+1)])*0.44 +
                    float(buf[(y-1)*width+(x+1)])*0.44 +
                    float(buf[(y+1)*width+(x-1)])*0.44 +
                    float(buf[(y-1)*width+(x-1)])*0.44 +
                    float(buf[(y+1)*width+(x+0)])*0.88 +
                    float(buf[(y-1)*width+(x+0)])*0.88 +
                    float(buf[(y+0)*width+(x-1)])*0.88 +
                    float(buf[(y+0)*width+(x+1)])*0.88;
                
                if (c>255) c=255;
                
                tbuf[y*width+x] = c;
            }
        }
         
        if ( outlineType == FTOutlineTypeExternalDouble  || outlineType == FTOutlineTypeExternalTriple)
        {
            buf = tbuf;
            for (int y = 1; y< height-1; y++)
            {
                for (int x = 1 ; x< width-1; x++)
                {
                    float c = float(buf[y*width+x])*1.0 +
                    float(buf[(y+1)*width+(x+1)])*0.44 +
                    float(buf[(y-1)*width+(x+1)])*0.44 +
                    float(buf[(y+1)*width+(x-1)])*0.44 +
                    float(buf[(y-1)*width+(x-1)])*0.44 +
                    float(buf[(y+1)*width+(x+0)])*0.88 +
                    float(buf[(y-1)*width+(x+0)])*0.88 +
                    float(buf[(y+0)*width+(x-1)])*0.88 +
                    float(buf[(y+0)*width+(x+1)])*0.88;
                    
                    if (c>255) c=255;
                    
                    tbuf[y*width+x] = c;
                }
            }
        }
      
        if ( outlineType == FTOutlineTypeExternalTriple)
        {
            buf = tbuf;
            for (int y = 1; y< height-1; y++)
            {
                for (int x = 1 ; x< width-1; x++)
                {
                    float c = float(buf[y*width+x])*1.0 +
                    float(buf[(y+1)*width+(x+1)])*0.44 +
                    float(buf[(y-1)*width+(x+1)])*0.44 +
                    float(buf[(y+1)*width+(x-1)])*0.44 +
                    float(buf[(y-1)*width+(x-1)])*0.44 +
                    float(buf[(y+1)*width+(x+0)])*0.88 +
                    float(buf[(y-1)*width+(x+0)])*0.88 +
                    float(buf[(y+0)*width+(x-1)])*0.88 +
                    float(buf[(y+0)*width+(x+1)])*0.88;
                    
                    if (c>255) c=255;
                    
                    tbuf[y*width+x] = c;
                }
            }
        }
        
        if (outlineSoft)
        {
            Blur(width,height,tbuf, buf);
        }
        else
             buf = tbuf;
        
     }
}


bool FTTextureFont::Rasterize( FTTextureGlyph* glyph  )
{
    charSize->activate();
    FT_GlyphSlot ftSlot = face->Glyph(glyph->glyphIndex, load_flags);
    if(!ftSlot)
    {
        return false;
    }
        
    int err = FT_Render_Glyph(ftSlot, FT_RENDER_MODE_NORMAL);
    
    if(err || ftSlot->format != ft_glyph_format_bitmap)
    {
        return false;
    }
    
    FT_Bitmap bitmap = ftSlot->bitmap;
    
    int destWidth  = bitmap.width;
    int destHeight = bitmap.rows;
    
    if (!destWidth || !destHeight) return false;
    
    // Buffer height
    int bufferHeight = bitmap.rows;
    
    // Pointer to the data
    unsigned char *pBuffer = bitmap.buffer;
    
    std::vector<unsigned char> outlineData;
    
    if (outlineType == FTOutlineTypeInternal)
    {
        // Generate glyph with outline
        GenerateInnerShadowBitmap(bitmap, outlineData);
        
        // Update pointer
        pBuffer = &outlineData[0];
    }
    else if (outlineType != FTOutlineTypeNone)
    {
        // Generate glyph with outline
        int addWidth, addHeight;
        GenerateOutlineBitmap(bitmap, addWidth, addHeight, outlineData);
        
        // Update sizes
        destWidth += addWidth;
        destHeight += addHeight;
        bufferHeight += addHeight;
        
        // Update pointer
        pBuffer = &outlineData[0];
    }
    
    bool inRender = false;
    if (preRendered) {
        PostRender();
        inRender = true;
    }
    
    if(texturesList.empty())
    {
        CreateTexture();
        xOffset = yOffset = yOffsetNext = padding;
    }
    
    assert(!texturesList.empty());
    if (texturesList.empty())
    {
        return false;
    }
    
    int textureWidth = texturesList.back().textureWidth;
    int textureHeight = texturesList.back().textureHeight;
    
    if(xOffset > (textureWidth - destWidth - padding)  )
    {
        xOffset = padding;
        yOffset = yOffsetNext+padding;
    }
    
    if(yOffset > (textureHeight - destHeight - padding))
    {
        {
            numGlyphs = numGlyphs * 2 + remGlyphs;
            size_t total = ( face->GlyphCount() > glyphs.size() ) ? (face->GlyphCount() - glyphs.size()) : 0;
            if (total < numGlyphs )
            {
                numGlyphs = (unsigned int)total;
            }
            remGlyphs = numGlyphs;
        } 
        CreateTexture();
        textureWidth = texturesList.back().textureWidth;
        textureHeight = texturesList.back().textureHeight;
        xOffset = yOffset = yOffsetNext = padding;
    }
    
    if ( yOffsetNext < (yOffset+destHeight) )
    {
        yOffsetNext = yOffset+destHeight;
    }
    
    glyph->textureIndex = texturesList.size()-1;
    
    m_render_ctx->set_texture( texturesList.back().texture, true);
    
    texturesList.back().texture->update(xOffset, yOffset, destWidth, bufferHeight, pBuffer);
    
    
    sstl_assert( destHeight>=bufferHeight );
    int fillHeight = 2 + destHeight-bufferHeight;
    
    sstl_assert( yOffset+destHeight <= textureHeight );
    sstl_assert( xOffset+destWidth+2 <= textureWidth );
    sstl_assert( yOffset+bufferHeight+fillHeight <= textureHeight );
    
    if (remGlyphs)
    {
        --remGlyphs;
    }
    else
    {
        
    }
    
    glyph->uv[0].x = (static_cast<float>(xOffset) / static_cast<float>(textureWidth));
    glyph->uv[0].y = (static_cast<float>(yOffset) / static_cast<float>(textureHeight));
    glyph->uv[1].x = (static_cast<float>( destWidth) / static_cast<float>(textureWidth));
    glyph->uv[1].y = (static_cast<float>( destHeight) / static_cast<float>(textureHeight));
    
    glyph->corner = surf::surf_point(ftSlot->bitmap_left, ftSlot->bitmap_top);
    glyph->width = destWidth;
    glyph->height = destHeight;
    glyph->rasterized = true;
    
    DEBUG_FONT_LOG( this << " place symbol " << thisChar << " at texture " << glyph->textureIndex << " " << xOffset << "," << yOffset << " " << destWidth << "x" << destHeight );
   
    xOffset += destWidth + padding;
    
    
    if (inRender)
    {
        PreRender();
    }
    
    return true;
}

template <typename T,bool NoComplex>
inline surf::surf_point FTTextureFont::RenderI(const T* string, const int len, surf::surf_point position, const surf::surf_point& spacing, int renderMode,
                                               const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester,
                                               const surf::surf_color& up_color, const surf::surf_color& down_color,
                                               float gradient_center, float gradient_height)
{
    charSize->activate();
    
    // for multibyte - we can't rely on sizeof(T) == character
    FTUnicodeStringItr<T> ustr(string);
    size_t crntTexture = -1;
    
    if ( renderMode )
    {
        if (texturesList.empty())
        {
            /// euristic
            unsigned int ch = **ustr;
            if ( glyphs.size() > remGlyphs )
            {
                remGlyphs = numGlyphs = (unsigned int)glyphs.size();
            }
            else
            {
                if ( (ch >= L'0' && ch <= L'9') || ch == L'-' )
                {
                    remGlyphs = numGlyphs = 11;
                }
            }
        }
    }
    
    bool first_symbol_shift_inited=false;
    float first_symbol_shift_value=0.f;
    
    FTTextureGlyph* next_glyph = 0;
    for(int index = 0; (len < 0 && **ustr) || (len >= 0 && index < len); ++index)
    {
        unsigned int thisSequence[MAXIMUM_UTF32_SMILE_SEQUENCE]={0};
        int thisLength = ustr.curr_glyph_copy(thisSequence);
        ++ustr;
        unsigned int nextSequence[MAXIMUM_UTF32_SMILE_SEQUENCE]={0};
        int nextLength = ustr.curr_glyph_copy(nextSequence);
        
        FTTextureGlyph* glyph = (index!=0 ? next_glyph : CheckGlyph(thisSequence, thisLength));
        if ( glyph  )
        {
            if (renderMode)
            {
                if ( glyph->glyphIndex == 0  )
                {
                    const surf::surf_image_ptr& glyph_image = glyph->image;
                    if (glyph_image)
                    {
                        
                        if (!first_symbol_shift_inited)
                        {
                            if (renderMode & FTGL::RENDER_ARABIC)
                            {
                                first_symbol_shift_value = renderMode & FTGL::RENDER_TIMER ? 0.f : std::max(glyph->bBox.Upper().x, 0.0f); //arabic mode
                            }
                            else
                            {
                                first_symbol_shift_value = renderMode & FTGL::RENDER_TIMER ? 0.f : std::max(glyph->bBox.Lower().x, 0.0f); //normal mode
                            }
                            first_symbol_shift_inited = true;
                        }

                        if (outlineType == FTOutlineTypeNone)
                        {
                            crntTexture = -1;
                            PostRender();
                            m_render_ctx->push_color();
                            if (glyph->emoji)
                            {
                                m_render_ctx->set_color(ctx_color);
                            }
                            const float& descent =  glyph->height - glyph->corner.y; //usualy >=0
                            const float& px = floor(-first_symbol_shift_value + position.x + glyph->corner.x + 0.5f);
                            const float& py = floor(position.y - descent + 0.5f);
                            
                            glyph_image->draw(surf::surf_context_ptr(), surf::surf_point(px, py), false);
                            m_render_ctx->pop_color();
                            PreRender();
                        }
                    }
                }
                else
                {
                    if (glyph->rasterized || Rasterize(glyph))
                    {
                        if (!first_symbol_shift_inited)
                        {
                            if (renderMode & FTGL::RENDER_ARABIC)
                            {
                                first_symbol_shift_value = renderMode & FTGL::RENDER_TIMER ? 0.f : std::max(glyph->bBox.Upper().x, 0.0f); //arabic mode
                            }
                            else
                            {
                                first_symbol_shift_value = renderMode & FTGL::RENDER_TIMER ? 0.f : std::max(glyph->bBox.Lower().x, 0.0f); //normal mode
                            }
                            first_symbol_shift_inited = true;
                        }
                        if (crntTexture != glyph->textureIndex)
                        {
                            crntTexture = glyph->textureIndex;
                            PostRender();
                            PreRender();
                            m_render_ctx->set_texture(texturesList[crntTexture].texture, true);
                        }
                        const float& descent =  glyph->height - glyph->corner.y; //usualy >=0
                        const float& px = floor(-first_symbol_shift_value + position.x + glyph->corner.x + 0.5f);
                        const float& py = floor(position.y - descent + 0.5f);
                        if (NoComplex)
                        {
                            if (gradient_height == 0.0f) //Для обычнойго лейбла
                            {
                                m_render_ctx->draw_quad(px, py, glyph->width, glyph->height,
                                    glyph->uv[0].x,
                                    glyph->uv[0].y,
                                    glyph->uv[1].x,
                                    glyph->uv[1].y);
                            }
                            else
                            {
                                //TODO:: FIXME: Необходимо исправить этот код
                                float gradient_up = gradient_center + gradient_height / 2.0f;
                                float gradient_bottom = gradient_up - gradient_height;
                                
                                float up_diff = gradient_up - glyph->bBox.Upper().y;
                                float down_diff = std::abs(gradient_bottom - glyph->bBox.Lower().y);
                                
                                sstl_assert(down_diff >= 0.0f);
                                sstl_assert(up_diff >= 0.0f);
                                
                                float top_percent = up_diff / gradient_height;
                                float bottom_percent = down_diff / gradient_height;
                                
                                surf::surf_color new_up_color = up_color;
                                surf::surf_color new_down_color = down_color;
                                
                                new_up_color.r = new_up_color.r + (new_down_color.r - new_up_color.r) * top_percent;
                                new_up_color.g = new_up_color.g + (new_down_color.g - new_up_color.g) * top_percent;
                                new_up_color.b = new_up_color.b + (new_down_color.b - new_up_color.b) * top_percent;

                                new_down_color.r = new_down_color.r - (new_down_color.r - new_up_color.r) * bottom_percent;
                                new_down_color.g = new_down_color.g - (new_down_color.g - new_up_color.g) * bottom_percent;
                                new_down_color.b = new_down_color.b - (new_down_color.b - new_up_color.b) * bottom_percent;
                                
                                
                                m_render_ctx->draw_quad_nc_gradient(px, py, glyph->width, glyph->height,
                                    glyph->uv[0].x,
                                    glyph->uv[0].y,
                                    glyph->uv[1].x,
                                    glyph->uv[1].y, new_up_color, new_down_color);
                            }
                        }
                        else
                        {
                            if (gradient_height == 0.0f) //Для обычнойго лейбла
                            {
                                m_render_ctx->draw_quad(px, py, glyph->width, glyph->height,
                                    glyph->uv[0].x,
                                    glyph->uv[0].y,
                                    glyph->uv[1].x,
                                    glyph->uv[1].y);
                            }
                            else
                            {
                                //TODO:: FIXME: Необходимо исправить этот код
                                float gradient_up = gradient_center + gradient_height / 2.0f;
                                float gradient_bottom = gradient_up - gradient_height;
                                
                                float up_diff = gradient_up - glyph->bBox.Upper().y;
                                float down_diff = std::abs(gradient_bottom - glyph->bBox.Lower().y);
                                
                                sstl_assert(down_diff >= 0.0f);
                                sstl_assert(up_diff >= 0.0f);
                                
                                float top_percent = up_diff / gradient_height;
                                float bottom_percent = down_diff / gradient_height;
                                
                                surf::surf_color new_up_color = up_color;
                                surf::surf_color new_down_color = down_color;
                                
                                new_up_color.r = new_up_color.r + (new_down_color.r - new_up_color.r) * top_percent;
                                new_up_color.g = new_up_color.g + (new_down_color.g - new_up_color.g) * top_percent;
                                new_up_color.b = new_up_color.b + (new_down_color.b - new_up_color.b) * top_percent;

                                new_down_color.r = new_down_color.r - (new_down_color.r - new_up_color.r) * bottom_percent;
                                new_down_color.g = new_down_color.g - (new_down_color.g - new_up_color.g) * bottom_percent;
                                new_down_color.b = new_down_color.b - (new_down_color.b - new_up_color.b) * bottom_percent;
                                
                                
                                m_render_ctx->draw_quad_nc_gradient(px, py, glyph->width, glyph->height,
                                    glyph->uv[0].x,
                                    glyph->uv[0].y,
                                    glyph->uv[1].x,
                                    glyph->uv[1].y, new_up_color, new_down_color);
                            }
                        }
                    }
                }
            }
        }
        
        next_glyph = CheckGlyph(nextSequence, nextLength);
       
        
        if (pen_result_requester)
        {
            if (!pen_result_requester->is_valid_first())
            {
                pen_result_requester->set_first_pen(position);
            }
            
            if (pen_result_requester->get_caret_position() == 0 && super_counter == 0)
            {
                pen_result_requester->set_current_pen(position);
                pen_result_requester->set_last_pen(position);
            }
        }
        
        
        float advance_value = 0;
        
        if (glyph)
        {
            if (renderMode & FTGL::RENDER_ARABIC)
            {
                advance_value = Advance(next_glyph, glyph); //arabic mode
            }
            else
            {
                advance_value = Advance(glyph, next_glyph); //normal mode
            }
        }
        
        if (renderMode & FTGL::RENDER_ARABIC)
        {
            position.x-= advance_value; //arabic mode
        }
        else
        {
            position.x+= advance_value; //normal mode
        }
        
        if (*nextSequence)
        {
            if (renderMode & FTGL::RENDER_ARABIC)
            {
                position -= spacing; //arabic mode
            }
            else
            {
                position += spacing; //normal mode
            }
        }

        ++super_counter;
        
        if (pen_result_requester)
        {
            if (pen_result_requester->get_caret_position() == super_counter)
            {
                pen_result_requester->set_current_pen(position);
            }
            
            pen_result_requester->set_last_pen(position);
        }
    }
    
    return position;
}


void FTTextureFont::RenderUnderlineI( const surf::surf_point& position, float length, int /*renderMode*/ )
{
    if (!m_render_ctx)
        return;
    
    const unsigned int ui = '_';
    if(FTTextureGlyph* glyph = CheckGlyph(&ui, 1))
    {
        if ( glyph->glyphIndex == 0  )
        {
            const surf::surf_image_ptr& glyph_image = glyph->image;
            if (glyph_image)
            {
                if (outlineType == FTOutlineTypeNone)
                {
                    PostRender();
                    
                    const float& descent =  glyph->height - glyph->corner.y;
                    const float& dx = floor(position.x + glyph->corner.x + 0.5f);
                    const float& dy = floor(position.y - descent + 0.5f);
                    
                    const surf::surf_point& point = surf::surf_point(dx, dy);
                    const surf::surf_nsize& size = glyph_image->get_size();
                    
                    if (length > size.cx)
                    {
                        const float thirder = 0.333;
                        const surf::surf_rect rect_from_left_side( 0, 0, thirder*size.cx, size.cy );
                        const surf::surf_rect rect_from_middle_side( thirder*size.cx, 0, (1-2*thirder)*size.cx, size.cy );
                        const surf::surf_rect rect_from_right_side( (1-thirder)*size.cx, 0, thirder*size.cx, size.cy );
                        
                        const surf::surf_rect rect_to_left_side( point.x, point.y, thirder*size.cx, size.cy );
                        glyph_image->draw(surf::surf_context_ptr(), rect_to_left_side, rect_from_left_side);
                        
                        const surf::surf_rect rect_to_middle_side( point.x+thirder*size.cx, point.y, length-2*thirder*size.cx, size.cy );
                        glyph_image->draw(surf::surf_context_ptr(), rect_to_middle_side, rect_from_middle_side);
                        
                        const surf::surf_rect rect_to_right_side( point.x+length-thirder*size.cx, point.y, thirder*size.cx, size.cy );
                        glyph_image->draw(surf::surf_context_ptr(), rect_to_right_side, rect_from_right_side);
                    }
                    else
                    {
                        const surf::surf_rect rect_from_all( 0, 0, size.cx, size.cy );
                        const surf::surf_rect rect_to_all( point.x, point.y, length, size.cy );
                        glyph_image->draw(surf::surf_context_ptr(), rect_to_all, rect_from_all);
                    }
                    
                    PreRender();
                }
            }
        }
        else
        {
            if ( glyph->rasterized ||  Rasterize(glyph) )
            {
                PostRender();
                PreRender();
                
                const long crntTexture = glyph->textureIndex;
                m_render_ctx->set_texture(texturesList[crntTexture].texture, true);
                
                const float& descent =  glyph->height - glyph->corner.y;
                float dx = floor(position.x + glyph->corner.x + 0.5f);
                float dy = floor(position.y - descent + 0.5f);
                
                if (length > glyph->width)
                {
                    const float thirder = 0.333;
                    
                    m_render_ctx->draw_quad(dx, dy,
                                            thirder*glyph->width, glyph->height,
                                            glyph->uv[0].x, glyph->uv[0].y,
                                            thirder*glyph->uv[1].x, glyph->uv[1].y);
                    
                    m_render_ctx->draw_quad(dx +thirder*glyph->width, dy,
                                            length -2*thirder*glyph->width, glyph->height,
                                            glyph->uv[0].x +thirder*glyph->uv[1].x, glyph->uv[0].y,
                                            thirder*glyph->uv[1].x, glyph->uv[1].y);
                    
                    m_render_ctx->draw_quad(dx +length-thirder*glyph->width, dy,
                                            thirder*glyph->width, glyph->height,
                                            glyph->uv[0].x+2*thirder*glyph->uv[1].x, glyph->uv[0].y,
                                            thirder*glyph->uv[1].x, glyph->uv[1].y);
                }
                else
                {
                    m_render_ctx->draw_quad(dx , dy,
                                            length, glyph->height,
                                            glyph->uv[0].x, glyph->uv[0].y,
                                            glyph->uv[1].x, glyph->uv[1].y);
                }
            }
        }
    }
}

void FTTextureFont::PreRender() 
{
	preRendered = true;
    m_render_ctx->begin_draw_text();
    charSize->activate();
}


void FTTextureFont::PostRender() 
{
	preRendered = false;
    m_render_ctx->end_draw_text();
}


surf::surf_point FTTextureFont::Render(const unsigned char* string, int len, surf::surf_point position, const surf::surf_point& spacing, int renderMode,
                                       const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester,
                                       const surf::surf_color& up_color, const surf::surf_color& down_color, float gradient_center, float gradient_height)
{
    surf::surf_point tmp;
    if (preRendered)
    {
        if ( m_render_ctx->crnt_transform.is_complex())
            tmp = RenderI<unsigned char,false>((const unsigned char *)string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color, gradient_center, gradient_height);
        else
            tmp = RenderI<unsigned char,true>((const unsigned char *)string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color, gradient_center, gradient_height);
    }
    else
    {
        PreRender();
        if ( m_render_ctx->crnt_transform.is_complex())
            tmp = RenderI<unsigned char,false>((const unsigned char *)string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color, gradient_center, gradient_height);
        else
            tmp = RenderI<unsigned char,true>((const unsigned char *)string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color, gradient_center, gradient_height);
        PostRender();
    }
    return tmp;
}

void FTTextureFont::RenderUnderline( const surf::surf_point& position, float length, int renderMode ) {
    if (preRendered)
	{
		RenderUnderlineI(position,length,renderMode);
	}
	else 
	{
		PreRender();
		RenderUnderlineI(position,length,renderMode);
		PostRender();
	}
}

surf::surf_point FTTextureFont::Render(const unsigned short * string, const int len, surf::surf_point position, const surf::surf_point& spacing, int renderMode,
                                       const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester,
                                       const surf::surf_color& up_color, const surf::surf_color& down_color)
{
    surf::surf_point tmp;
	if (preRendered)
	{
        if ( m_render_ctx->crnt_transform.is_complex())
            tmp = RenderI<unsigned short,false>(string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color);
        else 
            tmp = RenderI<unsigned short,true>(string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color);
	}
	else 
	{
		PreRender();
        if ( m_render_ctx->crnt_transform.is_complex())
            tmp = RenderI<unsigned short,false>(string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color);
        else 
            tmp = RenderI<unsigned short,true>(string, len, position, spacing, renderMode, ctx_color, super_counter, pen_result_requester, up_color, down_color);
		PostRender();
	}
    return tmp;
}


template <typename T>
inline FTBBox FTTextureFont::BBoxI(const T* string, const int len, const surf::surf_point& position_, const surf::surf_point& spacing, bool alignNumerical)
{
    charSize->activate();
    FTBBox totalBBox;
    
    FTTextureGlyph* glyph = NULL;
    FTTextureGlyph* next_glyph = NULL;
    
    /* Only compute the bounds if string is non-empty. */
    if(string && ('\0' != string[0]))
    {
        surf::surf_point position = position_;
        // for multibyte - we can't rely on sizeof(T) == character
        FTUnicodeStringItr<T> ustr(string);
        
        unsigned int thisSequence[MAXIMUM_UTF32_SMILE_SEQUENCE]={0};
        int thisLength = ustr.curr_glyph_copy(thisSequence);
        ++ustr;
        unsigned int nextSequence[MAXIMUM_UTF32_SMILE_SEQUENCE]={0};
        int nextLength = ustr.curr_glyph_copy(nextSequence);
        
        
        glyph = CheckGlyph(thisSequence, thisLength);
        
        if( glyph )
        {
            totalBBox = glyph->bBox;
            totalBBox += position;
        }
        next_glyph = CheckGlyph(nextSequence, nextLength);
        position.x += Advance(glyph, next_glyph);

        FTBBox numericalBBox;
        if(alignNumerical)
        {
            for(unsigned int ch='0'; ch<='9'; ++ch)
            {
                FTTextureGlyph* glyph = CheckGlyph(&ch, 1);
                if(glyph)
                {
                    numericalBBox |= glyph->bBox;
                }
            }
        }
        
        /* Expand totalBox by each glyph in string */
        for(int index = 1; (len < 0 && **ustr) || (len >= 0 && index < len); ++index)
        {
            thisLength = ustr.curr_glyph_copy(thisSequence);
            ustr++;
            nextLength = ustr.curr_glyph_copy(nextSequence);
            
            glyph = next_glyph;
            if( glyph )
            {
                position += spacing;
                
                FTBBox tempBBox = glyph->bBox;
                tempBBox += position;
                
                if(alignNumerical)
                {
                   //нужна коррекция, но высоту могут расширять только цифровые символы
                   tempBBox = FTBBox(tempBBox.Lower().x, numericalBBox.Lower().y, tempBBox.Upper().x, numericalBBox.Upper().y);
                }
                else
                {
                    //nothing to do - коррекция высоты не нужна
                }
                
                
                totalBBox |= tempBBox;
            }
            next_glyph = CheckGlyph(nextSequence, nextLength);
            position.x += Advance(glyph, next_glyph);

        }
    }
    
    return totalBBox;
}


FTBBox FTTextureFont::BBox(const unsigned char *string, const int len,
                    const surf::surf_point& position, const surf::surf_point& spacing, bool alignNumerical)
{
    /* The chars need to be unsigned because they are cast to int later */
    return BBoxI((const unsigned char *)string, len, position, spacing, alignNumerical);
}

FTBBox FTTextureFont::BBox(const unsigned short* string, const int len,
            const surf::surf_point& position, const surf::surf_point& spacing, bool alignNumerical) {
     return BBoxI(string, len, position, spacing, alignNumerical);
}


FTTextureFont::GlyphVector::~GlyphVector() {
    for (shunks_list::iterator it = shunks.begin();it!=shunks.end();++it)
        delete (*it);
}
void FTTextureFont::GlyphVector::alloc() {
    if (shunks.empty()) {
        shunks.push_back(new shunk(shunk_initial_size));
        return;
    }
    shunks.push_back(new shunk(shunks.back()->capacity*2));
}

FTTextureGlyph *FTTextureFont::GlyphVector::add() {
    if (shunks.empty())
        alloc();
    if (shunks.back()->size>=shunks.back()->capacity)
        alloc();
    ++all_size;
    size_t idx = shunks.back()->size++;
    return &shunks.back()->data[idx];
}

FTTextureGlyph* FTTextureFont::GetPlugGlyph()
{
    const unsigned int ui = PLUG_SYMBOL;
    return CheckGlyph( &ui, 1 );
}

FT_GlyphSlot FTTextureFont::get_glyph_slot(const unsigned char* string)
{
    charSize->activate();
    FTUnicodeStringItr<unsigned char> ustr(string);
    
    unsigned int thisSequence[MAXIMUM_UTF32_SMILE_SEQUENCE]={0};
    int thisLength = ustr.curr_glyph_copy(thisSequence);
    
    CheckGlyph(thisSequence, thisLength);
    
    auto glyph_index = FT_Get_Char_Index(face->Face(), *thisSequence);
    sstl_assert(glyph_index >  0);
    FT_GlyphSlot glyph_slot = face->Glyph(glyph_index, load_flags);
    
    return glyph_slot;
}
