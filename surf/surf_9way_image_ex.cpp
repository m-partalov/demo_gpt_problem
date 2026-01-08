/*
 *  surf_9way_image_ex.cpp
 *  aCountry
 *
 *  Created by Василий on 17.08.11.
 *  Copyright 2011 Social Quantum. All rights reserved.
 *
 */

#include "surf_9way_image_ex.h"

void surf_9way_image_ex::draw( surf_context_ptr ctx, surf_rect const &rect )
{
    if( !image_corners ) {
        return;
    }
    
    surf::surf_nsize    size = image_corners->get_size();
    surf::surf_rect rect_to;
    
    // bottom-left
    image_corners->draw( ctx, 
                        surf::surf_rect( rect.x, rect.y, offset_left, offset_bottom), 
                        surf::surf_rect( 0, size.cy - offset_bottom, offset_left, offset_bottom ), 
                        surf::tile_flag_none );
    
    // bottom-right
    image_corners->draw( ctx, 
                        surf::surf_rect( rect.x + rect.cx - offset_right, rect.y, offset_right, offset_bottom), 
                        surf::surf_rect( size.cx-offset_right, size.cy - offset_bottom, offset_right, offset_bottom ),
                        surf::tile_flag_none );
    // top-left
    image_corners->draw( ctx, 
                        surf::surf_rect( rect.x, rect.y + rect.cy - offset_top, offset_left, offset_top), 
                        surf::surf_rect( 0, 0, offset_left, offset_top ),
                        surf::tile_flag_none );
    // top-right
    image_corners->draw( ctx, 
                        surf::surf_rect( rect.x + rect.cx - offset_right, rect.y + rect.cy - offset_top, offset_right, offset_top), 
                        surf::surf_rect( size.cx - offset_right, 0, offset_left, offset_top ),
                        surf::tile_flag_none );
    
    // left
    if( image_left )image_left->draw( ctx, 
                                     surf::surf_rect( rect.x, rect.y+offset_bottom, offset_left, rect.cy - offset_top - offset_bottom ), 
                                     surf::surf_rect( surf_npoint(), image_left->get_size() ),
                                     tile_flag );
    // right
    if( image_right )image_right->draw( ctx, 
                                       surf::surf_rect( rect.x+rect.cx -offset_right, rect.y+offset_bottom, offset_right, rect.cy - offset_top - offset_bottom ), 
                                       surf::surf_rect( surf_npoint(), image_right->get_size() ),
                                       tile_flag );
    // top
    if( image_top )image_top->draw( ctx, 
                                   surf::surf_rect( rect.x+offset_left, rect.y+rect.cy-offset_top, rect.cx - offset_left - offset_right, offset_top ), 
                                   surf::surf_rect( surf_npoint(), image_top->get_size() ),
                                   tile_flag );
    // bottom
    if( image_bottom ) image_bottom->draw( ctx, 
                                          surf::surf_rect( rect.x+offset_left, rect.y, rect.cx - offset_left - offset_right, offset_bottom ), 
                                          surf::surf_rect( surf_npoint(), image_bottom->get_size() ),
                                          tile_flag );
    
    // center
    if( image_center ) image_center->draw( ctx, 
                                          surf::surf_rect( rect.x+offset_left, rect.y+offset_bottom, rect.cx - offset_left - offset_right, rect.cy - offset_bottom - offset_top ), 
                                          surf::surf_rect( surf_npoint(), image_center->get_size() ),
                                          tile_flag );

}
