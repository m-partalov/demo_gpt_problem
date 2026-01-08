/*
 * FTGL - OpenGL font library
 *
 * Copyright (c) 2008 Daniel Remenak <dtremenak@users.sourceforge.net>
 *
 * Portions derived from ConvertUTF.c Copyright (C) 2001-2004 Unicode, Inc
 *   Unicode, Inc. hereby grants the right to freely use the information
 *   supplied in this file in the creation of products supporting the
 *   Unicode Standard, and to make copies of this file in any form
 *   for internal or external distribution as long as this notice
 *   remains attached.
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

#include "sstl/sstl_arabtype.h"
#ifndef    __FTUnicode__
#define    __FTUnicode__

/**
 * Provides a way to easily walk multibyte unicode strings in the various
 * Unicode encodings (UTF-8, UTF-16, UTF-32, UCS-2, and UCS-4).  Encodings
 * with elements larger than one byte must already be in the correct endian
 * order for the current architecture.
 */

#define MAXIMUM_UTF32_SMILE_SEQUENCE 8

static inline bool is_half_of_national_flag(unsigned int ui)
{
    return (ui >= 0x1f1e6 && ui <=0x1f1ff);
}

static inline bool allowed_colors()
{
	return true;
}

static inline bool is_emoji_number_head(unsigned int ui)
{
    switch (ui)
    {
        case 0x23 :
        case 0x2a :
        case 0x30 :
        case 0x31 :
        case 0x32 :
        case 0x33 :
        case 0x34 :
        case 0x35 :
        case 0x36 :
        case 0x37 :
        case 0x38 :
        case 0x39 :
            return true;
    }
    return false;
}

static inline bool is_subdivision_head(unsigned int ui)
{
    return ui == 0x1f3f4; //head
}

static inline bool is_subdivision_body(unsigned int ui)
{
    //see https://emojipedia.org/subdivision-flags/
    
    if(ui>=0xe0030 && ui<= 0xe0039)
    {
        return true; //body
    }
    
    if(ui>=0xe0061 && ui<= 0xe007a)
    {
        return true; //body
    }
    
    return false;
}

static inline bool is_subdivision_tail(unsigned int ui)
{
    return ui == 0xe007f; //tail
}

static inline bool arabic_glue()
{
    return true;
}

template <typename T>
class FTUnicodeStringItr
{
public:
    /**
     * Constructor.  Also reads the first character and stores it.
     *
     * @param string  The buffer to iterate.  No copy is made.
     */
    FTUnicodeStringItr(const T* string, bool flag = false)
        : prevPos(nullptr)
        , currPos(nullptr)
        , nextPos(string)
        , length(0)
        , arabic_glue(flag)
    {
        (*this)++;
    };

