#include "surf_double_buffer.h"
#include "surf/surf_shader.h"
#include "sstl/sstl_defs.h"

NAMESPACE_SURF

surf_double_buffer::surf_double_buffer(float width, float height, float scale)
    :m_initialized(false)
    ,m_current_target(0)
    ,m_previous_target(0)
    ,m_width(width)
    ,m_height(height)
    ,m_scale(scale)
    ,m_num_passes(0)
    ,m_two_targets(false)
{
}

bool surf_double_buffer::initialize(surf_context_ptr ctx, bool depth, bool stencil, bool reduce_bpp) {
    float target_width = roundf(m_width * m_scale);
    float target_height = roundf(m_height * m_scale);
    
    surf::surf_rendertarget_mode targetMode = surf::surf_rendertarget_mode_image;
    targetMode = static_cast<surf::surf_rendertarget_mode>(targetMode | (depth ? surf::surf_rendertarget_enable_depth_buffer : 0));
    targetMode = static_cast<surf::surf_rendertarget_mode>(targetMode | (stencil ? surf::surf_rendertarget_enable_stencil_buffer : 0));


    m_render_target[0] = ctx->server().create_target(target_width, target_height,
                                                  (reduce_bpp ? surf::surf_pixel_format_rgb565 : surf::surf_pixel_format_rgb8), targetMode);
    if (!m_render_target[0]) {
        return false;
    }
    m_render_target[1] = ctx->server().create_target(target_width, target_height, (reduce_bpp ? surf::surf_pixel_format_rgb565 : surf::surf_pixel_format_rgb8), targetMode);
    if (!m_render_target[1]) {
        return false;
    }
    m_targets_images[0] = m_render_target[0]->get_image();
    m_targets_images[1] = m_render_target[1]->get_image();
    

    if (!m_two_targets) {
        m_render_target[1].reset();
    }


    if (m_targets_images[0] && m_targets_images[1])
        m_initialized = true;
    else {
        m_render_target[0].reset();
        m_render_target[1].reset();
        m_targets_images[0].reset();
        m_targets_images[1].reset();
        m_initialized = false;
    }
    
    return m_initialized;
}

void surf_double_buffer::bind(surf_context_ptr ctx, bool need_swap, bool no_clear) {
    if (!m_initialized)
        return;
    if (need_swap) {
        m_previous_target = m_current_target;
        m_current_target = (m_current_target + 1) % 2;
    }
    size_t target = m_current_target;
    if (m_two_targets) {
        m_render_target[target]->bind(ctx);
    } else {
        m_render_target[0]->bind(ctx);
        m_render_target[0]->discard(true,false);
        m_render_target[0]->set_image(m_targets_images[m_current_target]);
        target = 0;
    }
    if (need_swap && !no_clear)
        m_render_target[target]->clear(surf::surf_color(0.0f, 0.0f, 0.0f, 1.0f), true);
}

void surf_double_buffer::unbind(surf_context_ptr ctx) {
    size_t target = m_current_target;
    if (m_two_targets) {
    } else {
        target = 0;
    }
    m_render_target[target]->discard(false, true);
    m_render_target[target]->unbind(ctx);
    ++m_num_passes;
    if (m_num_passes>16) {
        m_num_passes = 16;
    } else if (m_num_passes==1) {
        surf::surf_transform tr = ctx->get_transform();
        bind(ctx);
        ctx->set_transform(surf::surf_transform());
        render_previous_target(ctx,get_rect(),surf::surf_rect(0,0,m_width * m_scale,m_height*m_scale),0);
        unbind(ctx);
        ctx->set_transform(tr);
    }
}

