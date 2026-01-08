#ifndef SURF_CONFIG_H_INCLUDED
#define SURF_CONFIG_H_INCLUDED

#include "../surf_defs.h"

#ifndef SQC_OBJECT_DISABLE_DRAWING

    #ifdef USE_DIRECTX_RENDER
        #define NAMESPACE_SURF_DX namespace surf { namespace dx {
        #define END_NAMESPACE_SURF_DX }}
    #else

        #if defined(SQC_METAL_SDK)
            #define USE_METAL_RENDER
            #define NAMESPACE_SURF_METAL namespace surf { namespace metal {
            #define END_NAMESPACE_SURF_METAL }}
        #endif

        #if defined(SQC_OPENGL_SDK)
            #define USE_OPENGL_RENDER
            #define NAMESPACE_SURF_GL namespace surf { namespace opengl {
            #define END_NAMESPACE_SURF_GL }}
        #endif

    #endif

#endif

#endif /*SURF_CONFIG_H_INCLUDED*/
