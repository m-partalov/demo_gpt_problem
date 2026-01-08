#define INITGUID

#include "surf_dx_shader.h"
#include "surf_dx_buffer.h"
#include <surf/surf_gl.h>
#include <surf/surf_shader.h>
#include <sstl/sstl_hash.h>
#include <surf/surf_material.h>


typedef std::vector<unsigned char> bin_data_t;
bool load_binary_data(const char* file, bin_data_t& d);

NAMESPACE_SURF_DX

const surf_string  uniform_names::vpMatrix = "vpMatrix";
const surf_string  uniform_names::nMatrix = "nMatrix";
const surf_string  uniform_names::tex0 = "tex0";
const surf_string  uniform_names::tex1 = "tex1";
const surf_string  uniform_names::uCamPos = "uCamPos";
const surf_string  uniform_names::skeleton = "skeleton";
const surf_string  uniform_names::u_hsl = "u_hsl";
const surf_string  uniform_names::gamma = "gamma";

const uint32_t uniform_names::vpMatrix_hash = sstl::djb2_hash(uniform_names::vpMatrix.c_str());
const uint32_t uniform_names::nMatrix_hash = sstl::djb2_hash(uniform_names::nMatrix.c_str());
const uint32_t uniform_names::uCamPos_hash = sstl::djb2_hash(uniform_names::uCamPos.c_str());
const uint32_t uniform_names::skeleton_hash = sstl::djb2_hash(uniform_names::skeleton.c_str());
const uint32_t uniform_names::u_hsl_hash = sstl::djb2_hash(uniform_names::u_hsl.c_str());
const uint32_t uniform_names::gamma_hash = sstl::djb2_hash(uniform_names::gamma.c_str());


static const surf_string builtin = "builtin://";
static const surf_string source_shader = "//HLSL-source-shader\n";

/// surf_dx_vshader

surf_dx_vshader::surf_dx_vshader(const surf_string& name) : surf_vshader(), name(name) {}

bool surf_dx_vshader::load(const void* data, size_t size) {
	if (!data || size == 0)
		return false;
	ptr.Reset();
	raw_data.reset(new sstl::sstl_buffer(data, size));

	if (FAILED(render_ctx->d3dDevice->CreateVertexShader(
		data,
		size,
		nullptr,
		ptr.GetAddressOf()
		))) {
		surf_error() << "[dx] failed loading vshader";
		return false;
	}
#ifdef HAS_HLSL_COMPILER
	if (FAILED(D3DReflect(data, size, IID_ID3D11ShaderReflection, (void**)reflect.ReleaseAndGetAddressOf()))) {
		surf_error() << "failed reflect";
	}
#endif
	DX::SetName(ptr, name.c_str());
	return true;
}

bool    surf_dx_vshader::set_source(const void* data, size_t size) {
	if (!data) return false;
	if (size < builtin.length())
		return false;
	if (::memcmp(data, builtin.c_str(), builtin.length()) == 0) {
		surf_string file = (static_cast<const char*>(data)+builtin.length());
		file += ".cso";
		bin_data_t data;
		if (load_binary_data(file.c_str(), data)) {
			if (!load(&data[0], data.size())){
				surf_error() << "[shader] failed load " << file;
				return false;
			}
		}
		else {
			surf_error() << "[shader] not found " << file;
			return false;
		}
	}
#ifdef HAS_HLSL_COMPILER
	else if (::memcmp(data, source_shader.c_str(), source_shader.length()) == 0) {
		D3D_SHADER_MACRO Shader_Macros[] = { NULL, NULL };
		Microsoft::WRL::ComPtr < ID3DBlob> result;
		Microsoft::WRL::ComPtr < ID3DBlob> message;
		DWORD flags = 0;
#ifdef DEBUG_DX
		flags |= D3DCOMPILE_DEBUG;
#endif
		HRESULT hr = D3DCompile(data, size, "generated.glsl", Shader_Macros,
			NULL, "main", "vs_4_0_level_9_3",
			flags, // D3DCOMPILE_DEBUG
			0,
			result.GetAddressOf(),
			message.GetAddressOf()
			);
		if (FAILED(hr) || !result) {
			if (message) {
				surf_error() << "failed compile vshader: " << surf_string(static_cast<const char*>(message->GetBufferPointer()), message->GetBufferSize());
			}
			return false;
		}
		return load(result->GetBufferPointer(), result->GetBufferSize());
	}
#endif
	else {
		if (!load(data, size)){
			surf_error() << "[shader] failed load binary shader";
			return false;
		}
	}
	return true;
}