    /**
     * Pre-increment operator.  Reads the next unicode character and sets
     * the state appropriately.
     * Note - not protected against overruns.
     */
    FTUnicodeStringItr& operator++()
    {
        prevPos = currPos;
        currPos = nextPos;
        // unicode handling
        switch (sizeof(T))
        {
            case 1: // UTF-8
            {
                // get this character
                unsigned int ui_prev_arabic = 0;
                if (arabic_glue && prevPos)
                {
                    readUTF8(prevPos, ui_prev_arabic);
                }
                
                unsigned int ui_curr = 0;
                nextPos = readUTF8(nextPos, ui_curr);
                
                unsigned int ui_next_arabic = 0;
                if (arabic_glue && ui_curr)
                {
                    readUTF8(nextPos, ui_next_arabic);
                }
                
                length = 0;
                
                if (arabic_glue)
                {
                    ui_curr = sstl::sstl_get_presentation_form_b_of_char(ui_prev_arabic, ui_next_arabic, ui_curr);
                }
                
                if (arabic_glue && ui_curr == sstl::skip_arabic)
                {
                    //скипаем этот символ, так как он склеился
                }
                else
                {
                    codes[length++] = ui_curr;
                    bool curr_is_subdivision_head = is_subdivision_head(ui_curr);
                    bool curr_is_half_of_national_flag = is_half_of_national_flag(ui_curr);
                    bool exit = ui_curr ? false : true;
                    bool add_next = false;
                    
                    while (!exit && length<MAXIMUM_UTF32_SMILE_SEQUENCE)
                    {
                        unsigned int ui_next = 0;
                        const T* pos=readUTF8(nextPos, ui_next);
                        
                    
                        switch(ui_next)
                        {
                            case 0x1f3fb:
                            case 0x1f3fc:
                            case 0x1f3fd:
                            case 0x1f3fe:
                            case 0x1f3ff:
                                //негры азиаты и прочие цвета кожи
                                if (allowed_colors())
                                {
                                    codes[length++] = ui_next;
                                }
                                nextPos = pos;
                                break;
                                
                            case 0x200d:
                                //клей для склейки смайлов в цепочки
                                codes[length++] = ui_next;
                                nextPos = pos;
                                
                                add_next = true;
                                break;
                                
                            case 0xfe0f:
                                //рекомендательный признак использования глифа из эмодзи фонта
                                codes[length++] = ui_next;
                                nextPos = pos;
                                break;
                                
                            case 0x20e3:
                                //замыкатель цифр 0-9 и символов # * намекающий на использование глифов из эмодзи фонта
                                
                                if (length==1 && is_emoji_number_head(codes[0]))
                                {
                                    codes[length++] = 0xfe0f;
                                }
                                
                                codes[length++] = ui_next;
                                nextPos = pos;
                                
                                exit = true;
                                break;
                                
                                
                            default:
                                if (add_next)
                                {
                                    //пытаемся паравозить текущий глиф в цепочку
                                    add_next = false;
                                    
                                    if(ui_next>0)
                                    {
                                        codes[length++] = ui_next;
                                        nextPos = pos;
                                    }
                                    else
                                    {
                                        //терминируюший 0, поэтому заканчиваем строить utf32 цепочку олицетворяющую один глиф визуально, выходим из цикла
                                        exit = true;
                                    }
                                }
                                else if (curr_is_half_of_national_flag && is_half_of_national_flag(ui_next))
                                {
                                    //успешно собрали флаг из двух половинок
                                    codes[length++] = ui_next;
                                    nextPos = pos;
                                    
                                    exit = true;
                                }
                                else if (curr_is_subdivision_head && is_subdivision_body(ui_next) )
                                {
                                    codes[length++] = ui_next;
                                    nextPos = pos;
                                }
                                else if (curr_is_subdivision_head && is_subdivision_tail(ui_next) )
                                {
                                    codes[length++] = ui_next;
                                    nextPos = pos;
                                    
                                    exit = true;
                                }
                                else if (ui_curr == 0x1f441 && ui_next == 0x1f5e8)
                                {
                                    //успешно собрали глаз внутри спич бабл из двух половинок
                                    codes[length++] = ui_next;
                                    nextPos = pos;
                                    
                                    exit = true;
                                }
                                else
                                {
                                    //закончили строить utf32 цепочку олицетворяющую один глиф визуально, выходим из цикла
                                    exit = true;
                                }
                                break;
                        }
                    }
                }
            }
            break;
                
            case 2: // UTF-16
                readUTF16();
                break;
                
            case 4: // UTF-32
                // fall through
            default: // error condition really, but give it a shot anyway
                length=0;
                codes[length++] = *nextPos++;
                break;
        }
        
        
        return *this;
    }

    /**
     * Post-increment operator.  Reads the next character and sets
     * the state appropriately.
     * Note - not protected against overruns.
     */
    FTUnicodeStringItr operator++(int)
    {
        FTUnicodeStringItr temp = *this;
        ++(*this);
        return temp;
    }

    /**
     * Equality operator.  Two FTUnicodeStringItrs are considered equal
     * if they have the same current buffer and buffer position.
     */
    bool operator==(const FTUnicodeStringItr& right) const
    {
        return currPos == right.getBufferFromHere();
    }

    /**
     * Dereference operator.
     *
     * @return  The unicode codepoint of the character currently pointed
     * to by the FTUnicodeStringItr.
     */
    const unsigned int* operator*() const
    {
        return codes;
    }

    int curr_glyph_utf32_length() const
    {
        return length;
    }
    
    int curr_glyph_copy(unsigned int* target)
    {
        ::memcpy(target, codes, length*sizeof(unsigned int));
        return length;
    }
    
