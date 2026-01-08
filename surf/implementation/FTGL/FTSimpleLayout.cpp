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


#include <ctype.h>
#include <wctype.h>

#include "FTInternals.h"
#include "FTUnicode.h"

#include "FTSimpleLayout.h"
#include "FTGLTextureFont.h"

namespace sqc_ftgl {
    static int iswspace(wint_t wc)
    {
        static const wchar_t spaces[] = {
            ' ', '\t', '\n', '\r', 11, 12,  0x0085,
            0x2000, 0x2001, 0x2002, 0x2003, 0x2004, 0x2005,
            0x2006, 0x2008, 0x2009, 0x200a,
            0x2028, 0x2029, 0x205f, 0x3000, 0
        };
        return wc && wcschr(spaces, wc);
    }
}

//
//  FTSimpleLayout
//


FTSimpleLayout::FTSimpleLayout()
    : err(0)
    , alignNumerical(false)
{
    currentFont = NULL;
    lineLength = 100.0f;
    alignment = FTGL::ALIGN_LEFT;
    lineSpacing = 1.0f;
    literaSpacing = 0.f;
}



FTSimpleLayout::~FTSimpleLayout() {
}



FT_Error FTSimpleLayout::Error() const {
    return err;
}



void FTSimpleLayout::SetFont(FTTextureFont *fontInit) {
    currentFont = fontInit;
}



FTTextureFont *FTSimpleLayout::GetFont() {
    return currentFont;
}



void FTSimpleLayout::SetLineLength(const float LineLength) {
    lineLength = LineLength;
}



float FTSimpleLayout::GetLineLength() const {
    return lineLength;
}



void FTSimpleLayout::SetAlignment(const FTGL::TextAlignment Alignment) {
    alignment = Alignment;
}



FTGL::TextAlignment FTSimpleLayout::GetAlignment() const {
    return alignment;
}



void FTSimpleLayout::SetLineSpacing(const float LineSpacing) {
    lineSpacing = LineSpacing;
}



float FTSimpleLayout::GetLineSpacing() const {
    return lineSpacing;
}

void FTSimpleLayout::SetLiteraSpacing(const float LiteraSpacing) {
    literaSpacing = LiteraSpacing;
}



float FTSimpleLayout::GetLiteraSpacing() const {
    return literaSpacing;
}

void FTSimpleLayout::SetAlignNumerical(bool b)
{
    alignNumerical = b;
}

bool FTSimpleLayout::GetAlignNumerical() const
{
    return alignNumerical;
}

const surf::surf_point& FTSimpleLayout::get_pen() const
{
    return pen;
}

FTBBox FTSimpleLayout::BBox(const unsigned char *string, const int& renderMode, const int len, const surf::surf_point& position, float* pfits)
{
    FTBBox tmp;
    int super_counter = 0;
    float fits = WrapTextI(string, len, position, renderMode, &tmp, surf::surf_color(), super_counter, NULL);
    if (pfits) *pfits = fits;
    return tmp;
}

void FTSimpleLayout::Render(const unsigned char *string, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester, int renderMode, const int len, const surf::surf_point& position)
{
    WrapTextI(string, len, position, renderMode, NULL, ctx_color, super_counter, pen_result_requester);
}

int FTSimpleLayout::sqc_iswspace(wint_t _wc)
{
#ifdef __ANDROID__
    static const unsigned int CapitalCyrillicR = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xd0\xa0");
    static const unsigned int ChinaComa = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x8c");

    if(_wc == CapitalCyrillicR || _wc == ChinaComa)
    {
        return 0;
    }

    return iswspace(_wc);
#else
    return iswspace(_wc);
#endif
}