void surf_dx_vshader::bind() 
{
	render_ctx->crnt_vertex_shader = ptr;
	render_ctx->d3dContext->VSSetShader(ptr.Get(), nullptr, 0);
}

bool surf_dx_vshader::is_valid() const 
{ 
	return bool(ptr); 
}

sstl::sstl_buffer_ptr surf_dx_vshader::dump_binary()
{
	return raw_data;
}

/// surf_dx_fshader
surf_dx_fshader::surf_dx_fshader(const surf_string& name) 
	: surf_fshader()
	, name(name) 
{
}

bool    surf_dx_fshader::load(const void* data, size_t size) {
	ptr.Reset();
	raw_data.reset(new sstl::sstl_buffer(data, size));
	if (FAILED(render_ctx->d3dDevice->CreatePixelShader(
		data,
		size,
		nullptr,
		ptr.GetAddressOf()
		))) {
		surf_error() << "[dx] failed loading fshader";
		return false;
	}
#ifdef HAS_HLSL_COMPILER
	if (FAILED(D3DReflect(data, size, IID_ID3D11ShaderReflection, (void**)reflect.ReleaseAndGetAddressOf()))) {
		surf_error() << "failed reflect";
	}
#endif
	DX::SetName(ptr, name.c_str());
	return true;
}

bool    surf_dx_fshader::set_source(const void* data, size_t size) {
	if (!data) return false;
	if (size < builtin.length())
		return false;
	if (::memcmp(data, builtin.c_str(), builtin.length()) == 0) {
		surf_string file = (static_cast<const char*>(data)+builtin.length());
		file += ".cso";
		bin_data_t data;
		if (load_binary_data(file.c_str(), data)) {
			if (!load(&data[0], data.size())){
				surf_error() << "[shader] failed load " << file;
				return false;
			}
		}
		else {
			surf_error() << "[shader] not found " << file;
			return false;
		}
	}
#ifdef HAS_HLSL_COMPILER
	else if (::memcmp(data, source_shader.c_str(), source_shader.length()) == 0) {
		D3D_SHADER_MACRO Shader_Macros[] = { NULL, NULL };
		Microsoft::WRL::ComPtr < ID3DBlob> result;
		Microsoft::WRL::ComPtr < ID3DBlob> message;
		DWORD flags = 0;
#ifdef DEBUG_DX
		flags |= D3DCOMPILE_DEBUG;
#endif
		HRESULT hr = D3DCompile(data, size, "generated.glsl", Shader_Macros,
			NULL, "main", "ps_4_0_level_9_3",
			flags, // D3DCOMPILE_DEBUG
			0,
			result.GetAddressOf(),
			message.GetAddressOf()
			);
		if (FAILED(hr) || !result) {
			if (message) {
				surf_error() << "failed compile vshader: " << surf_string(static_cast<const char*>(message->GetBufferPointer()), message->GetBufferSize());
			}
			return false;
		}
		return load(result->GetBufferPointer(), result->GetBufferSize());
	}
#endif
	else {
		if (!load(data, size)){
			surf_error() << "[shader] failed load binary shader";
			return false;
		}
	}
	return true;
}

void surf_dx_fshader::bind() 
{
	render_ctx->crnt_pixel_shader = ptr;
	render_ctx->d3dContext->PSSetShader(ptr.Get(), nullptr, 0);
}

