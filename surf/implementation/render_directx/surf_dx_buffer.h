#ifndef SURF_DX_BUFFER_H_INCLUDED
#define SURF_DX_BUFFER_H_INCLUDED

#include "surf_dx_context.h"
#include "surf/surf_buffer.h"

NAMESPACE_SURF_DX

class surf_dx_vbuffer : public surf_vbuffer {
public:
	Microsoft::WRL::ComPtr<ID3D11Buffer>	m_buffer;
	explicit surf_dx_vbuffer(size_t size, const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer);
	virtual void    set_debug_name(const char* name) override;
};

class surf_dx_ibuffer : public surf_ibuffer {
public:
	Microsoft::WRL::ComPtr<ID3D11Buffer>	m_buffer;
	explicit surf_dx_ibuffer(size_t size,surf_primitives_type prim_type,  const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer);
	virtual void    set_debug_name(const char* name) override;
	void bind();
};

class surf_dx_ubuffer : public surf_uniforms_buffer {
public:
	std::vector<float> m_data;
	explicit surf_dx_ubuffer(size_t size);
	//Microsoft::WRL::ComPtr<ID3D11Buffer>	m_buffer;
	//D3D11_MAPPED_SUBRESOURCE	m_mapped;
	//explicit surf_dx_ubuffer(size_t size, const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer);
	virtual void    set_debug_name(const char* name) override;
	virtual void* lock(bool readonly) override;
	virtual void unlock() override;
};


END_NAMESPACE_SURF_DX

#endif /*SURF_DX_BUFFER_H_INCLUDED*/