template <typename T>
inline float FTSimpleLayout::WrapTextI( const T *buf, const int len, const surf::surf_point& position, int renderMode, FTBBox *bounds, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester)
{
    int output_wrapped_counter = 0;
    
    bool fitsHorizontally = true;
    
    FTUnicodeStringItr<T> breakItr (buf);     // points to the last break character
    FTUnicodeStringItr<T> lineStart(buf);     // points to the line start
    static const unsigned int chinaComma =      **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x8c");    // symbol china comma
    static const unsigned int chinaFullPoint =  **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x80\x82");    // symbol china full point (and japanesse)
    static const unsigned int japComma =        **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x80\x81");    // symbol japanesse comma
    
    static const unsigned int japQuotesOpen  = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x80\x8C");    // symbol japanesse open "
    static const unsigned int japQuotesClose = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x80\x8D");    // symbol japanesse close "
    
    static const unsigned int japKatakanaHiragana = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x83\xbc"); // symbol japanesse ー (Katakana-Hiragana Prolonged Sound Mark)
    static const unsigned int japExclamation =      **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x81"); // U+FF01	！	\xef\xbc\x81	FULLWIDTH EXCLAMATION MARK
    static const unsigned int japColon =            **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x9A");
    static const unsigned int japDoor =            **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x83\x88"); //ト

    const bool can_start_new_line = (renderMode & FTGL::RENDER_SINGLE_LINE) != FTGL::RENDER_SINGLE_LINE;
    
    float nextStart =    0.0;   // total width of the current line
    float breakWidth =   0.0;   // width of the line up to the last word break
    float currentWidth = 0.0;   // width of all characters on the current line
    float prevWidth         ;   // width of all characters but the current glyph
    float wordLength =   0.0;   // length of the block since the last break char
    float fitsRatio =    1.0;   // ratio of not fit horizontally word to line lenght
    int charCount =      0;     // number of characters so far on the line
    int breakCharCount = 0;     // number of characters before the breakItr
    float glyphBgn, glyphEnd, glyphWidth, advance;
    FTBBox glyphBounds;

    if (renderMode & FTGL::RENDER_DRAW)
        currentFont->PreRender();

    // Reset the pen position
    pen.y = 0;
	
    // If we have bounds mark them invalid
    if(bounds)
		bounds->Invalidate();

	// Scan the input for all characters that need output
	FTUnicodeStringItr<T> prevItr(buf);
    for (FTUnicodeStringItr<T> itr(buf); **itr; prevItr = itr++, charCount++)
    {
        if(**prevItr=='\n')
        {
            while( **itr && (**itr != '\n') && sqc_iswspace(**itr))
            {
                ++itr;
            }
        }
        
        if( !**itr )
        {
            break;
        }
        
		// Find the width of the current glyph
		glyphBounds = currentFont->BBox(itr.getBufferFromHere(), 1, surf::surf_point(), surf::surf_point(GetLiteraSpacing(), 0.f));
        glyphBgn = glyphBounds.Lower().x;
        glyphEnd = glyphBounds.Upper().x;
        glyphWidth = glyphEnd - glyphBgn;

		//surf_info() << "[smile] glyphWidth: " << glyphWidth << " buf:" << itr.getBufferFromHere();

        advance = currentFont->Advance(itr.getBufferFromHere(), 1, GetLiteraSpacing());
        
        /*
        //нижеследующий воркэраунд более не требуется, так как исправил код отвечающий за вычисление размеров касаемо проблематики влазит/невлазит в rect
        
        //<workaround>
        //исправление неправильного вычисления размера одиночного японского знака
        if (
           **itr==japExclamation    // "!"  https://redmine.sqtools.ru/issues/168310
           || **itr==japColon       // ":"  https://redmine.sqtools.ru/issues/168304
        )
        {
            glyphWidth = 0.5*advance;
        }
        
        if (
           **itr==japQuotesOpen         // https://redmine.sqtools.ru/issues/261761
            || **itr==japQuotesClose    // https://redmine.sqtools.ru/issues/261761
            || **itr==japDoor           // "ト"  https://redmine.sqtools.ru/issues/303611
        )
        {
            glyphWidth = advance;
        }

        //</workaround>
        */
        
		prevWidth = currentWidth;
		// Compute the width of all glyphs up to the end of buf[i]
        currentWidth = nextStart + (nextStart > 0 ? glyphEnd : glyphWidth);
		// Compute the position of the next glyph
		nextStart += advance;
        // Next itr for working with china symbols
        FTUnicodeStringItr<T> nextItr = itr;
        ++nextItr;
        
        //необходим перенос?
        bool q1 = (currentWidth > lineLength) || (**itr == '\n');
        
        //перенос допустим?
        bool q2 = sqc_iswspace(**itr)
        || (**itr == '-' && !IsNumber(**nextItr))
        || **itr == '!'
        || **itr == japExclamation
        || **itr == japComma
        || **itr == japKatakanaHiragana
        || **itr == chinaComma
        || **itr == chinaFullPoint
        || ( IsCJK(**itr) && ( IsCJK(**nextItr) || IsNumber(**nextItr) ) && **nextItr != chinaComma &&
             **nextItr != chinaFullPoint && **nextItr != japComma && ( !IsKorean(**itr) || !IsKorean(**nextItr) ))
        || IsEmoji(*itr, itr.curr_glyph_utf32_length());
        
        // See if the current character is a space, a break or a regular character
		if(q1 && can_start_new_line) {

			// A non whitespace character has exceeded the line length.  Or a
			// newline character has forced a line break.  Output the last
			// line and start a new line after the break character.
			// If we have not yet found a break, break on the last character
			if(breakItr == lineStart || (**itr == '\n') || sqc_iswspace(**itr))
            {
				// Break on the previous character
				breakItr = prevItr;
				breakCharCount = charCount - 1;
				breakWidth = prevWidth;
				// None of the previous words will be carried to the next line
				wordLength = 0;
				// If the current character is a newline discard its advance
				if(**itr == '\n' || sqc_iswspace(**itr))
                    advance = 0;
                else
                    fitsHorizontally = false;
			}
				
			float remainingWidth = lineLength - breakWidth;
				
			// Render the current substring
			FTUnicodeStringItr<T> breakChar = breakItr;
			// move past the break character and don't count it on the next line either
			++breakChar;
            --charCount;
            
			// If the break character is a newline do not render it
			if(**breakChar && (**breakChar == '\n'))
            {
				++breakChar;
                --charCount;

                // If the character after \n is a whitespace do not render it
                while(**breakChar && (**breakChar != '\n') && sqc_iswspace(**breakChar))
                {
                    ++breakChar;
                }
            }

            if(charCount < 0)
                charCount = -1;

            if (breakCharCount<0)
            {
                breakCharCount=0;
            }
            else
            {
                    OutputWrappedI(lineStart.getBufferFromHere(), breakCharCount + (bounds?(**breakItr == '-'?1:0):0), position, renderMode, lineLength, remainingWidth, bounds, ctx_color, super_counter, pen_result_requester, output_wrapped_counter);
            }
            
            // Store the start of the next line
            lineStart = breakChar;
            // TODO: Is Height() the right value here?
            pen += surf::surf_point(0, -currentFont->LineHeight() * GetLineSpacing());
			// The current width is the width since the last break
			wordLength += advance;
            nextStart = wordLength;
            currentWidth = wordLength;
			// Reset the safe break for the next line
			breakItr = lineStart;
			charCount -= breakCharCount;
		}
		else if( q2 ) {
            if(!fitsHorizontally) {
                fitsHorizontally = true;
                float ratio = (wordLength+lineLength)/lineLength;
                if( fitsRatio < ratio)
                    fitsRatio = ratio;
            }
                
			// This is the last word break position
			wordLength = 0;
			breakItr = itr;
			breakCharCount = charCount;
				
				// Record the width of the start of the block
				breakWidth = currentWidth;
		} else {
			wordLength += advance;
		}
	}
    
    if(!can_start_new_line)
    {
        const float ratio = currentWidth / lineLength;
        
        if(fitsRatio < ratio)
            fitsRatio = ratio;
    }
    
    ///
    if(!fitsHorizontally) {
        fitsHorizontally = true;
        float ratio = (wordLength+lineLength)/lineLength;
        if( fitsRatio < ratio)
            fitsRatio = ratio;
    }

		
	float remainingWidth = lineLength - currentWidth;
	// Render any remaining text on the last line
	// Disable justification for the last row
	if(alignment == FTGL::ALIGN_JUSTIFY)
    {
		alignment = FTGL::ALIGN_LEFT;
        OutputWrappedI(lineStart.getBufferFromHere(), -1, position, renderMode, lineLength, remainingWidth, bounds, ctx_color, super_counter, pen_result_requester, output_wrapped_counter);
		alignment = FTGL::ALIGN_JUSTIFY;
	}
	else
    {
        OutputWrappedI(lineStart.getBufferFromHere(), -1, position, renderMode, lineLength, remainingWidth, bounds, ctx_color, super_counter, pen_result_requester, output_wrapped_counter);
	}
    
    if (renderMode & FTGL::RENDER_DRAW)
        currentFont->PostRender();
    
    return fitsRatio;
}