bool surf_dx_fshader::is_valid() const
{
	return bool(ptr);
}

sstl::sstl_buffer_ptr surf_dx_fshader::dump_binary()
{
	return raw_data;
}

#define offset_of_field( field ) (( (char*)&(((uniforms_layout*)(0))->field))-((char*)0))


surf_dx_shader_program::surf_dx_shader_program(const surf_string& name) : surf_shader_program(name) {
	skeleton_uniforms_size = 0;
}

void surf_dx_shader_program::FlushUniforms() {
	render_ctx->d3dContext->UpdateSubresource(vertex_uniforms.Get(), 0, NULL, &vertex_uniforms_mem, 0, 0);
	render_ctx->d3dContext->UpdateSubresource(pixel_uniforms.Get(), 0, NULL, &pixel_uniforms_mem, 0, 0);
	render_ctx->d3dContext->VSSetConstantBuffers(0, 1, vertex_uniforms.GetAddressOf());
	render_ctx->d3dContext->PSSetConstantBuffers(0, 1, pixel_uniforms.GetAddressOf());
	if (skeleton_uniforms) {
		render_ctx->d3dContext->VSSetConstantBuffers(1, 1, skeleton_uniforms.GetAddressOf());
	}
	if (pixel_custom_uniforms) {
		render_ctx->d3dContext->UpdateSubresource(pixel_custom_uniforms.Get(), 0, NULL, pixel_custom_uniforms_data.data(), 0, 0);
		render_ctx->d3dContext->PSSetConstantBuffers(1, 1, pixel_custom_uniforms.GetAddressOf());
	}
	if (vertex_custom_uniforms) {
		render_ctx->d3dContext->UpdateSubresource(vertex_custom_uniforms.Get(), 0, NULL, vertex_custom_uniforms_data.data(), 0, 0);
		render_ctx->d3dContext->VSSetConstantBuffers(2, 1, vertex_custom_uniforms.GetAddressOf());
	}
}