    /**
     * Buffer-fetching getter.  You can use this to retreive the buffer
     * starting at the currently-iterated character for functions which
     * require a Unicode string as input.
     */
    const T* getBufferFromHere() const { return currPos; }

private:
    /**
     * Helper function for reading a single UTF8 character from the string.
     * Updates internal state appropriately.
     */
    const T* readUTF8(const T* pos, unsigned int& ch);

    /**
     * Helper function for reading a single UTF16 character from the string.
     * Updates internal state appropriately.
     */
    void readUTF16();

    const T* prevPos;
    /**
     * The buffer position of the first element in the current character.
     */
    const T* currPos;

    /**
     * The character stored at the current buffer position (prefetched on
     * increment, so there's no penalty for dereferencing more than once).
     */
    
    int length;
    unsigned int codes[MAXIMUM_UTF32_SMILE_SEQUENCE];

    /**
     * The buffer position of the first element in the next character.
     */
    const T* nextPos;
    bool arabic_glue;

    // unicode magic numbers
    static const char utf8bytes[256];
    static const unsigned long offsetsFromUTF8[6];
    static const unsigned long highSurrogateStart;
    static const unsigned long highSurrogateEnd;
    static const unsigned long lowSurrogateStart;
    static const unsigned long lowSurrogateEnd;
    static const unsigned long highSurrogateShift;
    static const unsigned long lowSurrogateBase;
};

/* The first character in a UTF8 sequence indicates how many bytes
 * to read (among other things) */
template <typename T>
const char FTUnicodeStringItr<T>::utf8bytes[256] = {
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
  3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, 4,4,4,4,4,4,4,4,5,5,5,5,6,6,6,6
};

/* Magic values subtracted from a buffer value during UTF8 conversion.
 * This table contains as many values as there might be trailing bytes
 * in a UTF-8 sequence. */
template <typename T>
const unsigned long FTUnicodeStringItr<T>::offsetsFromUTF8[6] = { 0x00000000UL, 0x00003080UL, 0x000E2080UL,
  0x03C82080UL, 0xFA082080UL, 0x82082080UL };

// get a UTF8 character; leave the tracking pointer at the start of the
// next character
// not protected against invalid UTF8

template <typename T>
inline const T* FTUnicodeStringItr<T>::readUTF8(const T* pos, unsigned int& ch)
{
    ch = 0;
    unsigned int extraBytesToRead = utf8bytes[(unsigned char)(*pos)];
    // falls through
    switch (extraBytesToRead)
    {
          case 6: ch += *pos++; ch <<= 6; /* remember, illegal UTF-8 */
          case 5: ch += *pos++; ch <<= 6; /* remember, illegal UTF-8 */
          case 4: ch += *pos++; ch <<= 6;
          case 3: ch += *pos++; ch <<= 6;
          case 2: ch += *pos++; ch <<= 6;
          case 1: ch += *pos++;
    }
    ch -= offsetsFromUTF8[extraBytesToRead-1];
    
    return pos;
}

// Magic numbers for UTF-16 conversions
template <typename T>
const unsigned long FTUnicodeStringItr<T>::highSurrogateStart = 0xD800;
template <typename T>
const unsigned long FTUnicodeStringItr<T>::highSurrogateEnd = 0xDBFF;
template <typename T>
const unsigned long FTUnicodeStringItr<T>::lowSurrogateStart = 0xDC00;
template <typename T>
const unsigned long FTUnicodeStringItr<T>::lowSurrogateEnd = 0xDFFF;
template <typename T>
const unsigned long FTUnicodeStringItr<T>::highSurrogateShift = 10;
template <typename T>
const unsigned long FTUnicodeStringItr<T>::lowSurrogateBase = 0x0010000UL;

template <typename T>
inline void FTUnicodeStringItr<T>::readUTF16()
{
    unsigned int ch = *nextPos++;
    // if we have the first half of the surrogate pair
    if (ch >= highSurrogateStart && ch <= highSurrogateEnd)
    {
        unsigned int ch2 = *currPos;
        // complete the surrogate pair
        if (ch2 >= lowSurrogateStart && ch2 <= lowSurrogateEnd)
        {
            ch = (unsigned int)(((ch - highSurrogateStart) << highSurrogateShift)
                + (ch2 - lowSurrogateStart) + lowSurrogateBase);
            ++nextPos;
        }
    }
    length=0;
    codes[length++] = ch;
}

#endif
