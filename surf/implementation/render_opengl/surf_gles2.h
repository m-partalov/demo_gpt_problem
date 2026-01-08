//
//  surf_gles2.h
//  iCity
//
//  Created by Andrey Kunitsyn on 1/9/13.
//
//

#ifndef iCity_surf_gles2_h
#define iCity_surf_gles2_h

#include "../../surf_defs.h"
#include "../../surf_shader.h"
#include "sstl/sstl_hash.h"
#include "surf_gl_shader.h"


NAMESPACE_SURF_GL


/// OpenGL ES 2 implementation
/**
 * @internal
 */
struct GLES2 {
    
#ifdef SQC_OPENGL_ES2
    
    
    static GLuint  createShader( const void* source, size_t size, GLenum type ) {
        GLuint shader; GLint compiled;
        // Create the shader object
        shader = glCreateShader(type);
        if(shader == 0)
            return 0;
        const GLchar* sources[1] = { static_cast<const GLchar*>(source) };
        GLint lengths[1] = { GLint(size) };
        // Load the shader source
        CHECK_GL_ERROR(glShaderSource(shader, 1, sources, lengths));
        // Compile the shader
        CHECK_GL_ERROR(glCompileShader(shader));
        // Check the compile status
        CHECK_GL_ERROR(glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled));
        