template <typename T>
inline void FTSimpleLayout::OutputWrappedI(const T* buf_raw, const int len_raw, const surf::surf_point& position, int renderMode, const float lineLength, const float remainingWidth, FTBBox *bounds, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester, int & output_wrapper_counter)
{
    const T* buf = buf_raw;
    int len = len_raw;
    if(output_wrapper_counter>0)
    {
        int leading_whitespaces = 0;
        FTUnicodeStringItr<T> itr(buf_raw);
        while(sqc_iswspace(**itr))
        {
            ++leading_whitespaces;
            ++itr;
        }
        if(leading_whitespaces>0)
        {
            buf = itr.getBufferFromHere();
            if(len_raw >= leading_whitespaces)
            {
                len = len_raw - leading_whitespaces;
            }
        }
    }
    ++output_wrapper_counter;

    
    float distributeWidth = 0.0;
    // Align the text according as specified by Alignment
    switch (alignment)
    {
        case FTGL::ALIGN_LEFT:
            if (renderMode & FTGL::RENDER_ARABIC)
            {
                pen.x = lineLength - remainingWidth; //arabic mode
            }
            else
            {
                pen.x = 0; //normal mode
            }
            break;
        case FTGL::ALIGN_CENTER:
            if (renderMode & FTGL::RENDER_ARABIC)
            {
                pen.x = lineLength - 0.5 * remainingWidth; //arabic mode
            }
            else
            {
                pen.x = 0.5 * remainingWidth; //normal mode
            }
            break;
        case FTGL::ALIGN_RIGHT:
            if (renderMode & FTGL::RENDER_ARABIC)
            {
                pen.x = lineLength; //arabic mode
            }
            else
            {
                pen.x = remainingWidth; //normal mode
            }
            break;
        case FTGL::ALIGN_JUSTIFY:
            if (renderMode & FTGL::RENDER_ARABIC)
            {
                pen.x = lineLength - remainingWidth; //arabic mode
            }
            else
            {
                pen.x = 0; //normal mode
            }
            distributeWidth = remainingWidth;
            break;
    }
	
    
    // If we have bounds expand them by the line's bounds, otherwise render
    // the line.
    if(bounds)
    {
        FTBBox temp = currentFont->BBox(buf, len, surf::surf_point(), surf::surf_point(GetLiteraSpacing(), 0.f), GetAlignNumerical());
		
        // Add the extra space to the upper x dimension
        temp = FTBBox(temp.Lower() + pen,
                      temp.Upper() + pen + surf::surf_point(distributeWidth, 0));
		
        // See if this is the first area to be added to the bounds
        if(bounds->IsValid())
        {
            *bounds |= temp;
        }
        else
        {
            *bounds = temp;
        }
    }
    else
    {
        RenderSpaceI(buf, len, position, renderMode, distributeWidth, ctx_color, super_counter, pen_result_requester);
    }
}

