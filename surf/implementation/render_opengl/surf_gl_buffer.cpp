//
//  surf_gl_buffer.cpp
//  TestUnitApp
//
//  Created by Stanislav Demyanovich on 22.12.15.
//
//

#include "surf_gl_buffer.h"

#ifdef USE_OPENGL_RENDER

NAMESPACE_SURF_GL

void surf_gl_vbuffer::bind()
{
    gl.setVBuffer(buffer);
}
void surf_gl_vbuffer::destroy()
{
    gl.deleteVBuffer(buffer);
}


void surf_gl_ibuffer::bind()
{
    gl.setIBuffer(buffer);
}
void surf_gl_ibuffer::destroy()
{
    gl.deleteIBuffer(buffer);
}


END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/