        if(!compiled || true) {
            GLint infoLen = 0;
            CHECK_GL_ERROR(glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen));
            if(infoLen > 1)
            {
                surf_string content(infoLen+1,' ');
                CHECK_GL_ERROR(glGetShaderInfoLog(shader, infoLen, NULL, &content[0]));
                if (!compiled) {
                    surf_error() << "compile shader failed: " << content;
                    surf_error() << "source: \n" << sstl::string(static_cast<const char*>(source),size);
                }
            }
            if (!compiled) {
                CHECK_GL_ERROR(glDeleteShader(shader));
                return 0;
            }
        }
        
        return shader;
    }
    
    struct uniform_names {
        static const surf_string  vpMatrix;
        static const surf_string  vMatrix;
        static const surf_string  pMatrix;
        static const surf_string  nMatrix;
        static const surf_string  tex0;
        static const surf_string  tex1;
        static const surf_string  alphaRef;
        static const uint32_t vpMatrix_hash;
        static const uint32_t tex0_hash;
        static const uint32_t tex1_hash;
        static const uint32_t vMatrix_hash;
        static const uint32_t pMatrix_hash;
        static const uint32_t uCamPos_hash;
        static const uint32_t nMatrix_hash;
    };
    struct attribute_names {
        static const  surf_string vPosition;
        static const  surf_string tPosition;
        static const  surf_string tPosition1;
        static const  surf_string vColor;
        enum predefined_attibutes {
            predefined_vPosition,
            predefined_tPosition,
            predefined_vColor,
            predefined_tPosition1
        };
    };
    static void frameBufferInvalidTranslate(const GLenum status, surf_string& descr) {
        descr = "";
        switch (status) {
            case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
                descr = "GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT";
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
                descr = "GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT";
                break;
            case GL_FRAMEBUFFER_UNSUPPORTED:
                descr = "GL_FRAMEBUFFER_UNSUPPORTED";
                break;
        }
    }
    static void forceRenderWithProgram(const GLuint& programObject)
    {
        GLint current_framebuffer;
        CHECK_GL_ERROR(glGetIntegerv(GL_FRAMEBUFFER_BINDING, &current_framebuffer));

        GLint current_program;
        CHECK_GL_ERROR(glGetIntegerv(GL_CURRENT_PROGRAM, &current_program));
        
        GLint current_buffer;
        CHECK_GL_ERROR(glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &current_buffer));
        
        GLint current_texture;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &current_texture);
        
        GLint current_attrib_array_size;
        GLint current_attrib_type;
        GLint current_attrib_normalized;
        GLint current_attrib_stride;
        
        CHECK_GL_ERROR(glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE,       &current_attrib_array_size));
        CHECK_GL_ERROR(glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_TYPE,       &current_attrib_type));
        CHECK_GL_ERROR(glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &current_attrib_normalized));
        CHECK_GL_ERROR(glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_STRIDE,     &current_attrib_stride));
        
        GLvoid* current_vertex_attrib_pointer = NULL;
        CHECK_GL_ERROR(glGetVertexAttribPointerv(0, GL_VERTEX_ATTRIB_ARRAY_POINTER, &current_vertex_attrib_pointer));
    
        GLuint texture;
        CHECK_GL_ERROR(glGenTextures(1, &texture));
        CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, texture));
        CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT));
        CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT));
        CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST));
        CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST));
        CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL));
        GLuint fb;
        CHECK_GL_ERROR(glGenFramebuffers(1, &fb));
        CHECK_GL_ERROR(glBindFramebuffer(GL_FRAMEBUFFER, fb));
        CHECK_GL_ERROR(glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0));
        GLenum fbo_tmp_status = SURF_glCheckFramebufferStatus(SURF_GL_FRAMEBUFFER);
        if (SURF_GL_FRAMEBUFFER_COMPLETE != fbo_tmp_status) {
            surf_string descr;
            frameBufferInvalidTranslate(fbo_tmp_status, descr);
            surf_error() << "[fbo debug] [surf_gles2::forceRenderWithProgram] created tmp framebuffer invalid, program = " << programObject << ", reason: " << descr;
        }
        
        CHECK_GL_ERROR(glUseProgram(programObject));

        GLuint triangleVBO;
        float data[] = {1.0, 0.0, 1.0, 0.0, 0.0, -1.0, -1.0, 0.0, 1.0};
        CHECK_GL_ERROR(glGenBuffers(1, &triangleVBO));
        CHECK_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, triangleVBO));
        CHECK_GL_ERROR(glBufferData(GL_ARRAY_BUFFER, sizeof(data), data, GL_STATIC_DRAW));
        CHECK_GL_ERROR(glEnableVertexAttribArray(0));
        CHECK_GL_ERROR(glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0));
        CHECK_GL_ERROR(glDrawArrays(GL_TRIANGLES, 0, sizeof(data) / sizeof(float) / 3));
        CHECK_GL_ERROR(glDeleteBuffers(1, &triangleVBO));
        CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, 0));
        CHECK_GL_ERROR(glDeleteTextures(1, &texture));
        CHECK_GL_ERROR(glDeleteFramebuffers(1, &fb));

        CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, current_texture));
        CHECK_GL_ERROR(glBindFramebuffer(GL_FRAMEBUFFER, current_framebuffer));
        GLenum fbo_status = SURF_glCheckFramebufferStatus(SURF_GL_FRAMEBUFFER);
        if (SURF_GL_FRAMEBUFFER_COMPLETE != fbo_status) {
            surf_error() << "[fbo debug] [surf_gles2::forceRenderWithProgram] restored framebuffer invalid, program = " << programObject;
        }
        CHECK_GL_ERROR(glUseProgram(current_program));
        CHECK_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, current_buffer));
        CHECK_GL_ERROR(glVertexAttribPointer(0, current_attrib_array_size, current_attrib_type, current_attrib_normalized, current_attrib_stride, current_vertex_attrib_pointer));
        CHECK_GL_ERROR(glDeleteBuffers(1, &triangleVBO));
        CHECK_GL_ERROR(glDeleteTextures(1, &texture));
        CHECK_GL_ERROR(glDeleteFramebuffers(1, &fb));
    }
    
    static GLuint  createProgram(GLuint vshader,GLuint fshader,const char* name, int textures, const bool force_render_using_program = false) {
        if (!vshader || !fshader) return 0;
        sstl_assert(name);
        GLuint programObject = glCreateProgram();
        if(programObject == 0) return 0;
        (void)name;
        
        SURF_MARK_GL_OBJECT(GL_PROGRAM_OBJECT_EXT, programObject, name);
        
        CHECK_GL_ERROR(glAttachShader(programObject, vshader));
        CHECK_GL_ERROR(glAttachShader(programObject, fshader));
        
        CHECK_GL_ERROR(glBindAttribLocation(programObject, attribute_names::predefined_vPosition, attribute_names::vPosition.c_str()));
        if (textures>0) {
            CHECK_GL_ERROR(glBindAttribLocation(programObject, attribute_names::predefined_tPosition, attribute_names::tPosition.c_str()));
        }
        if (textures>1) {
            CHECK_GL_ERROR(glBindAttribLocation(programObject, attribute_names::predefined_tPosition1, attribute_names::tPosition1.c_str()));
        }
        CHECK_GL_ERROR(glBindAttribLocation(programObject, attribute_names::predefined_vColor, attribute_names::vColor.c_str()));
        
        
        CHECK_GL_ERROR(glLinkProgram(programObject));
        
        // Check the link status
        GLint linked;
        CHECK_GL_ERROR(glGetProgramiv(programObject, GL_LINK_STATUS, &linked));
        if(!linked || true)
        {
            GLint infoLen = 0;
            CHECK_GL_ERROR(glGetProgramiv(programObject, GL_INFO_LOG_LENGTH, &infoLen));
            if(infoLen > 1)
            {
                surf_string content(infoLen+1,' ');
                CHECK_GL_ERROR(glGetProgramInfoLog(programObject, infoLen, NULL, &content[0]));
                if (!linked) surf_error() << "link shader program failed: " << content;
            }
            if (!linked) {
                CHECK_GL_ERROR(glDeleteProgram(programObject));
                return 0;
            }
        }
        
        if (force_render_using_program)
        {
            surf_verbose() << "Force render using program " << name;
            forceRenderWithProgram(programObject);
        }
        
        return programObject;
    }
    
    struct program_shader_t {
        surf_gl_shader_program_ptr  program;
        size_t  textures;
        
        void release() {
            program.reset();
        }
        bool load( const surf_vshader_ptr& v, const surf_fshader_ptr& fshader , size_t t, const char* name) {
            textures = t;
            if (!v) return false;
            program.reset( new surf_gl_shader_program(name) );
            program->set_shader(v);
            program->set_shader(fshader);
            if (!program->link()) {
                return false;
            }
            program->resolve_uniform(uniform_names::vpMatrix);
            if (textures>0)
                program->resolve_uniform(uniform_names::tex0);
            if (textures>1)
                program->resolve_uniform(uniform_names::tex1);
            program->resolve_attribute(attribute_names::vPosition);
            if (textures>0)
                program->resolve_attribute(attribute_names::tPosition);
            if (textures>1)
                program->resolve_attribute(attribute_names::tPosition1);
            program->not_active_set_texture_slot(uniform_names::tex0, 0);
            program->not_active_set_texture_slot(uniform_names::tex1, 1);
            program->resolve_attribute(attribute_names::vColor);
            return true;

        }
        
        bool load( const surf_vshader_ptr& v, const char* fsource , size_t t, const char* name) {
            
            surf_fshader_ptr fshader(new surf_gl_fshader(name));
            if (!fshader->set_source(fsource)) {
                return false;
            }
            
            return load(v, fshader, t, name);
        }
        
        bool load( const char* vsource, const char* fsource , size_t t, const char* name) {
            surf_vshader_ptr vshader( new surf_gl_vshader(name));
            if (!vshader->set_source(vsource)) {
                return false;
            }
            return load(vshader, fsource, t, name);
        }
        surf_gl_shader_program* bind() {
            return program.get();
        }
    };
    
    struct program_t : program_shader_t {
        program_shader_t with3d;
        program_shader_t with_alpha_test;
        program_shader_t with_alpha_test3d;
        surf_gl_shader_program* current;
        
        bool loadAlphaTest( const program_t& v, const char* fsource , size_t t , const char* name) {
            if (!with_alpha_test.load(v.program->get_vshader(), fsource,t ,name))
                return false;
            if (!with_alpha_test.program->resolve_uniform(uniform_names::alphaRef))
                return false;
            return with_alpha_test3d.load(v.with3d.program->get_vshader(), with_alpha_test.program->get_fshader(), t, (sstl::string(name)+"3d").c_str());
        }
        bool load3d( const char* vsource ) {
            surf_vshader_ptr vshader( new surf_gl_vshader((program->get_name()+"3d").c_str()));
            if (!vshader->set_source(vsource)) {
                return false;
            }
            return with3d.load(vshader, program->get_fshader(), textures, (program->get_name()+"3d").c_str());
        }
        bool load( const program_t& v, const char* fsource , size_t t, const char* name) {
            if (!program_shader_t::load(v.program->get_vshader(), fsource, t, name)){
                return false;
            }
            return with3d.load(v.with3d.program->get_vshader(),program->get_fshader(),t,(sstl::string(name)+"3d").c_str());
        }
        bool load( const char* vsource, const char* fsource , size_t t, const char* name) {
            return program_shader_t::load(vsource, fsource, t, name);
        }
        
        surf_gl_shader_program* bind(bool is3d) {
            if (is3d) {
                current = with3d.bind();
            } else {
                current = program.get();
            }
            return current;
        }

        surf_gl_shader_program* bindAlphaTest(bool is3d) {
            if (!with_alpha_test.program) {
                return bind(is3d);
            } else {
                if (is3d) {
                    current = with_alpha_test3d.bind();
                } else {
                    current = with_alpha_test.bind();
                }
            }
            return current;
        }
        
        void release() {
            program_shader_t::release();
            with_alpha_test.release();
            with_alpha_test3d.release();
            with3d.release();
            current = 0;
        }
    };
    
    surf_matrix4x4   pMatrix;
    surf_matrix4x4   vMatrix;
    surf_matrix4x4   vpMatrix;
    surf_vector2     uFarDistance;
    
    program_t   basic;
    program_t   basicNoTex;
    program_t   font;
    program_t   brush[5];
    program_t*  current;
    surf_gl_shader_program_ptr      custom;
    bool    texture;
    
    bool    alphaTestEnabled;
    bool    is3d_mode;
    float   alphaTestValue;
    
    static const int shader_attribute_reset = 1 << 0;
    static const int shader_attribute_used  = 1 << 1;
    static const int shader_attribute_enabled  = 1 << 2;
    static const int shader_attribute_setup  = 1 << 3;
    
    struct shader_attribute_def {
        GLuint count;
        GLenum type;
        GLuint stride;
        bool    normalized;
        const void* ptr;
        int mask;
    };
    std::vector<shader_attribute_def>    shaderAttributes;
    
    void clearShaderAttributes() {
        for (size_t i=0; i<shaderAttributes.size(); ++i) {
            if (shaderAttributes[i].mask & shader_attribute_enabled) {
                //surf_verbose() << "SA: clear: " << i;
                CHECK_GL_ERROR(glDisableVertexAttribArray((GLuint)i));
            }
            shaderAttributes[i].mask = 0;
        }
    }
    
    void resetShaderAttributes() {
        for (size_t i=0; i<shaderAttributes.size(); ++i) {
            shaderAttributes[i].mask |= shader_attribute_reset;
        }
    }
    
    void resetShaderAttributesAdresses() {
        for (size_t i=0; i<shaderAttributes.size(); ++i) {
            shaderAttributes[i].mask &= ~shader_attribute_setup;
        }
    }
    void setShaderAttribute(int loc,GLuint count,GLenum type,bool normalized,GLuint stride,const void* ptr) {
        if (loc>=int(shaderAttributes.size())) {
            shader_attribute_def def = {0,0,0,false,0,shader_attribute_reset};
            shaderAttributes.resize(loc+1,def);
        }
        shader_attribute_def& def = shaderAttributes[loc];
        if (def.count != count || def.type != type || def.normalized!=normalized || def.stride != stride || def.ptr !=ptr || (def.mask & shader_attribute_setup)==0 ) {
            //surf_verbose() << "SA: set ptr: " << loc << " to " << (int)def.ptr;
            CHECK_GL_ERROR(glVertexAttribPointer(loc, count, type, normalized ? GL_TRUE : GL_FALSE, stride, ptr));
            def.count = count;
            def.type = type;
            def.stride = stride;
            def.normalized = normalized;
            def.ptr = ptr;
            def.mask |= shader_attribute_setup;
        }
        shaderAttributes[loc].mask &= ~shader_attribute_reset;
        if ((shaderAttributes[loc].mask&shader_attribute_enabled)==0) {
            CHECK_GL_ERROR(glEnableVertexAttribArray(loc));
            //surf_verbose() << "SA: enable: " << loc << " to " << (int)def.ptr;
            shaderAttributes[loc].mask |= shader_attribute_enabled;
        }
        shaderAttributes[loc].mask |= shader_attribute_used;
    }
    
    void commitShaderAttributes() {
        for (size_t i=0; i<shaderAttributes.size(); ++i) {
            if (shaderAttributes[i].mask & shader_attribute_reset) {
                if (shaderAttributes[i].mask & shader_attribute_enabled) {
                    shaderAttributes[i].mask &= ~shader_attribute_enabled;
                    //surf_verbose() << "SA: disable: " << i ;
                    CHECK_GL_ERROR(glDisableVertexAttribArray((GLuint)i));
                }
                shaderAttributes[i].mask &= ~shader_attribute_reset;
            } 
        }
    }
    
    void setMatrixes(const surf_matrix4x4& p, const surf_matrix4x4& v) {
        pMatrix = p;
        vMatrix = v;
        vpMatrix = p * v;
        {
            float n = p.matrix[2 + 3*4] / (p.matrix[2 + 2*4] - 1.0f);
            float f = p.matrix[2 + 3*4] / (p.matrix[2 + 2*4] + 1.0f);
            uFarDistance.x = 2.0f / logf(f - n + 1.0f) * logf(2.0);
            uFarDistance.y = 1.0;
        }
        rebind();
    }
    
    void setOrthoMatrix(const surf_nsize& windowSize, const surf_matrix4x4& v) {
        pMatrix = surf_matrix4x4::ortho(0, windowSize.cx, 0, windowSize.cy,-1.0f,1.0f);
        //std::swap(pMatrix.matrix[2+2*4], pMatrix.matrix[1+1*4]);
        //std::swap(pMatrix.matrix[1+3*4], pMatrix.matrix[2+3*4]);
        
        vMatrix = v;
        vpMatrix = pMatrix * vMatrix;
        uFarDistance.x = 0.0;
        uFarDistance.y = 0.0;
        rebind();
    }
    
    