#if 0
void surf_double_buffer::render_current_target(surf_context_ptr ctx) {
    surf_rect rect_from;
    //surf_nsize size = m_targets_images[m_current_target]->get_size();
    rect_from.x = rect_from.y = 0;
    //rect_from.cx = size.cx;
    //rect_from.cy = size.cy;
    rect_from.cx = m_width  * m_scale;
    rect_from.cy = m_height * m_scale;
    surf_rect rect_to = rect_from;
    rect_to.cx = m_width;
    rect_to.cy = m_height;

    if (!m_enable_antialiasing) {
        m_targets_images[m_current_target]->draw(ctx, rect_to, rect_from, surf::draw_image_from_target | surf::draw_ignoring_blend);
    } else {
        surf_shader_program_ptr old_shader = ctx->get_shader();
        ctx->set_shader(m_shader);
        
        surf_nsize size = m_targets_images[m_current_target]->get_raw_size();
        surf_vector2 uTexStep;
        uTexStep.x = 1.0f / (float)size.cx;
        uTexStep.y = 1.0f / (float)size.cy;
        m_shader->set_uniform("uTexStep", uTexStep);
        
        m_targets_images[m_current_target]->draw(ctx, rect_to, rect_from, surf::draw_image_from_target | surf::draw_ignoring_blend);
        ctx->set_shader(old_shader);
    }
}
#endif

void surf_double_buffer::render_previous_target(surf_context_ptr ctx) {
    if (m_num_passes<1) {
        return;
    }
    surf_rect rect_from;
    //surf_nsize size = m_targets_images[m_current_target]->get_size();
    rect_from.x = rect_from.y = 0;
    //rect_from.cx = size.cx;
    //rect_from.cy = size.cy;
    rect_from.cx = ceil(m_width * m_scale);
    rect_from.cy = ceil(m_height * m_scale);
    surf_rect rect_to = rect_from;
    rect_from.y = m_targets_images[m_current_target]->get_size().cy - rect_from.cy;
    rect_to.cx = m_width;
    rect_to.cy = m_height;
    m_targets_images[m_previous_target]->draw(ctx, rect_to, rect_from, surf::draw_ignoring_blend);
}

void surf_double_buffer::render_previous_target(surf_context_ptr ctx, const surf::surf_rect& rect_to, surf_draw_image_flags flags) {
    render_previous_target(ctx,rect_to,get_src_rect(),flags);
}

void surf_double_buffer::render_previous_target(surf_context_ptr ctx, const surf::surf_rect& rect_to,const surf::surf_rect& rect_from, surf_draw_image_flags flags) {
//    if (m_num_passes<1) {
//        return;
//    }
    m_targets_images[m_previous_target]->draw(ctx, rect_to, rect_from, flags);
}

const surf::surf_image_ptr&  surf_double_buffer::previous_image()
{
    return m_targets_images[m_previous_target];
}

surf_rect surf_double_buffer::get_rect() const
{
    surf_rect res;
    res.cx = ceil(m_width * m_scale);
    res.cy = ceil(m_height * m_scale);
    res.y = real_size().cy - res.cy;
    return res;
}

surf_rect surf_double_buffer::get_src_rect() const
{
    surf_rect res;
    res.cx = ceil(m_width * m_scale);
    res.cy = ceil(m_height * m_scale);
    res.y = real_size().cy - res.cy;
    return res;
}

surf_nsize surf_double_buffer::real_size() const
{
    return m_render_target[0] ? m_render_target[0]->get_size() : surf_nsize();
}

const surf_rendertarget_ptr &surf_double_buffer::get_target() const {
    return m_render_target[m_two_targets ? m_current_target : 0];
}

/// move to user-space
//surf_shader_program_ptr surf_double_buffer::setup_fxaa_shader()
//{
//    surf::surf_vshader_ptr vshader( new surf::surf_vshader() );
//    surf::surf_fshader_ptr fshader( new surf::surf_fshader() );



