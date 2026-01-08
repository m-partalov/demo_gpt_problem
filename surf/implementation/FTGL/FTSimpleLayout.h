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


#ifndef __FTSimpleLayout__
#define __FTSimpleLayout__

#include "surf/surf_gl.h"

#include "FTBBox.h"
#include "FTUnicode.h"

#ifdef __cplusplus


class FTTextureFont;

/**
 * FTSimpleLayout is a specialisation of FTLayout for simple text boxes.
 *
 * This class has basic support for text wrapping, left, right and centered
 * alignment, and text justification.
 *
 * @see     FTLayout
 */
class FTGL_EXPORT FTSimpleLayout 
{
    friend class FTSimpleLayout_Tests;
public:
    static bool allow_word_wrap(const FTUnicodeStringItr<sq::uchar>& symbol, const FTUnicodeStringItr<sq::uchar>& next_symbol);
    static int sqc_isspace(int _wc);
    public:
        /**
         * Initializes line spacing to 1.0, alignment to
         * ALIGN_LEFT and wrap to 100.0
         */
        FTSimpleLayout();

        /**
         * Destructor
         */
        ~FTSimpleLayout();

        /**
         * Queries the Layout for errors.
         *
         * @return  The current error code.
         */
        FT_Error Error() const;
    
        /**
         * Get the bounding box for a formatted string.
         *
         * @param string  A char string.
         * @param len  The length of the string. If < 0 then all characters
         *             will be checked until a null character is encountered
         *             (optional).
         * @param position  The pen position of the first character (optional).
         * @return  The corresponding bounding box.
         */
        FTBBox BBox(const unsigned char* string, const int& renderMode = 0, const int len = -1, const surf::surf_point& = surf::empty_point, float* pfits = NULL);

        /**
         * Render a string of characters.
         *
         * @param string    'C' style string to be output.
         * @param len  The length of the string. If < 0 then all characters
         *             will be displayed until a null character is encountered
         *             (optional).
         * @param position  The pen position of the first character (optional).
         * @param renderMode  Render mode to display (optional)
         */
        void Render(const unsigned char *string, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester = NULL, int renderMode = 0, const int len = -1, const surf::surf_point& position = surf::empty_point);

       
        /**
         * Set the font to use for rendering the text.
         *
         * @param fontInit A pointer to the new font.  The font is
         *                 referenced by this but will not be
         *                 disposed of when this is deleted.
         */
        void SetFont(FTTextureFont *fontInit);

        /**
         * @return The current font.
         */
        FTTextureFont *GetFont();

        /**
         * The maximum line length for formatting text.
         *
         * @param LineLength The new line length.
         */
        void SetLineLength(const float LineLength);

        /**
         * @return The current line length.
         */
        float GetLineLength() const;

        /**
         * The text alignment mode used to distribute
         * space within a line or rendered text.
         *
         * @param Alignment The new alignment mode.
         */
        void SetAlignment(const FTGL::TextAlignment Alignment);

        /**
         * @return The text alignment mode.
         */
        FTGL::TextAlignment GetAlignment() const;

        /**
         * Sets the line height.
         *
         * @param LineSpacing The height of each line of text expressed as
         *                    a percentage of the current fonts line height.
         */
        void SetLineSpacing(const float LineSpacing);

        /**
         * @return The line spacing.
         */
        float GetLineSpacing() const;
    
    
        void SetLiteraSpacing(const float LiteraSpacing);
        float GetLiteraSpacing() const;
    
    
        void SetAlignNumerical(bool);
    
        bool GetAlignNumerical() const;
    
        const surf::surf_point& get_pen() const;
    private:
    
        
        /**
         * Current pen or cursor position;
         */
        surf::surf_point pen;
        
        /**
         * Current error code. Zero means no error.
         */
        FT_Error err;
    
        
         
        
        /**
         * The font to use for rendering the text.  The font is
         * referenced by this but will not be disposed of when this
         * is deleted.
         */
        FTTextureFont *currentFont;
        
        /**
         * The maximum line length for formatting text.
         */
        float lineLength;
        
        /**
         * The text alignment mode used to distribute
         * space within a line or rendered text.
         */
        FTGL::TextAlignment alignment;
        
        /**
         * The height of each line of text expressed as
         * a percentage of the font's line height.
         */
        float lineSpacing;
    
        float literaSpacing;
        
        bool alignNumerical;
    
        /* Internal generic RenderSpace() implementation */
        template <typename T>
        inline void RenderSpaceI(const T* string, const int len, const surf::surf_point& position, int renderMode, const float extraSpace, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester);
    
        /* iswspace for android devices. Standart iswspace in android work not correct with some not ascii symbol*/
        static int sqc_iswspace(wint_t _wc);
    