#ifndef USE_DESKTOP_OPENGL
#define LOW_PRECISION "lowp"
#define MED_PRECISION "mediump"
#define HIG_PRECISION "highp"
#define FSHADER_HEADER "precision mediump float;\n"
#else
#define LOW_PRECISION 
#define MED_PRECISION 
#define HIG_PRECISION
#define FSHADER_HEADER
#endif
    
    void init() {
        is3d_mode = false;
        
        if (!basic.load(/* simple vertex shader, just convert position and bypass vertex attributes to uniforms */
                        "attribute " HIG_PRECISION " vec2 vPosition; \n"
                        "attribute " MED_PRECISION " vec2 tPosition; \n"
                        "attribute " LOW_PRECISION " vec4 vColor;\n"
                        "varying " MED_PRECISION " vec2 tCoords;\n"
                        "varying " LOW_PRECISION " vec4 color;\n"
                        "uniform " HIG_PRECISION " mat4 vpMatrix;\n"
                        "void main()\n"
                        "{\n"
                        "   gl_Position = vpMatrix*vec4(vPosition,0.0,1.0);\n"
                        "   tCoords = tPosition;\n"
                        "   color = vColor;\n"
                        "}\n",
                        /* simple fragment shader: just multiply color and texture sample */
                        FSHADER_HEADER
                        "varying " MED_PRECISION " vec2 tCoords;\n"
                        "varying " LOW_PRECISION " vec4 color;\n"
                        "uniform " LOW_PRECISION " sampler2D tex0;\n"
                        "void main()\n"
                        "{\n"
                        "   gl_FragColor = color * texture2D(tex0, tCoords);\n"
                        "}\n",1,"basic")) {
            sstl_assert( false && "error loading basic shader" );
        }
        if (!basic.load3d(/* simple vertex shader, just convert position and bypass vertex attributes to uniforms */
                        "attribute " HIG_PRECISION " vec3 vPosition; \n"
                        "attribute " MED_PRECISION " vec2 tPosition; \n"
                        "attribute " LOW_PRECISION " vec4 vColor;\n"
                        "varying " MED_PRECISION " vec2 tCoords;\n"
                        "varying " LOW_PRECISION " vec4 color;\n"
                        "uniform " HIG_PRECISION " mat4 vpMatrix;\n"
                        "void main()\n"
                        "{\n"
                          "   gl_Position = vpMatrix*vec4(vPosition,1.0);\n"
                          "   tCoords = tPosition;\n"
                          "   color = vColor;\n"
                        "}\n")) {
            sstl_assert( false && "error loading basic shader" );
        }

        if (!basic.loadAlphaTest(basic,
                        /* simple fragment shader: just multiply color and texture sample */
                        FSHADER_HEADER
                        "varying " MED_PRECISION " vec2 tCoords;\n"
                        "varying " LOW_PRECISION " vec4 color;\n"
                        "uniform " LOW_PRECISION " sampler2D tex0;\n"
                        "uniform " LOW_PRECISION " float alphaRef;\n"
                        "void main()\n"
                        "{\n"
                        "   " LOW_PRECISION " vec4 tColor = texture2D(tex0, tCoords);\n"
                        "   if (tColor.a<alphaRef) discard;\n"
                        "   gl_FragColor = color * tColor;\n"
                        "}\n",1,"basicAlphaTest")) {
            sstl_assert( false && "error loading basic shader" );
        }
        /// basic, without texture
        if (!basicNoTex.load(/* simple vertex shader, just convert position and bypass vertex attributes to uniforms */
                        "attribute " HIG_PRECISION " vec2 vPosition; \n"
                        "attribute " LOW_PRECISION " vec4 vColor;\n"
                        "varying " LOW_PRECISION " vec4 color;\n"
                        "uniform " HIG_PRECISION " mat4 vpMatrix;\n"
                        "void main()\n"
                        "{\n"
                        "   gl_Position = vpMatrix*vec4(vPosition,0.0,1.0);\n"
                        "   color = vColor;\n"
                        "}\n",
                        /* simple fragment shader: just multiply color and texture sample */
                        FSHADER_HEADER
                        "varying " LOW_PRECISION " vec4 color;\n"
                        "void main()\n"
                        "{\n"
                        "   gl_FragColor = color;\n"
                        "}\n",0,"basicNoTex")) {
            sstl_assert( false && "error loading basic shader" );
        }
        if (!basicNoTex.load3d(/* simple vertex shader, just convert position and bypass vertex attributes to uniforms */
                                 "attribute " HIG_PRECISION " vec3 vPosition; \n"
                                 "attribute " LOW_PRECISION " vec4 vColor;\n"
                                 "varying " LOW_PRECISION " vec4 color;\n"
                                 "uniform " HIG_PRECISION " mat4 vpMatrix;\n"
                                 "void main()\n"
                                 "{\n"
                                   "   gl_Position = vpMatrix*vec4(vPosition,1.0);\n"
                                   "   color = vColor;\n"
                                 "}\n")) {
            sstl_assert( false && "error loading basic shader" );
        }
        if (!font.load(basic,
                       /* simple fragment shader: just multiply color and texture sample */
                       FSHADER_HEADER
                       "varying " MED_PRECISION " vec2 tCoords;\n"
                       "varying " LOW_PRECISION " vec4 color;\n"
                       "uniform " LOW_PRECISION " sampler2D tex0;\n"
                       "void main()\n"
                       "{\n"
                       "   gl_FragColor = color * texture2D(tex0, tCoords).aaaa;\n"
                       "}\n",1,"font")) {
            sstl_assert( false && "error loading font shader" );
        }
        brush[surf_brush_mode_mask_alpha].load("attribute " HIG_PRECISION " vec2 vPosition; \n"
                                               "attribute " MED_PRECISION " vec2 tPosition; \n"
                                               "attribute " MED_PRECISION " vec2 tPosition1; \n"
                                               "attribute " LOW_PRECISION " vec4 vColor;\n"
                                               "varying " MED_PRECISION " vec2 tCoords;\n"
                                               "varying " MED_PRECISION " vec2 tCoords1;\n"
                                               "varying " LOW_PRECISION " vec4 color;\n"
                                               "uniform " HIG_PRECISION " mat4 vpMatrix;\n"
                                               "void main()\n"
                                               "{\n"
                                               "   gl_Position = vpMatrix*vec4(vPosition,0.0,1.0);\n"
                                               "   tCoords = tPosition;\n"
                                               "   tCoords1 = tPosition1;\n"
                                               "   color = vColor;\n"
                                               "}\n",
                                               FSHADER_HEADER
                                               "varying " MED_PRECISION " vec2 tCoords;\n"
                                               "varying " MED_PRECISION " vec2 tCoords1;\n"
                                               "varying " LOW_PRECISION " vec4 color;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                               "void main()\n"
                                               "{\n"
                                               "   " LOW_PRECISION " vec4 c1 = texture2D(tex1,tCoords1);\n"
                                               "   " LOW_PRECISION " float a = texture2D(tex0, tCoords).a;\n"
                                               "   gl_FragColor = color*vec4(c1.r*a,c1.g*a,c1.b*a,c1.a*a);\n"
                                               "}\n",2,"surf_brush_mode_mask_alpha");
        brush[surf_brush_mode_mask_alpha].load3d("attribute " HIG_PRECISION " vec3 vPosition; \n"
                                                   "attribute " MED_PRECISION " vec2 tPosition; \n"
                                                   "attribute " MED_PRECISION " vec2 tPosition1; \n"
                                                   "attribute " LOW_PRECISION " vec4 vColor;\n"
                                                   "varying " MED_PRECISION " vec2 tCoords;\n"
                                                   "varying " MED_PRECISION " vec2 tCoords1;\n"
                                                   "varying " LOW_PRECISION " vec4 color;\n"
                                                   "uniform " HIG_PRECISION " mat4 vpMatrix;\n"
                                                   "void main()\n"
                                                   "{\n"
                                                   "   gl_Position = vpMatrix*vec4(vPosition,1.0);\n"
                                                   "   tCoords = tPosition;\n"
                                                   "   tCoords1 = tPosition1;\n"
                                                   "   color = vColor;\n"
                                                   "}\n");
        brush[surf_brush_mode_multiply].load(brush[surf_brush_mode_mask_alpha],
                                               FSHADER_HEADER
                                               "varying " MED_PRECISION " vec2 tCoords;\n"
                                               "varying " MED_PRECISION " vec2 tCoords1;\n"
                                               "varying " LOW_PRECISION " vec4 color;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                               "void main()\n"
                                               "{\n"
                                               "   " LOW_PRECISION " vec4 c1 = texture2D(tex0,tCoords);\n"
                                               "   " LOW_PRECISION " vec4 c2 = texture2D(tex1, tCoords1);\n"
                                               "   gl_FragColor = color*vec4(c1.r*c2.r,c1.g*c2.g,c1.b*c2.b,c1.a*c2.a);\n"
                                               "}\n",2,"surf_brush_mode_multiply");
        brush[surf_brush_mode_additive].load(brush[surf_brush_mode_mask_alpha],
                                             FSHADER_HEADER
                                             "varying " MED_PRECISION " vec2 tCoords;\n"
                                             "varying " MED_PRECISION " vec2 tCoords1;\n"
                                             "varying " LOW_PRECISION " vec4 color;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                             "void main()\n"
                                             "{\n"
                                             "   " LOW_PRECISION " vec4 c1 = texture2D(tex0,tCoords);\n"
                                             "   " LOW_PRECISION " vec4 c2 = texture2D(tex1, tCoords1);\n"
                                             "   gl_FragColor = color*vec4(c1.r+c2.r,c1.g+c2.g,c1.b+c2.b,c1.a);\n"
                                             "}\n",2,"surf_brush_mode_additive");
        brush[surf_brush_mode_overlay].load(brush[surf_brush_mode_mask_alpha],
                                             FSHADER_HEADER
                                             "varying " MED_PRECISION " vec2 tCoords;\n"
                                             "varying " MED_PRECISION " vec2 tCoords1;\n"
                                             "varying " LOW_PRECISION " vec4 color;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                             "void main()\n"
                                             "{\n"
                                             "   " LOW_PRECISION " vec4 c1 = color * texture2D(tex0,tCoords);\n"  /// first stage, modulate
                                             "   " LOW_PRECISION " vec4 c2 = texture2D(tex1, tCoords1);\n"
                                             "   gl_FragColor = vec4(c1.r*c2.r,c1.g*c2.g,c1.b*c2.b,c2.a);\n"
                                             "}\n",2,"surf_brush_mode_overlay");
        
         
        brush[surf_brush_mode_mask_inv_alpha].load(brush[surf_brush_mode_mask_alpha],
                                               FSHADER_HEADER
                                               "varying " MED_PRECISION " vec2 tCoords;\n"
                                               "varying " MED_PRECISION " vec2 tCoords1;\n"
                                               "varying " LOW_PRECISION " vec4 color;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex0;\n" //mask
                                               "uniform " LOW_PRECISION " sampler2D tex1;\n" //brush
                                               "void main()\n"
                                               "{\n"
                                               "   " LOW_PRECISION " vec4 c0 = color*texture2D(tex0,tCoords);\n"
                                               "   " LOW_PRECISION " vec4 c1 = texture2D(tex1, tCoords1);\n"
                                               "   gl_FragColor = c1*(1.0-c0.a);\n"
                                               "}\n",2,"surf_brush_mode_mask_inv_alpha");
        
        brush[surf_brush_mode_mask_alpha].loadAlphaTest(brush[surf_brush_mode_mask_alpha],
                                               FSHADER_HEADER
                                               "varying " MED_PRECISION " vec2 tCoords;\n"
                                               "varying " MED_PRECISION " vec2 tCoords1;\n"
                                               "varying " LOW_PRECISION " vec4 color;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                               "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                               "uniform " LOW_PRECISION " float alphaRef;\n"
                                               "void main()\n"
                                               "{\n"
                                               "   " LOW_PRECISION " vec4 c1 = texture2D(tex1,tCoords1);\n"
                                               "   " LOW_PRECISION " float a = texture2D(tex0, tCoords).a;\n"
                                               "   " LOW_PRECISION " vec4 res = color*vec4(c1.r*a,c1.g*a,c1.b*a,c1.a*a);\n"
                                               "   if (res.a<alphaRef) discard;\n"
                                               "   gl_FragColor = res;\n"
                                               "}\n",2,"surf_brush_mode_mask_alpha_AlphaTest");
        brush[surf_brush_mode_multiply].loadAlphaTest(brush[surf_brush_mode_multiply],
                                            FSHADER_HEADER
                                             "varying " MED_PRECISION " vec2 tCoords;\n"
                                             "varying " MED_PRECISION " vec2 tCoords1;\n"
                                             "varying " LOW_PRECISION " vec4 color;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                             "uniform " LOW_PRECISION " float alphaRef;\n"
                                             "void main()\n"
                                             "{\n"
                                             "   " LOW_PRECISION " vec4 c1 = texture2D(tex0,tCoords);\n"
                                             "   " LOW_PRECISION " vec4 c2 = texture2D(tex1, tCoords1);\n"
                                             "   " LOW_PRECISION " vec4 res = color*vec4(c1.r*c2.r,c1.g*c2.g,c1.b*c2.b,c1.a*c2.a);\n"
                                             "   if (res.a<alphaRef) discard;\n"
                                             "   gl_FragColor = res;\n"
                                             "}\n",2,"surf_brush_mode_multiply_AlphaTest");
        brush[surf_brush_mode_additive].loadAlphaTest(brush[surf_brush_mode_additive],
                                             FSHADER_HEADER
                                             "varying " MED_PRECISION " vec2 tCoords;\n"
                                             "varying " MED_PRECISION " vec2 tCoords1;\n"
                                             "varying " LOW_PRECISION " vec4 color;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                             "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                             "uniform " LOW_PRECISION " float alphaRef;\n"
                                             "void main()\n"
                                             "{\n"
                                             "   " LOW_PRECISION " vec4 c1 = texture2D(tex0,tCoords);\n"
                                             "   " LOW_PRECISION " vec4 c2 = texture2D(tex1, tCoords1);\n"
                                             "   if (c1.a<alphaRef) discard;\n"
                                             "   gl_FragColor = color*vec4(c1.r+c2.r,c1.g+c2.g,c1.b+c2.b,c1.a);\n"
                                             "}\n",2,"surf_brush_mode_additive_AlphaTest");
        brush[surf_brush_mode_overlay].loadAlphaTest(brush[surf_brush_mode_overlay],
                                            FSHADER_HEADER
                                            "varying " MED_PRECISION " vec2 tCoords;\n"
                                            "varying " MED_PRECISION " vec2 tCoords1;\n"
                                            "varying " LOW_PRECISION " vec4 color;\n"
                                            "uniform " LOW_PRECISION " sampler2D tex0;\n"
                                            "uniform " LOW_PRECISION " sampler2D tex1;\n"
                                            "uniform " LOW_PRECISION " float alphaRef;\n"
                                            "void main()\n"
                                            "{\n"
                                            "   " LOW_PRECISION " vec4 c1 = color * texture2D(tex0,tCoords);\n"  /// first stage, modulate
                                            "   " LOW_PRECISION " vec4 c2 = texture2D(tex1, tCoords1);\n"
                                            "   if (c2.a<alphaRef) discard;\n"
                                            "   gl_FragColor = vec4(c1.r*c2.r,c1.g*c2.g,c1.b*c2.b,c2.a);\n"
                                            "}\n",2,"surf_brush_mode_overlay_AlphaTest");
        brush[surf_brush_mode_mask_inv_alpha].loadAlphaTest(brush[surf_brush_mode_mask_alpha],
                                            FSHADER_HEADER
                                            "varying " MED_PRECISION " vec2 tCoords;\n"
                                            "varying " MED_PRECISION " vec2 tCoords1;\n"
                                            "varying " LOW_PRECISION " vec4 color;\n"
                                            "uniform " LOW_PRECISION " sampler2D tex0;\n" //mask
                                            "uniform " LOW_PRECISION " sampler2D tex1;\n" //brush
                                            "uniform " LOW_PRECISION " float alphaRef;\n"
                                            "void main()\n"
                                            "{\n"
                                            "   " LOW_PRECISION " vec4 c0 = color*texture2D(tex0,tCoords);\n"
                                            "   " LOW_PRECISION " vec4 c1 = texture2D(tex1, tCoords1);\n"
                                            "   if ((1.0-c0.a)<alphaRef) discard;\n"
                                            "   gl_FragColor = c1*(1.0-c0.a);\n"
                                            "}\n",2,"surf_brush_mode_mask_inv_alpha_AlphaTest");

        current = 0;
        texture = false;
    }
    
    void deinit() {
        current = 0;
        basic.release();
        basicNoTex.release();
        font.release();
        for (size_t i=0;i<sizeof(brush)/sizeof(brush[0]);++i) {
            brush[i].release();
        }
    }
    
    void beginFrame() {
        is3d_mode = false;
        basicNoTex.bind(is3d_mode)->bind();
        current = &basicNoTex;
        texture = false;
        custom.reset();
    }
    
    void endFrame() {

        clearShaderAttributes();
        //glUseProgram(0);
        surf_gl_shader_program::bind_zero();
        custom.reset();
        current = 0;
    }
    
    void bindFont() {
        if (!custom) {
            is3d_mode = false;
            font.bind(false)->bind();
            current = &font;
        }
    }
    
    void bindBasic() {
        if (!custom) {
            if (texture) {
                current = &basic;
            } else {
                current = &basicNoTex;
            }
            rebind();
        }
    }
    
    void SetAlphaTest(bool enable,float alpha_ref) {
        bool needRebind = false;
        if ( alphaTestEnabled != enable ) {
            needRebind = true;
            alphaTestEnabled = enable;
        }
        if (enable && alphaTestValue!=alpha_ref) {
            needRebind = true;
        }
        alphaTestValue = alpha_ref;
        if (needRebind) {
            rebind();
        }
    }
    
    GLint m_last_program = -1;
    void onProgramBound() { m_last_program = -1; }
    void bindBrush(surf_brush_mode mode) {
        if (!custom) {
            current = &brush[mode];
            rebind();
            if (current && current->current)
            {
                // Локальный кэш: если активная программа изменилась — проставим самплеры
                GLint program = 0;
                glGetIntegerv(GL_CURRENT_PROGRAM, &program);
                if (m_last_program != program)
                {
                    m_last_program = program;
                    
                    current->current->set_uniform_a(uniform_names::vpMatrix_hash, vpMatrix);
                    
                    // tex0 — маска (alpha) на GL_TEXTURE0
                    current->current->active_set_texture_slot(GLES2::uniform_names::tex0_hash, 0);
                    
                    // tex1 — кисть/цвет на GL_TEXTURE1
                    current->current->active_set_texture_slot(GLES2::uniform_names::tex1_hash, 1);
                }
            }
        }
    }
    
    void rebind() {
        if (current) {
            if (alphaTestEnabled) {
                current->bindAlphaTest(is3d_mode)->bind();
                if (current->current)
                    current->current->set_uniform_float(uniform_names::alphaRef, alphaTestValue);
            } else {
                current->bind(is3d_mode)->bind();
            }
        }
    }
    
    void simpleData(size_t vsize,const void* v,const void* t, const void* c)  {
        if (!current) {
            bindBasic();
        }
        if (is3d_mode) {
            is3d_mode = false;
            rebind();
        }
        surf_gl_shader_program* prg = custom ? custom.get() : current->current;
        if (prg->have_attribute(attribute_names::predefined_tPosition))
            setShaderAttribute(attribute_names::predefined_tPosition, 2, GL_FLOAT, false, (GLuint)vsize, t);
        if (prg->have_attribute(attribute_names::predefined_vColor))
            setShaderAttribute(attribute_names::predefined_vColor, 4, GL_UNSIGNED_BYTE, true, (GLuint)vsize, c);
        if (prg->have_attribute(attribute_names::predefined_vPosition))
            setShaderAttribute(attribute_names::predefined_vPosition, 2, GL_FLOAT, false, (GLuint)vsize, v);
        
        surf_matrix4x4 temp = pMatrix * vMatrix;
        
        prg->set_uniform(uniform_names::vpMatrix_hash, vpMatrix);
        prg->set_uniform(uniform_names::vMatrix_hash, vMatrix);
        prg->set_uniform(uniform_names::pMatrix_hash, pMatrix);
    }
    void simple3dData(size_t vsize,const void* v,const void* t, const void* c)  {
        if (!is3d_mode) {
            is3d_mode = true;
            rebind();
        }
        surf_gl_shader_program* prg = custom ? custom.get() : current->current;
        if (prg->have_attribute(attribute_names::predefined_tPosition))
            setShaderAttribute(attribute_names::predefined_tPosition, 2, GL_FLOAT, false, (GLuint)vsize, t);
        if (prg->have_attribute(attribute_names::predefined_vColor))
            setShaderAttribute(attribute_names::predefined_vColor, 4, GL_UNSIGNED_BYTE, true, (GLuint)vsize, c);
        if (prg->have_attribute(attribute_names::predefined_vPosition))
            setShaderAttribute(attribute_names::predefined_vPosition, 3, GL_FLOAT, false, (GLuint)vsize, v);
        prg->set_uniform(uniform_names::vpMatrix_hash, vpMatrix);
        prg->set_uniform(uniform_names::vMatrix_hash, vMatrix);
        prg->set_uniform(uniform_names::pMatrix_hash, pMatrix);
     }
    void tex2Data(const void* v) {
        surf_gl_shader_program* prg = custom ? custom.get() : current->current;
        if (prg->have_attribute(attribute_names::predefined_tPosition1))
            setShaderAttribute(attribute_names::predefined_tPosition1, 2, GL_FLOAT, false, 0, v);
    }
    void setCustomProgram(const surf_shader_program_ptr& prg) {
        if (current || custom!=prg) {
            current = 0;
            sstl_assert(sstl::dynamic_pointer_cast<surf_gl_shader_program>(prg) || !prg);
            custom = prg ? sstl::static_pointer_cast<surf_gl_shader_program>(prg) : surf_gl_shader_program_ptr();
            if (!prg) {
                bindBasic();
            } else {
                custom->bind();
            }
        }
        if (!current && !prg) {
            custom.reset();
            bindBasic();
        }
    }
#endif
    
};

END_NAMESPACE_SURF_GL

#endif