bool    surf_dx_shader_program::link(const bool force_compile_shader, const surf_vertex_declaration* vdecl) {
	if (!m_fshader || !sstl::static_pointer_cast<surf_dx_fshader>(m_fshader)->is_valid())
		return false;
	if (!m_vshader || !sstl::static_pointer_cast<surf_dx_vshader>(m_vshader)->is_valid())
		return false;

	
	vertex_uniforms.Reset();
	pixel_uniforms.Reset();
	pixel_custom_uniforms.Reset();
	vertex_custom_uniforms.Reset();

	D3D11_BUFFER_DESC constantBufferDesc;
	ZeroMemory(&constantBufferDesc, sizeof(constantBufferDesc));

	constantBufferDesc.ByteWidth = sizeof(vertex_uniforms_layout);
	constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	if (FAILED(render_ctx->d3dDevice->CreateBuffer(
		&constantBufferDesc,
		nullptr,
		vertex_uniforms.GetAddressOf()
		))) {
		return false;
	}
	DX::SetName(vertex_uniforms, (get_name() + "_v_uniforms").c_str());
	constantBufferDesc.ByteWidth = sizeof(pixel_uniforms_layout);
	if (FAILED(render_ctx->d3dDevice->CreateBuffer(
		&constantBufferDesc,
		nullptr,
		pixel_uniforms.GetAddressOf()
		))) {
		return false;
	}
	DX::SetName(pixel_uniforms, (get_name() + "_p_uniforms").c_str());

#ifdef HAS_HLSL_COMPILER
	{
		Microsoft::WRL::ComPtr<ID3D11ShaderReflection> reflect = sstl::static_pointer_cast<surf_dx_fshader>(m_fshader)->reflect;
		if (reflect) {
			ID3D11ShaderReflectionConstantBuffer* constants = reflect->GetConstantBufferByName("CustomPixelUniforms");
			if (constants) {
				D3D11_SHADER_BUFFER_DESC descr = { 0 };
				constants->GetDesc(&descr);
				if (descr.Size != 0) {
					D3D11_BUFFER_DESC constantBufferDesc;
					ZeroMemory(&constantBufferDesc, sizeof(constantBufferDesc));
					constantBufferDesc.ByteWidth = descr.Size;
					constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
					constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;
					pixel_custom_uniforms_data.resize(descr.Size);
					if (FAILED(render_ctx->d3dDevice->CreateBuffer(
						&constantBufferDesc,
						nullptr,
						pixel_custom_uniforms.GetAddressOf()
						))) {
						//return false;
					}
					for (UINT i = 0; i < descr.Variables; ++i) {
						ID3D11ShaderReflectionVariable* var = constants->GetVariableByIndex(i);
						if (var) {
							D3D11_SHADER_VARIABLE_DESC vdesc = { 0 };
							var->GetDesc(&vdesc);
							pixel_custtom_uniform_defs[sstl::djb2_hash(vdesc.Name)] = vdesc;
						}
					}
				}
				
			}
		}
	}
	{
		Microsoft::WRL::ComPtr<ID3D11ShaderReflection> reflect = sstl::static_pointer_cast<surf_dx_vshader>(m_vshader)->reflect;
		if (reflect) {
			ID3D11ShaderReflectionConstantBuffer* constants = reflect->GetConstantBufferByName("CustomVertexUniforms");
			if (constants) {
				D3D11_SHADER_BUFFER_DESC descr = { 0 };
				constants->GetDesc(&descr);
				if (descr.Size != 0) {
					D3D11_BUFFER_DESC constantBufferDesc;
					ZeroMemory(&constantBufferDesc, sizeof(constantBufferDesc));
					constantBufferDesc.ByteWidth = descr.Size;
					constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
					constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;
					vertex_custom_uniforms_data.resize(descr.Size);
					if (FAILED(render_ctx->d3dDevice->CreateBuffer(
						&constantBufferDesc,
						nullptr,
						vertex_custom_uniforms.GetAddressOf()
						))) {
						//return false;
					}
					for (UINT i = 0; i < descr.Variables; ++i) {
						ID3D11ShaderReflectionVariable* var = constants->GetVariableByIndex(i);
						if (var) {
							D3D11_SHADER_VARIABLE_DESC vdesc = { 0 };
							var->GetDesc(&vdesc);
							vertex_custtom_uniform_defs[sstl::djb2_hash(vdesc.Name)] = vdesc;
						}
					}
				}
				
			}
		}
	}
	sstl::static_pointer_cast<surf_dx_vshader>(m_vshader)->reflect.Reset();
	sstl::static_pointer_cast<surf_dx_fshader>(m_fshader)->reflect.Reset();
#endif
	return true;
}

bool    surf_dx_shader_program::resolve_attribute(const surf_string& name) {
	return true;
}

bool    surf_dx_shader_program::resolve_uniform(const surf_string& name) {
	return true;
}

void* surf_dx_shader_program::get_uniform_pos(uint32_t name_hash) {
#ifdef HAS_HLSL_COMPILER
	std::map<uint32_t, D3D11_SHADER_VARIABLE_DESC>::const_iterator it = vertex_custtom_uniform_defs.find(name_hash);
	if (it != vertex_custtom_uniform_defs.end()) {
		return vertex_custom_uniforms_data.data() + it->second.StartOffset;
	}
	it = pixel_custtom_uniform_defs.find(name_hash);
	if (it != pixel_custtom_uniform_defs.end()) {
		return pixel_custom_uniforms_data.data() + it->second.StartOffset;
	}
#endif
	return 0;
}