template <typename T>
inline void FTSimpleLayout::RenderSpaceI(const T *string, const int len, const surf::surf_point& position, int renderMode, const float extraSpace, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester)
{
    float space = 0.0;
	
    // If there is space to distribute, count the number of spaces
    if(extraSpace > 0.0)
    {
        int numSpaces = 0;
		
        // Count the number of space blocks in the input
        FTUnicodeStringItr<T> prevItr(string), itr(string);
        for (int i = 0; ((len < 0) && **itr) || ((len >= 0) && (i <= len)); ++i, prevItr = itr++ )
        {
            // If this is the end of a space block, increment the counter
            if((i > 0) && !sqc_iswspace(**itr) && sqc_iswspace(**prevItr))
            {
                numSpaces++;
            }
        }
		
        space = extraSpace/numSpaces;
    }

    float from = pen.x;
    
    const surf::surf_point& litera_spacing = surf::surf_point(GetLiteraSpacing(), 0.f);
    
	// Output all characters of the string
    FTUnicodeStringItr<T> prevItr(string);
    
    FTUnicodeStringItr<T> itr(string);
    
    FTUnicodeStringItr<T> fromItr = prevItr;
    int crntSize = 0;
    for(int index = 0; ((len < 0) && **itr) || ((len >= 0) && (index <= len));  ++index, prevItr = itr++)
    {
        // If this is the end of a space block, distribute the extra space
        // inside it
        if((index > 0) && !sqc_iswspace(**itr) && sqc_iswspace(**prevItr))
        {
            if (crntSize)
            {
                pen = - position + currentFont->Render(fromItr.getBufferFromHere(), crntSize, position + pen, litera_spacing, renderMode, ctx_color, super_counter, pen_result_requester, surf::surf_color(0.0f, 0.0f, 0.0f, 0.0f), surf::surf_color(0.0f, 0.0f, 0.0f, 0.0f)) ;
            }
            
            crntSize = 0;
            fromItr = itr;
            pen += surf::surf_point(space, 0);
        }
		++crntSize;
    }
    if (crntSize)
    {
        pen = - position + currentFont->Render(fromItr.getBufferFromHere(), crntSize, position + pen, litera_spacing, renderMode, ctx_color, super_counter, pen_result_requester, surf::surf_color(0.0f, 0.0f, 0.0f, 0.0f), surf::surf_color(0.0f, 0.0f, 0.0f, 0.0f)) ;
    }

    float to = pen.x;
    
    if ( renderMode & FTGL::RENDER_UNDERLINED )
    {
        currentFont->RenderUnderline(surf::surf_point(from, pen.y)+position, to-from, renderMode);
    }

}