        /**
         * Internal generic WrapText() implementation 
         * @return largest word horizontally fits ratio
         */
        template <typename T>
        float WrapTextI(const T* buf, const int len, const surf::surf_point& position, int renderMode, FTBBox *bounds, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester);
        
        /* Internal generic OutputWrapped() implementation */
        template <typename T>
        void OutputWrappedI(const T* buf, const int len, const surf::surf_point& position, int renderMode, const float lineLength, const float remainingWidth, FTBBox *bounds, const surf::surf_color& ctx_color, int& super_counter, surf::iface_pen_result_requester* pen_result_requester, int& output_wrapper_counter);
public:
        
        static inline bool IsLatin( const unsigned int symbol);
        static inline bool IsCyrilic( const unsigned int symbol);
        static inline bool IsThai( const unsigned int symbol);
    
        /* Check if input symbol is in CJK range */
        static inline bool IsCJK( const unsigned int symbol);
    
        /* Check if input symbol is in chinese range */
        static inline bool IsChinese( const unsigned int symbol );

        /* Check if input symbol is in korean range */
        static inline bool IsKorean( const unsigned int symbol );

        /* Check if input symbol is number */
        static inline bool IsNumber( const unsigned int symbol);
    
        /* Check if input symbol is emoji */
        static inline bool IsEmoji(const unsigned int* sequence, const int length);
    
        /* Check if input symbol is in arabic range */
        static inline bool IsArabic( const unsigned int symbol );
};

inline bool FTSimpleLayout::IsLatin( const unsigned int symbol)
{
    return symbol<=0x24f;
}

inline bool FTSimpleLayout::IsCyrilic( const unsigned int symbol)
{
    return symbol>=0x400 && symbol<=0x52f;
}

inline bool FTSimpleLayout::IsThai( const unsigned int symbol )
{
    return symbol>=0xe00 && symbol<=0xe7f;
}

inline bool FTSimpleLayout::IsCJK(const unsigned int symbol)
{
    if (symbol)
    {
        static const int ranges_count = 7;
        static const unsigned int cjk_ranges[ ranges_count ][ 2 ] =
        {
            //Hangul Jamo
            {0x1100 , 0x11ff},
            
            /*
             CJK Radicals Supplement
             Kangxi Radicals
             Ideographic Description Characters
             CJK Symbols and Punctuation
             Hiragana
             Katakana
             Bopomofo
             Hangul Compatibility Jamo
             Kanbun
             Bopomofo Extended
             Katakana Phonetic Extensions
             Enclosed CJK Letters and Months
             CJK Compatibility
             CJK Unified Ideographs Extension A
             Yijing Hexagram Symbols
             CJK Unified Ideographs
             */
            { 0x2e80, 0x9fff },
            
            //Hangul Syllables
            { 0xac00,  0xd7af },
            
            //	CJK Compatibility Ideographs
            { 0xf900, 0xfaff },
            
            /*
             Cjk Unified Ideographs Extension B
             Cjk Unified Ideographs Extension C
             Cjk Unified Ideographs Extension D
             Cjk Unified Ideographs Extension E
             Cjk Unified Ideographs Extension F
             */
            { 0x20000, 0x2ebef },
            
            //CJK Compatibility Ideographs Supplement
            { 0x2f800, 0x2fa1f },
            
            //CJK Unified Ideographs Extension G
            { 0x30000, 0x3134f },
        };
        
        for ( int i = 0; i < ranges_count; ++i )
        {
            if ( (symbol >= cjk_ranges[ i ][ 0 ]) && (symbol <= cjk_ranges[ i ][ 1 ]) )
            {
                return true;
            }
        }
    }
    
    return false;
}

inline bool FTSimpleLayout::IsChinese( const unsigned int symbol )
{
    if (symbol)
    {
        static const int ranges_count = 11;
        static const unsigned int chinese_ranges[ ranges_count ][ 2 ] =
        {
            { 0x4e00,  0x9fff  },   // CJK Unified Ideographs (common)
            { 0x3400,  0x4dbf  },   // CJK Unified Ideographs Extension A (rare)
            { 0x20000, 0x2a6df },   // CJK Unified Ideographs Extension B (rare, historic)
            { 0x2a700, 0x2b73f },   // CJK Unified Ideographs Extension C (rare, historic)
            { 0x2b740, 0x2b81f },   // CJK Unified Ideographs Extension D (uncommon, some in current use)
            { 0x2b820, 0x2ceaf },   // CJK Unified Ideographs Extension E (rare, historic)
            { 0x2ceb0, 0x2ebef },   // CJK Unified Ideographs Extension F (rare, historic)
            { 0x30000, 0x3134f },   // CJK Unified Ideographs Extension G (rare, historic)
            { 0xf900,  0xfaff  },   // CJK Compatibility Ideographs (duplicates, unifiable variants, corporate characters)
            { 0x2f800, 0x2fa1f },   // CJK Compatibility Ideographs Supplement (unifiable variants)
            { 0x00B7, 0x00B7 }
        };
        
        for ( auto i = 0; i < ranges_count; ++i )
        {
            if ( symbol >= chinese_ranges[ i ][ 0 ] && symbol <= chinese_ranges[ i ][ 1 ] )
            {
                return true;
            }
        }
    }

    return false;
}