void    surf_dx_shader_program::not_active_set_texture_slot(const surf_string&, int) {
}
void    surf_dx_shader_program::active_set_texture_slot(uint32_t name_djb2_hash, int) {
}
void    surf_dx_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_point& p) {
	void* pos = get_uniform_pos(name_djb2_hash);
	if (pos) {
		*(static_cast<float*>(pos)+0) = p.x;
		*(static_cast<float*>(pos)+1) = p.y;
	}
}

void    surf_dx_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_vector3& v)  {
	
	if (name_djb2_hash == uniform_names::u_hsl_hash)
	{
		pixel_uniforms_mem.s2.x = v.x;
		pixel_uniforms_mem.s2.y = v.y;
		pixel_uniforms_mem.s2.z = v.z;
	}
	else
	{
		void* pos = get_uniform_pos(name_djb2_hash);
		if (pos) {
			*(static_cast<float*>(pos)+0) = v.x;
			*(static_cast<float*>(pos)+1) = v.y;
			*(static_cast<float*>(pos)+2) = v.z;
		}
	}
}
void    surf_dx_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_vector4& v)  {
	void* pos = get_uniform_pos(name_djb2_hash);
	if (pos) {
		*(static_cast<float*>(pos)+0) = v.x;
		*(static_cast<float*>(pos)+1) = v.y;
		*(static_cast<float*>(pos)+2) = v.z;
		*(static_cast<float*>(pos)+3) = v.w;
	}
}
void    surf_dx_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_color& c) {
	if (name_djb2_hash == surf_material::mat_color_diffuse_hash) {
		::memcpy(vertex_uniforms_mem.mDiffuse, &c, sizeof(float) * 4);
	}
	else if (name_djb2_hash == surf_material::mat_color_ambient_hash) {
		::memcpy(vertex_uniforms_mem.mAmbient, &c, sizeof(float) * 4);
	}
	else {
		void* pos = get_uniform_pos(name_djb2_hash);
		if (pos) {
			*(static_cast<float*>(pos)+0) = c.r;
			*(static_cast<float*>(pos)+1) = c.g;
			*(static_cast<float*>(pos)+2) = c.b;
			*(static_cast<float*>(pos)+3) = c.a;
		}
	}
}

void    surf_dx_shader_program::set_uniform_float(uint32_t name_djb2_hash, float v) 
{
	if (name_djb2_hash == surf_material::mat_value_alphacheck_hash) 
	{
		pixel_uniforms_mem.s1.alphaRef = v;
	}
	else if (name_djb2_hash == uniform_names::gamma_hash)
	{
		pixel_uniforms_mem.s2.gamma = v;
	}
	else
	{
		void* pos = get_uniform_pos(name_djb2_hash);
		if (pos) {
			*(static_cast<float*>(pos)+0) = v;
		}
	}
}

void    surf_dx_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_matrix4x4& m) {
	if (name_djb2_hash == uniform_names::vpMatrix_hash) {
		::memcpy(vertex_uniforms_mem.vpMatrix, m.matrix, sizeof(float) * 4 * 4);
	}
	else {
		void* pos = get_uniform_pos(name_djb2_hash);
		if (pos) {
			::memcpy(pos, m.matrix, sizeof(float) * 4 * 4);
		}
	}
}



void surf_dx_shader_program::set_uniform_a(uint32_t name_djb2_hash, const surf_matrix4x4 &m)
{
	set_uniform(name_djb2_hash, m);
}

void surf_dx_shader_program::set_uniform_a(uint32_t name_djb2_hash, const surf_matrix3x3 &m)
{
	set_uniform(name_djb2_hash, m);
}