//    if (!vshader->set_source(/* simple vertex shader, just convert position and bypass vertex attributes to uniforms */
//                             "attribute vec3 vPosition; \n"
//                             "attribute vec2 tPosition; \n"
//                             "attribute vec4 vColor;\n"
//                             "varying vec2 tCoords;\n"
//                             "varying vec4 color;\n"
//                             "uniform mat4 vpMatrix;\n"
//                             "void main()\n"
//                             "{\n"
//                             "   gl_Position = vpMatrix*vec4(vPosition,1.0);\n"
//                             "   tCoords = tPosition;\n"
//                             "   color = vColor;\n"
//                             "}\n")) {
//        //sqc_assert(false);
//        return surf_shader_program_ptr();
//    }

//    if (!fshader->set_source(
//#ifndef USE_DESKTOP_OPENGL
//                             "precision mediump float;\n"
//#endif
//                             "#define FXAA_PRESET 3\n"
//                             "#define FxaaToFloat3(a) vec3((a), (a), (a))\n"
//                             "\n"
//                             "#ifndef FXAA_PRESET\n"
//                             "    #define FXAA_PRESET 3\n"
//                             "#endif\n"
//                             "#if (FXAA_PRESET == 0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD      (1.0/4.0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD_MIN  (1.0/12.0)\n"
//                             "    #define FXAA_SEARCH_STEPS        2\n"
//                             "    #define FXAA_SEARCH_THRESHOLD    (1.0/4.0)\n"
//                             "    #define FXAA_SUBPIX              1\n"
//                             "    #define FXAA_SUBPIX_FASTER       1\n"
//                             "    #define FXAA_SUBPIX_CAP          (2.0/3.0)\n"
//                             "    #define FXAA_SUBPIX_TRIM         (1.0/4.0)\n"
//                             "#endif\n"
//                             "#if (FXAA_PRESET == 1)\n"
//                             "    #define FXAA_EDGE_THRESHOLD      (1.0/8.0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD_MIN  (1.0/16.0)\n"
//                             "    #define FXAA_SEARCH_STEPS        4\n"
//                             "    #define FXAA_SEARCH_THRESHOLD    (1.0/4.0)\n"
//                             "    #define FXAA_SUBPIX              1\n"
//                             "    #define FXAA_SUBPIX_FASTER       0\n"
//                             "    #define FXAA_SUBPIX_CAP          (3.0/4.0)\n"
//                             "    #define FXAA_SUBPIX_TRIM         (1.0/4.0)\n"
//                             "#endif\n"
//                             "#if (FXAA_PRESET == 2)\n"
//                             "    #define FXAA_EDGE_THRESHOLD      (1.0/8.0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD_MIN  (1.0/24.0)\n"
//                             "    #define FXAA_SEARCH_STEPS        8\n"
//                             "    #define FXAA_SEARCH_THRESHOLD    (1.0/4.0)\n"
//                             "    #define FXAA_SUBPIX              1\n"
//                             "    #define FXAA_SUBPIX_FASTER       0\n"
//                             "    #define FXAA_SUBPIX_CAP          (3.0/4.0)\n"
//                             "    #define FXAA_SUBPIX_TRIM         (1.0/4.0)\n"
//                             "#endif\n"
//                             "#if (FXAA_PRESET == 3)\n"
//                             "    #define FXAA_EDGE_THRESHOLD      (1.0/8.0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD_MIN  (1.0/24.0)\n"
//                             "    #define FXAA_SEARCH_STEPS        16\n"
//                             "    #define FXAA_SEARCH_THRESHOLD    (1.0/4.0)\n"
//                             "    #define FXAA_SUBPIX              1\n"
//                             "    #define FXAA_SUBPIX_FASTER       0\n"
//                             "    #define FXAA_SUBPIX_CAP          (3.0/4.0)\n"
//                             "    #define FXAA_SUBPIX_TRIM         (1.0/4.0)\n"
//                             "#endif\n"
//                             "#if (FXAA_PRESET == 4)\n"
//                             "    #define FXAA_EDGE_THRESHOLD      (1.0/8.0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD_MIN  (1.0/24.0)\n"
//                             "    #define FXAA_SEARCH_STEPS        24\n"
//                             "    #define FXAA_SEARCH_THRESHOLD    (1.0/4.0)\n"
//                             "    #define FXAA_SUBPIX              1\n"
//                             "    #define FXAA_SUBPIX_FASTER       0\n"
//                             "    #define FXAA_SUBPIX_CAP          (3.0/4.0)\n"
//                             "    #define FXAA_SUBPIX_TRIM         (1.0/4.0)\n"
//                             "#endif\n"
//                             "#if (FXAA_PRESET == 5)\n"
//                             "    #define FXAA_EDGE_THRESHOLD      (1.0/8.0)\n"
//                             "    #define FXAA_EDGE_THRESHOLD_MIN  (1.0/24.0)\n"
//                             "    #define FXAA_SEARCH_STEPS        32\n"
//                             "    #define FXAA_SEARCH_THRESHOLD    (1.0/4.0)\n"
//                             "    #define FXAA_SUBPIX              1\n"
//                             "    #define FXAA_SUBPIX_FASTER       0\n"
//                             "    #define FXAA_SUBPIX_CAP          (3.0/4.0)\n"
//                             "    #define FXAA_SUBPIX_TRIM         (1.0/4.0)\n"
//                             "#endif\n"
//                             "#define FXAA_SUBPIX_TRIM_SCALE (1.0/(1.0 - FXAA_SUBPIX_TRIM))\n"
//                             "\n"
//                             "vec3 FxaaLerp3(vec3 a, vec3 b, float amountOfA) {\n"
//                             "    return (FxaaToFloat3(-amountOfA) * b) + \n"
//                             "        ((a * FxaaToFloat3(amountOfA)) + b); } \n"
//                             "// Support any extra filtering before returning color.\n"
//                             "vec3 FxaaFilterReturn(vec3 rgb) {\n"
//                             "    return rgb;\n"
//                             "}\n"
//                             " \n"
//                             "vec2 FxaaVertexShader(\n"
//                             "// Both x and y range {-1.0 to 1.0 across screen}.\n"
//                             "vec2 inPos) {\n"
//                             "    vec2 pos;\n"
//                             "    pos.xy = (inPos.xy * vec2(0.5, 0.5)) + vec2(0.5, 0.5);\n"
//                             "    return pos; }  \n"
//                             " \n"
//                             "vec3 FxaaPixelShader(\n"
//                             "// Output of FxaaVertexShader interpolated across screen.\n"
//                             "//  xy -> actual texture position {0.0 to 1.0}\n"
//                             "vec2 pos,\n"
//                             "// Input texture.\n"
//                             "sampler2D tex,\n"
//                             "// {1.0/frameWidth, 1.0/frameHeight}\n"
//                             "vec2 rcpFrame) {\n"
//                             "    \n"
//                             "    vec3 rgbN = texture2D(tex, pos.xy + vec2(0.0, -rcpFrame.y)).rgb;\n"
//                             "    vec3 rgbW = texture2D(tex, pos.xy + vec2(-rcpFrame.x, 0.0)).rgb;\n"
//                             "    vec3 rgbM = texture2D(tex, pos.xy).rgb;\n"
//                             "    vec3 rgbE = texture2D(tex, pos.xy + vec2(rcpFrame.x, 0.0)).rgb;\n"
//                             "    vec3 rgbS = texture2D(tex, pos.xy + vec2(0.0, rcpFrame.y)).rgb;\n"
//                             "    float lumaN = rgbN.g * (0.587/0.299) + rgbN.r;\n"
//                             "    float lumaW = rgbW.g * (0.587/0.299) + rgbW.r;\n"
//                             "    float lumaM = rgbM.g * (0.587/0.299) + rgbM.r;\n"
//                             "    float lumaE = rgbE.g * (0.587/0.299) + rgbE.r;\n"
//                             "    float lumaS = rgbS.g * (0.587/0.299) + rgbS.r;\n"
//                             "    float rangeMin = min(lumaM, min(min(lumaN, lumaW), min(lumaS, lumaE)));\n"
//                             "    float rangeMax = max(lumaM, max(max(lumaN, lumaW), max(lumaS, lumaE)));\n"
//                             "    float range = rangeMax - rangeMin;\n"
//                             "    if(range < max(FXAA_EDGE_THRESHOLD_MIN, rangeMax * FXAA_EDGE_THRESHOLD)) {\n"
//                             "        return FxaaFilterReturn(rgbM); }\n"
//                             "    #if FXAA_SUBPIX > 0\n"
//                             "        #if FXAA_SUBPIX_FASTER\n"
//                             "            vec3 rgbL = (rgbN + rgbW + rgbE + rgbS + rgbM) * \n"
//                             "                FxaaToFloat3(1.0/5.0);\n"
//                             "        #else\n"
//                             "            vec3 rgbL = rgbN + rgbW + rgbM + rgbE + rgbS;\n"
//                             "        #endif\n"
//                             "    #endif        \n"
//                             "    \n"
//                             "    #if FXAA_SUBPIX != 0\n"
//                             "        float lumaL = (lumaN + lumaW + lumaE + lumaS) * 0.25;\n"
//                             "        float rangeL = abs(lumaL - lumaM);\n"
//                             "    #endif        \n"
//                             "    #if FXAA_SUBPIX == 1\n"
//                             "        float blendL = max(0.0, \n"
//                             "            (rangeL / range) - FXAA_SUBPIX_TRIM) * FXAA_SUBPIX_TRIM_SCALE; \n"
//                             "        blendL = min(FXAA_SUBPIX_CAP, blendL);\n"
//                             "    #endif\n"
//                             "    #if FXAA_SUBPIX == 2\n"
//                             "        float blendL = rangeL / range; \n"
//                             "    #endif\n"
//                             "    \n"
//                             "    vec3 rgbNW = texture2D(tex, pos.xy - rcpFrame).rgb; //FxaaTexOff(tex, pos.xy, ivec2(-1,-1), rcpFrame).xyz;\n"
//                             "    vec3 rgbNE = texture2D(tex, pos.xy + vec2(rcpFrame.x, -rcpFrame.y)).rgb; //FxaaTexOff(tex, pos.xy, ivec2( 1,-1), rcpFrame).xyz;\n"
//                             "    vec3 rgbSW = texture2D(tex, pos.xy + vec2(-rcpFrame.x, rcpFrame.y)).rgb; //FxaaTexOff(tex, pos.xy, ivec2(-1, 1), rcpFrame).xyz;\n"
//                             "    vec3 rgbSE = texture2D(tex, pos.xy + rcpFrame).rgb; //FxaaTexOff(tex, pos.xy, ivec2( 1, 1), rcpFrame).xyz;\n"
//                             "    #if (FXAA_SUBPIX_FASTER == 0) && (FXAA_SUBPIX > 0)\n"
//                             "        rgbL += (rgbNW + rgbNE + rgbSW + rgbSE);\n"
//                             "        rgbL *= FxaaToFloat3(1.0/9.0);\n"
//                             "    #endif\n"
//                             "    float lumaNW = rgbNW.g * (0.587/0.299) + rgbNW.r; //FxaaLuma(rgbNW);\n"
//                             "    float lumaNE = rgbNE.g * (0.587/0.299) + rgbNE.r; //FxaaLuma(rgbNE);\n"
//                             "    float lumaSW = rgbSW.g * (0.587/0.299) + rgbSW.r; //FxaaLuma(rgbSW);\n"
//                             "    float lumaSE = rgbSE.g * (0.587/0.299) + rgbSE.r; //FxaaLuma(rgbSE);\n"
//                             "    float edgeVert = \n"
//                             "        abs((0.25 * lumaNW) + (-0.5 * lumaN) + (0.25 * lumaNE)) +\n"
//                             "        abs((0.50 * lumaW ) + (-1.0 * lumaM) + (0.50 * lumaE )) +\n"
//                             "        abs((0.25 * lumaSW) + (-0.5 * lumaS) + (0.25 * lumaSE));\n"
//                             "    float edgeHorz = \n"
//                             "        abs((0.25 * lumaNW) + (-0.5 * lumaW) + (0.25 * lumaSW)) +\n"
//                             "        abs((0.50 * lumaN ) + (-1.0 * lumaM) + (0.50 * lumaS )) +\n"
//                             "        abs((0.25 * lumaNE) + (-0.5 * lumaE) + (0.25 * lumaSE));\n"
//                             "    bool horzSpan = edgeHorz >= edgeVert;\n"
//                             "    float lengthSign = horzSpan ? -rcpFrame.y : -rcpFrame.x;\n"
//                             "    if(!horzSpan) lumaN = lumaW;\n"
//                             "    if(!horzSpan) lumaS = lumaE;\n"
//                             "    float gradientN = abs(lumaN - lumaM);\n"
//                             "    float gradientS = abs(lumaS - lumaM);\n"
//                             "    lumaN = (lumaN + lumaM) * 0.5;\n"
//                             "    lumaS = (lumaS + lumaM) * 0.5;\n"
//                             "    \n"
//                             "    bool pairN = gradientN >= gradientS;\n"
//                             "    if(!pairN) lumaN = lumaS;\n"
//                             "    if(!pairN) gradientN = gradientS;\n"
//                             "    if(!pairN) lengthSign *= -1.0;\n"
//                             "    vec2 posN;\n"
//                             "    posN.x = pos.x + (horzSpan ? 0.0 : lengthSign * 0.5);\n"
//                             "    posN.y = pos.y + (horzSpan ? lengthSign * 0.5 : 0.0);\n"
//                             "    \n"
//                             "    gradientN *= FXAA_SEARCH_THRESHOLD;\n"
//                             "    \n"
//                             "    vec2 posP = posN;\n"
//                             "    vec2 offNP = horzSpan ? \n"
//                             "        vec2(rcpFrame.x, 0.0) :\n"
//                             "        vec2(0.0, rcpFrame.y); \n"
//                             "    float lumaEndN = lumaN;\n"
//                             "    float lumaEndP = lumaN;\n"
//                             "    bool doneN = false;\n"
//                             "    bool doneP = false;\n"
//                             "    posN += offNP * vec2(-1.0, -1.0);\n"
//                             "    posP += offNP * vec2( 1.0,  1.0);\n"
//                             "    for(int i = 0; i < FXAA_SEARCH_STEPS; i++) {\n"
//                             "            if(!doneN) { \n"
//                             "                vec3 buf = texture2D(tex, posN.xy).rgb;\n"
//                             "                lumaEndN = buf.g * (0.587 / 0.299) + buf.r;\n"
//                             "            }\n"
//                             "            if(!doneP) { \n"
//                             "                vec3 buf = texture2D(tex, posP.xy).rgb;\n"
//                             "                lumaEndP = buf.g * (0.587 / 0.299) + buf.r;\n"
//                             "            }\n"
//                             "        doneN = doneN || (abs(lumaEndN - lumaN) >= gradientN);\n"
//                             "        doneP = doneP || (abs(lumaEndP - lumaN) >= gradientN);\n"
//                             "        if(doneN && doneP) break;\n"
//                             "        if(!doneN) posN -= offNP;\n"
//                             "        if(!doneP) posP += offNP; }\n"
//                             "    \n"
//                             "    float dstN = horzSpan ? pos.x - posN.x : pos.y - posN.y;\n"
//                             "    float dstP = horzSpan ? posP.x - pos.x : posP.y - pos.y;\n"
//                             "    bool directionN = dstN < dstP;\n"
//                             "    lumaEndN = directionN ? lumaEndN : lumaEndP;\n"
//                             "    \n"
//                             "    if(((lumaM - lumaN) < 0.0) == ((lumaEndN - lumaN) < 0.0)) \n"
//                             "        lengthSign = 0.0;\n"
//                             " \n"
//                             "    float spanLength = (dstP + dstN);\n"
//                             "    dstN = directionN ? dstN : dstP;\n"
//                             "    float subPixelOffset = (0.5 + (dstN * (-1.0/spanLength))) * lengthSign;\n"
//                             "    vec3 rgbF = texture2D(tex, vec2(\n"
//                             "        pos.x + (horzSpan ? 0.0 : subPixelOffset),\n"
//                             "        pos.y + (horzSpan ? subPixelOffset : 0.0))).xyz;\n"
//                             "    #if FXAA_SUBPIX == 0\n"
//                             "        return FxaaFilterReturn(rgbF); \n"
//                             "    #else        \n"
//                             "        return FxaaFilterReturn(FxaaLerp3(rgbL, rgbF, blendL)); \n"
//                             "    #endif\n"
//                             "}\n"
//                             "\n"
//                             "/*\n"
//                             "\n"
//                             "cbuffer cbFxaa : register(b1) { \n"
//                             "	vec4 rcpFrame : packoffset(c0); };\n"
//                             "\n"
//                             "struct FxaaVS_Output {  \n"
//                             "	vec4 Pos : SV_POSITION;              \n"
//                             "    vec2 Tex : TEXCOORD0; };\n"
//                             "\n"
//                             "FxaaVS_Output FxaaVS(uint id : SV_VertexID) {\n"
//                             "    FxaaVS_Output Output;\n"
//                             "    Output.Tex = vec2((id << 1) & 2, id & 2);\n"
//                             "    Output.Pos = vec4(Output.Tex * vec2(2.0f, -2.0f) + \n"
//                             "		vec2(-1.0f, 1.0f), 0.0f, 1.0f);\n"
//                             "    return Output; }\n"
//                             "\n"
//                             "SamplerState anisotropicSampler : register(s3);\n"
//                             "Texture2D	 inputTexture       : register(t0);\n"
//                             "\n"
//                             "vec4 FxaaPS(FxaaVS_Output Input) : SV_TARGET {\n"
//                             "	sampler2D tex = { anisotropicSampler, inputTexture };\n"
//                             "	return vec4(FxaaPixelShader(\n"
//                             "		Input.Tex.xy, tex, rcpFrame.xy), 1.0f); }\n"
//                             "\n"
//                             "*/\n"
//                             "\n"
//                             " \n"
//                             "varying vec2 tCoords;\n"
//                             "varying vec4 color;\n"
//                             "uniform sampler2D tex0;\n"
//                             "uniform vec2 uTexStep;  // (1.0 / texture_width, 1.0 / texture_height)\n"
//                             "\n"
//                             "void main() {\n"
//                             "    float alpha = texture2D(tex0, tCoords).a;\n"
//                             "    vec3 Fxaa_result = FxaaPixelShader(tCoords, tex0, uTexStep);\n"
//                             "    gl_FragColor = color * vec4(Fxaa_result, alpha);\n"
//                             "}\n"

//                )) {
//        assert(false);
//        return surf_shader_program_ptr();
//    }

//    surf_shader_program_ptr shader;
//    shader.reset( new surf::surf_shader_program("FXAA") );
//    shader->set_shader(vshader);
//    shader->set_shader(fshader);
//    if (!shader->link()) {
//        assert(false);
//        shader.reset();
//        return surf_shader_program_ptr();
//    }
//    shader->resolve_attribute("vPosition");
//    shader->resolve_attribute("tPosition");
//    shader->resolve_attribute("vColor");
//    shader->resolve_uniform("vpMatrix");
//    shader->resolve_uniform("tex0");
//    shader->resolve_uniform("uTexStep");
//    shader->set_uniform("tex0", 0);
//    return shader;
//}

//surf_rendertarget_ptr&  surf_double_buffer::current_target()
//{
//    return m_render_targets[m_current_target];
//}

END_NAMESPACE_SURF