int FTSimpleLayout::sqc_isspace(int _wc)
{
#ifdef __ANDROID__
    static const unsigned int CapitalCyrillicR = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xd0\xa0");
    static const unsigned int ChinaComa = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x8c");

    if(_wc == CapitalCyrillicR || _wc == ChinaComa)
        return 0;
#endif
    return sqc_ftgl::iswspace(_wc);
}

bool FTSimpleLayout::allow_word_wrap(const FTUnicodeStringItr<sq::uchar>& symbol, const FTUnicodeStringItr<sq::uchar>& next_symbol)
{
    static const unsigned int chinaComma =      **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x8c");    // symbol china comma
    static const unsigned int chinaFullPoint =  **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x80\x82");    // symbol china full point (and japanesse)
    static const unsigned int japComma =        **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x80\x81");    // symbol japanesse comma
    
    static const unsigned int japKatakanaHiragana = **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xe3\x83\xbc"); // symbol japanesse ー (Katakana-Hiragana Prolonged Sound Mark)
    static const unsigned int japExclamation =      **FTUnicodeStringItr<unsigned char>((const unsigned char*)"\xef\xbc\x81"); // U+FF01    ！    \xef\xbc\x81    FULLWIDTH EXCLAMATION MARK
    
    return **symbol == japExclamation || **symbol == '!' || **symbol == japComma || **symbol == japKatakanaHiragana || **symbol == chinaComma ||
           **symbol == chinaFullPoint || sqc_isspace(**symbol) || (**symbol == '-' && !IsNumber(**next_symbol)) ||
             (IsCJK(**symbol) && (IsCJK(**next_symbol) || IsNumber(**next_symbol)) &&
              **next_symbol != chinaComma && **next_symbol != chinaFullPoint && **next_symbol != japComma);
}


