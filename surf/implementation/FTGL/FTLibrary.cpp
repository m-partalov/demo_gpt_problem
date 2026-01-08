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


#include "FTLibrary.h"
#include "sstl/sstl_defs.h"

#include FT_MODULE_H

static FTLibrary ftlib;

const FTLibrary&  FTLibrary::Instance()
{
    return ftlib;
}


FTLibrary::~FTLibrary()
{
    if(library != 0)
    {
        FT_Done_Library(*library);
        delete library;
        library= 0;
    }

}


FTLibrary::FTLibrary()
:   library(0),
    err(0)
{
    Initialise();
}
static void* g_Alloc_Func( FT_Memory  memory, long       size ) {
    return sstl_malloc(size);
}
static void g_Free_Func( FT_Memory  memory,
                        void*      block ) {
    sstl_free(block);
}
static void* g_Realloc_Func( FT_Memory  memory,
                            long       cur_size,
                            long       new_size,
                            void*      block ) {
    return sstl_realloc(block,new_size);
}
static  FT_MemoryRec_ g_alloc = { 0, &g_Alloc_Func, &g_Free_Func, &g_Realloc_Func };

long GetFTLibraryMemUsage() {
    return 0;
}

bool FTLibrary::Initialise()
{
    if(library != 0)
        return true;

    library = new FT_Library;
    err = FT_New_Library(&g_alloc,library);
    if(err)
    {
        delete library;
        library = 0;
        return false;
    }
    FT_Add_Default_Modules(*library);

    return true;
}
