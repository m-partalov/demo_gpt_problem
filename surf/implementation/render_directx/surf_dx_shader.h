#ifndef SURF_DX_SHADER_H_INCLUDED
#define SURF_DX_SHADER_H_INCLUDED

#include "surf_dx_context.h"
#include "sstl/sstl_buffer.h"
#include "surf/surf_shader.h"


#ifdef HAS_HLSL_COMPILER
#include <D3DCompiler.h>
#endif

NAMESPACE_SURF_DX

#if 0
#define LOG(X) surf_info()  << X
#else
#define LOG(X)
#endif

struct uniform_names {
	static const surf_string  vpMatrix;
	static const surf_string  nMatrix;
	static const surf_string  tex0;
	static const surf_string  tex1;
	static const surf_string  uCamPos;
	static const surf_string  skeleton;
	static const surf_string  u_hsl;
	static const surf_string  gamma;

	static const uint32_t vpMatrix_hash;
	static const uint32_t uCamPos_hash;
	static const uint32_t nMatrix_hash;
	static const uint32_t skeleton_hash;
	static const uint32_t u_hsl_hash;
	static const uint32_t gamma_hash;
};

class surf_dx_vshader : public surf_vshader {
public:
	surf_string name;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> ptr;
	Microsoft::WRL::ComPtr<ID3D11InputLayout> layout;
#ifdef HAS_HLSL_COMPILER
	Microsoft::WRL::ComPtr<ID3D11ShaderReflection> reflect;
#endif
	sstl::sstl_buffer_ptr raw_data;
	explicit surf_dx_vshader(const surf_string& name);
	virtual bool    set_source(const void* data, size_t size) override;
	bool load(const void* data, size_t size);
	void bind();
	bool is_valid() const;
	virtual sstl::sstl_buffer_ptr dump_binary() override;
};

class surf_dx_fshader : public surf_fshader {
public:
	surf_string name;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> ptr;
#ifdef HAS_HLSL_COMPILER
	Microsoft::WRL::ComPtr<ID3D11ShaderReflection> reflect;
#endif
	sstl::sstl_buffer_ptr raw_data;
	explicit surf_dx_fshader(const surf_string& name);
	virtual bool    set_source(const void* data, size_t size) override;
	bool load(const void* data, size_t size);
	void bind();
	bool is_valid() const;
	virtual sstl::sstl_buffer_ptr dump_binary() override;
};


/// standart uniforms layout
// float4x4 vpMatrix
// float4 mDiffuse
// float4 mAmbient
// float3x3 nMatrix
struct vertex_uniforms_layout {
	float vpMatrix[4 * 4];
	float mDiffuse[4];
	float mAmbient[4];
	float nMatrix[3][4];
};

struct pixel_uniforms_layout 
{
	union
	{
		struct
		{
			float	alphaRef;
			float   ___align[3];
		} s1;
		struct
		{
			float x;
			float y;
			float z;
			float gamma;
		} s2;
	};
};


class surf_dx_shader_program : public surf_shader_program {
public:
	surf_dx_shader_program(const surf_string& name);

	Microsoft::WRL::ComPtr<ID3D11Buffer>	vertex_uniforms;
	Microsoft::WRL::ComPtr<ID3D11Buffer>	pixel_uniforms;
	Microsoft::WRL::ComPtr<ID3D11Buffer>	skeleton_uniforms;

	Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_custom_uniforms;
	sstl::sstl_buffer vertex_custom_uniforms_data;
	Microsoft::WRL::ComPtr<ID3D11Buffer> pixel_custom_uniforms;
	sstl::sstl_buffer pixel_custom_uniforms_data;
#ifdef HAS_HLSL_COMPILER
	std::map<uint32_t, D3D11_SHADER_VARIABLE_DESC> vertex_custtom_uniform_defs;
	std::map<uint32_t, D3D11_SHADER_VARIABLE_DESC> pixel_custtom_uniform_defs;
#endif

	surf_string dump_name() const {
		return get_name() + "(" + (m_vshader ? sstl::static_pointer_cast<surf_dx_vshader>(m_vshader)->name : "nil") +
			":" + (m_fshader ? sstl::static_pointer_cast<surf_dx_fshader>(m_fshader)->name : "nil") + ")";
	}

	size_t skeleton_uniforms_size;

	void* get_uniform_pos(uint32_t name_djb2_hash);

	vertex_uniforms_layout	vertex_uniforms_mem;
	pixel_uniforms_layout pixel_uniforms_mem;
	void FlushUniforms();

	void bind();
	// interface impl

	/// interface 
	virtual bool    link(const bool force_compile_shader = false, const surf_vertex_declaration* vdecl = 0) override;

	virtual bool    resolve_uniform(const surf_string& name) override;
	virtual bool    resolve_attribute(const surf_string& name) override;

	virtual void set_uniform_buffer(uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffr, size_t offset, size_t size) override;
	/// dont check hash
	virtual void set_uniform_a(uint32_t name_djb2_hash, const surf_matrix3x3& m) override;
	/// dont check hash
	virtual void set_uniform_a(uint32_t name_djb2_hash, const surf_matrix4x4& m) override;
	virtual void set_uniform(uint32_t name_djb2_hash, const surf_matrix3x3& m) override;
	virtual void set_uniform(uint32_t name_djb2_hash, const surf_matrix4x4& m) override;
	virtual void set_uniform(uint32_t name_djb2_hash, const surf_vector4& v) override;
	virtual void set_uniform(uint32_t name_djb2_hash, const surf_vector3& v) override;
	virtual void set_uniform(uint32_t name_djb2_hash, const surf_point& p) override;
	using surf_shader_program::set_uniform_float;
	virtual void    set_uniform_float(uint32_t name_djb2_hash, float c) override;
	virtual void    set_uniform(uint32_t name_djb2_hash, const surf_color& c) override;
	/// set uniform for non-binded shader, warning: dont use per-frame
	virtual void    not_active_set_texture_slot(const surf_string& name, int val) override;
	virtual void    active_set_texture_slot(uint32_t name_djb2_hash, int val) override;
};

typedef sstl::shared_ptr<surf_dx_shader_program> surf_dx_shader_program_ptr;

END_NAMESPACE_SURF_DX

#endif /*SURF_DX_SHADER_H_INCLUDED*/
