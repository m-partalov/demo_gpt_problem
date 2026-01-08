//
//  surf_metal_buffer.cpp
//  West3D
//
//  Created by Andrey Naboka on 07/09/15.
//
//

#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#include "surf_metal_buffer.h"
#include "metal_hardware.h"
#include <surf/surf_buffer.h>
#include <surf/surf_gl.h>


NAMESPACE_SURF_METAL


void surf_metal_vbuffer::set_debug_name(const char* name) {
    if (buffer) {
        buffer.label = [NSString stringWithUTF8String:name];
    }
}
surf_metal_vbuffer::~surf_metal_vbuffer() {
    [buffer release];
}

void surf_metal_ibuffer::set_debug_name(const char* name) {
    if (buffer) {
        buffer.label = [NSString stringWithUTF8String:name];
    }
}
surf_metal_ibuffer::~surf_metal_ibuffer() {
    [buffer release];
}

void surf_metal_ubuffer::set_debug_name(const char* name) {
    if (buffer) {
        buffer.label = [NSString stringWithUTF8String:name];
    }
}
surf_metal_ubuffer::~surf_metal_ubuffer() {
    [buffer release];
}

void* surf_metal_ubuffer::lock(bool) {
    if (!buffer)
        return 0;
    return buffer.contents;
}
void surf_metal_ubuffer::unlock() {
    
}

END_NAMESPACE_SURF_METAL

#endif
