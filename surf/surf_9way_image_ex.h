/*
 *  surf_9way_image_ex.h
 *  aCountry
 *
 *  Created by Василий on 17.08.11.
 *  Copyright 2011 Social Quantum. All rights reserved.
 *
 */

#ifndef SURF_9WAY_IMAGE_EX_H_INCLUDED
#define SURF_9WAY_IMAGE_EX_H_INCLUDED

#include "surf_defs.h"
#include "surf_gl.h"
#include "surf_9way_image.h"

NAMESPACE_SURF

class surf_9way_image_ex {
public:
    virtual void draw( surf_context_ptr ctx, surf_rect const &rect );
};

typedef sstl::shared_ptr<surf_9way_image_ex>   surf_9way_image_ex_ptr;

END_NAMESPACE_SURF


#endif