/*
void surf_shader_program::set_uniform_matrices_3x4(uint32_t name_djb2_hash, const float *d, size_t amount)
{
	if (!amount) return;
	if (name_djb2_hash == uniform_names::skeleton_hash) {
		if (m_impl->skeleton_buffer_size < amount || !m_impl->skeleton_uniforms) {
			m_impl->skeleton_uniforms.Reset();

			D3D11_BUFFER_DESC constantBufferDesc;
			ZeroMemory(&constantBufferDesc, sizeof(constantBufferDesc));

			constantBufferDesc.ByteWidth = sizeof(float)*3*4*amount;
			constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;
			if (FAILED(render_ctx->d3dDevice->CreateBuffer(
				&constantBufferDesc,
				nullptr,
				m_impl->skeleton_uniforms.GetAddressOf()
				))) {
				return;
			}
			DX::SetName(m_impl->skeleton_uniforms, (get_name() + "_v_skeleton").c_str());
			m_impl->skeleton_buffer_size = amount;
		}
		if (m_impl->skeleton_uniforms) {
			render_ctx->d3dContext->UpdateSubresource(m_impl->skeleton_uniforms.Get(), 0, NULL, d, 0, 0);
		}
	}
}
*/




void    surf_dx_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_matrix3x3& m) {
	if (name_djb2_hash == uniform_names::nMatrix_hash) {
		::memcpy(vertex_uniforms_mem.nMatrix[0], &m.matrix[0 * 3], sizeof(float) * 3);
		::memcpy(vertex_uniforms_mem.nMatrix[1], &m.matrix[1 * 3], sizeof(float) * 3);
		::memcpy(vertex_uniforms_mem.nMatrix[2], &m.matrix[2 * 3], sizeof(float) * 3);
	}
	else {
		void* pos = get_uniform_pos(name_djb2_hash);
		if (pos) {
			::memcpy(pos, m.matrix, sizeof(float) * 3 * 3);
		}
	}
}

void    surf_dx_shader_program::set_uniform_buffer(uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffr, size_t offset, size_t size) {
	if (!skeleton_uniforms || skeleton_uniforms_size < size) {
		skeleton_uniforms_size = ((size + 16 - 1)/16) * 16;

		D3D11_BUFFER_DESC constantBufferDesc;
		ZeroMemory(&constantBufferDesc, sizeof(constantBufferDesc));

		constantBufferDesc.ByteWidth = skeleton_uniforms_size;
		constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;
		if (FAILED(render_ctx->d3dDevice->CreateBuffer(
			&constantBufferDesc,
			nullptr,
			skeleton_uniforms.GetAddressOf()
			))) {
			surf_error() << "failed create skeleton buffer";
			skeleton_uniforms_size = 0;
			return;
		}
		DX::SetName(skeleton_uniforms, (get_name() + "_v_skeleton").c_str());
	}
	if (skeleton_uniforms && skeleton_uniforms_size >= size) {
		BYTE* ptr = reinterpret_cast<BYTE*>(static_cast<surf_dx_ubuffer*>(buffr.get())->m_data.data());
		render_ctx->d3dContext->UpdateSubresource(skeleton_uniforms.Get(), 0, NULL, ptr+offset, 0, 0);
	}
}


/*
void    surf_dx_shader_program::set_uniform_buffer(uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffr, size_t offset, size_t size) {
	sstl_assert((offset % 16) == 0);
	sstl_assert((size % 16) == 0);
	UINT uOffset = (offset / 16);
	UINT uSize = (size / 16);
	size_t constants_offset = uOffset % 16;
	if (constants_offset != 0) {
		uOffset -= constants_offset;
	}
	uSize = ((uSize + constants_offset + 16 - 1) / 16) * 16;
	vertex_uniforms_mem.skeleton_offset = constants_offset;

	surf_dx_ubuffer* ubuffer = static_cast<surf_dx_ubuffer*>(buffr.get());
	render_ctx->d3dContext->VSSetConstantBuffers1(1, 1, ubuffer->m_buffer.GetAddressOf(), &uOffset, &uSize);
}*/

void surf_dx_shader_program::bind() {
	sstl::static_pointer_cast<surf_dx_fshader>(m_fshader)->bind();
	sstl::static_pointer_cast<surf_dx_vshader>(m_vshader)->bind();
}

END_NAMESPACE_SURF_DX