inline bool FTSimpleLayout::IsKorean( const unsigned int symbol )
{
    if (symbol)
    {
        static const int ranges_count = 20;
        static const unsigned int korean_ranges[ ranges_count ][ 2 ] =
        {
            //Hangul Symbols Ranges
            { 0x1100, 0x11FF },
            { 0x3001, 0x3003 },
            { 0x3008, 0x3011 },
            { 0x3013, 0x301F },
            { 0x302E, 0x3030 },
            { 0x3037, 0x3037 },
            { 0x30FB, 0x30FB },
            { 0x3130, 0x318F },
            { 0x3200, 0x321E },
            { 0x3260, 0x327E },
            { 0xA960, 0xA97F },
            { 0xAC00, 0xD7AF },
            { 0xD7B0, 0xD7FF },
            { 0xFE45, 0xFE46 },
            { 0xFF61, 0xFF65 },
            { 0xFFA0, 0xFFBE },
            { 0xFFC2, 0xFFC7 },
            { 0xFFCA, 0xFFCF },
            { 0xFFD2, 0xFFD7 },
            { 0xFFDA, 0xFFDC }
        };
        
        for ( auto i = 0; i < ranges_count; ++i )
        {
            if ( symbol >= korean_ranges[ i ][ 0 ] && symbol <= korean_ranges[ i ][ 1 ] )
            {
                return true;
            }
        }
    }

    return false;
}

inline bool FTSimpleLayout::IsNumber( const unsigned int symbol )
{
    return ( symbol >= '0' && symbol <= '9' );
}

inline bool FTSimpleLayout::IsEmoji(const unsigned int* sequence, const int length)
{
    if (length>0)
    {
        static const int ranges_count = 6;
        static const unsigned int  emoji_ranges[ ranges_count ][ 2 ] =
        {
            { 0x2194,     0x2199 },
            { 0x231A,     0x23FA },
            { 0x25AA,     0x27BF },
            { 0x2B05,     0x2B55 },
            { 0x1F000,   0x1F6F8 },
            { 0x1F910,   0x1F9E6 },
        };
        
        for ( int i = 0; i < ranges_count; ++i )
        {
            if ( (*sequence >= emoji_ranges[ i ][ 0 ]) && (*sequence <= emoji_ranges[ i ][ 1 ]) )
            {
                return true;
            }
        }
        
        switch(*sequence)
        {
            case 0x00A9:
            case 0x00AE:
            case 0x203C:
            case 0x2049:
            case 0x2122:
            case 0x2139:
            case 0x21A9:
            case 0x21AA:
            case 0x24C2:
            case 0x2934:
            case 0x2935:
            case 0x3030:
            case 0x303D:
            case 0x3297:
            case 0x3299:
                return true;
        }
    
    }
    return length>1;
}

inline bool FTSimpleLayout::IsArabic( const unsigned int symbol )
{
    if (symbol)
    {
        static const int ranges_count = 7;
        static const unsigned int chinese_ranges[ ranges_count ][ 2 ] =
        {
            { 0x0600,  0x06FF  },   // Arabic (0600–06FF, 256 characters)
            { 0x0750,  0x077F  },   // Arabic Supplement (0750–077F, 48 characters)
            { 0x08A0,  0x08FF  },   // Arabic Extended-A (08A0–08FF, 96 characters)
            { 0x0870,  0x089F  },   // Arabic Extended-B (0870–089F, 42 characters)
            { 0x10EC0, 0x10EFF },   // Arabic Extended-C (10EC0-10EFF, 7 characters)
            { 0xFB50,  0xFDFF  },   // Arabic Presentation Forms-A (FB50–FDFF, 631 characters)
            { 0xFE70,  0xFEFF  },    // Arabic Presentation Forms-B (FE70–FEFF, 141 characters)
            
        };
        
        for ( auto i = 0; i < ranges_count; ++i )
        {
            if ( symbol >= chinese_ranges[ i ][ 0 ] && symbol <= chinese_ranges[ i ][ 1 ] )
            {
                return true;
            }
        }
    }

    return false;
}

#endif //__cplusplus


#endif  /* __FTSimpleLayout__ */

