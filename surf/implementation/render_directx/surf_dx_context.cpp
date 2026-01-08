#include "surf_dx_context.h"
#include <sqc/sqc_file_api.h>
#include <sqc/sqc_file_data_stream.h>
#include "../lucida_console_regular_8.h"
#include <surf/surf_shader.h>
#include "surf_dx_buffer.h"
#include "surf_dx_shader.h"
#include "surf_3d_camera.h"

#ifdef BUILD_PLATFORM_WSTORE
#include <dxgi1_3.h>
#endif

typedef std::vector<unsigned char> bin_data_t;
bool load_binary_data(const char* file, bin_data_t& d);

NAMESPACE_SURF_DX
    
	const D3D11_INPUT_ELEMENT_DESC vertex_simple::InputElements[vertex_simple::InputElementCount] = {
		{ "POSITION",	0, DXGI_FORMAT_R32G32_FLOAT,    0, 0,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD",   0, DXGI_FORMAT_R32G32_FLOAT,    0, 8,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",      0, DXGI_FORMAT_R8G8B8A8_UNORM,  0, 16,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};

	const D3D11_INPUT_ELEMENT_DESC vertex3d::InputElements[vertex3d::InputElementCount] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};
    
    const D3D11_INPUT_ELEMENT_DESC brushInputElements[4] = {
        { "POSITION",	0, DXGI_FORMAT_R32G32_FLOAT,    0, 0,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",   0, DXGI_FORMAT_R32G32_FLOAT,    0, 8,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",      0, DXGI_FORMAT_R8G8B8A8_UNORM,  0, 16,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",   1, DXGI_FORMAT_R32G32_FLOAT,    1, 0,	D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

	const D3D11_INPUT_ELEMENT_DESC brush3dInputElements[4] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 1, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};
    
    

	dx_context_data::dx_context_data() {
		m_feature_level = 0;
		reset();
	}

	dx_context_data::~dx_context_data() {

	}
    
	void dx_context_data::init_device() {

	}
    
    void dx_context_data::reset() {
        need_init_ = true;
        crnt_batch = 0;
        shadow_draw = false;
        draw_with_brush = false;
        vertexes_data = 0;
		vertexes3d_data = 0;
        tex2coords_data = 0;
		crnt_color[0] = crnt_color[1] = crnt_color[2] = crnt_color[3] = 255.0f;
		prev_color[0] = prev_color[1] = prev_color[2] = prev_color[3] = 255.0f;
		crnt_color_mask = D3D11_COLOR_WRITE_ENABLE_ALL;
		need_rotate_landscape = false;
		draw_to_rt = false;
		rotate_landscape = false;
		stored_vertexes = 0;
		stored_tex2coords = 0;
        offset_vertexes = 0;
        offset_tex2coords = 0;
		used_indices = 0;
		shadow_v_index = 0;
		crnt_clip_enabled = false;
		crnt_cull_enabled = false;
		
        
        crnt_pixel_shader.Reset();
        crnt_input_layout.Reset();
        crnt_vertex_shader.Reset();
		for (int i=0;i<4;++i) {
            crnt_texture_units[i].reset();
			crnt_sampler[i].Reset();
        }
		crnt_alpha_test = false;
		crnt_blend_type = surf_blend_premultiplied;
		blend_enabled = false;
		
		crnt_viewport = 0;
    }

	void dx_context_data::trim() {
#ifdef BUILD_PLATFORM_WSTORE
		Microsoft::WRL::ComPtr<IDXGIDevice3> dxgiDevice;
		d3dDevice.As(&dxgiDevice);

		dxgiDevice->Trim();
#endif
	}
    
    void dx_context_data::begin_frame(const surf::surf_nsize& screen_size,bool) {
        if (need_init_) {
            init();
            need_init_ = false;
        }
        vertexes_data = 0;
		vertexes3d_data = 0;
        tex2coords_data = 0;
        offset_vertexes = 0;
        offset_tex2coords = 0;
        used_indices = 0;
        stored_vertexes = 0;
		LOG_BATCH( "begin frame " << offset_vertexes << "-<" << offset_vertexes );
        stored_tex2coords = 0;
		shadow_v_index = 0;
        
        set_color(surf_color());
        shadow_draw = false;
        draw_with_brush = false;
        crnt_transform = surf_transform();
        crnt_batch = 0;
		crnt_alpha_test = false;
		crnt_clip_enabled = false;
		crnt_clip_rect = surf_rect();
		crnt_cull_enabled = false;

        
		crnt_mode3d = false;
		crnt_batch = 0;

		setup();
    }

	static const float blendFactor[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
    
	void dx_context_data::setup() {
		if (need_init_)
			return;
		crnt_blend_state_hash = 0;

		d3dContext->ClearState();
		d3dContext->GSSetShader(NULL, NULL, 0);

		for (size_t i = 0; i < 4; ++i) {
			crnt_sampler[i].Reset();
			crnt_texture_units[i].reset();
		}

		d3dContext->OMSetRenderTargets(
			1,
			renderTargetView.GetAddressOf(),
			depthStencilView ? depthStencilView.Get() : nullptr
		);

		crnt_renderTargetView = renderTargetView;
		crnt_depthStencilView = depthStencilView;

		d3dContext->VSSetConstantBuffers(0, 1, vertexConstantBuffer.GetAddressOf());
		d3dContext->PSSetConstantBuffers(0, 1, pixelConstantBuffer.GetAddressOf());
		d3dContext->RSSetState(defaultRastState[0][0].Get());

		crnt_depth_state.Reset();
		crnt_rast_state = defaultRastState[0][0];

		SetDepthState(false, false);
		SetAlphaTest(false, 0.0f);
		SetBlendType(surf_blend_premultiplied);
		SetBlendEnabled(false);
		set_color_mask(true, true, true, true);
		update_blend_state();

		crnt_pixel_shader.Reset();
		crnt_input_layout.Reset();
		crnt_vertex_shader.Reset();
		crnt_pixel_shader.Reset();

		SetShader(surf_dx_shader_program_ptr());
		bindBasic();
		ResetMatrix();
	}
    void dx_context_data::ResetMatrix() {
        // Set the rendering viewport to target the entire window.
		surf_nsize window_size = draw_to_rt ? crnt_rt_size : this->window_size;
		CD3D11_VIEWPORT viewport = crnt_viewport ? CD3D11_VIEWPORT(
			crnt_viewport->rect.left(),
			window_size.cy-crnt_viewport->rect.top(),
			crnt_viewport->rect.cx,
			crnt_viewport->rect.cy
			) : CD3D11_VIEWPORT(
                                 0.0f,
                                 0.0f,
								 (need_rotate_landscape && !draw_to_rt) ? window_size.cy : window_size.cx,
								 (need_rotate_landscape && !draw_to_rt) ? window_size.cx : window_size.cy
								 );
        
        set_clip_rect(false,surf_nrect());

		if ((m_feature_level <= D3D_FEATURE_LEVEL_9_3) && (viewport.TopLeftX < 0 || viewport.TopLeftY < 0)) {
			//float o

			float actual_vp_x = viewport.TopLeftX;
			float actual_vp_y = viewport.TopLeftY;
			float actual_vp_w = viewport.Width;
			float actual_vp_h = viewport.Height;

			float dx = (actual_vp_x < 0) ? -actual_vp_x : 0.0f;
			float dy = (actual_vp_y < 0) ? -actual_vp_y : 0.0f;
			viewport.TopLeftX += dx;
			viewport.Width -= dx;
			viewport.TopLeftY += dy;
			viewport.Height -= dy;

			float fix_dx = ((actual_vp_w - viewport.Width) + 2 * (actual_vp_x - viewport.TopLeftX) - 1) / viewport.Width;
			float fix_dy = ((actual_vp_h - viewport.Height) + 2 * (actual_vp_y - viewport.TopLeftY) - 1) / viewport.Height;

			vp_fix_matrix = surf_matrix4x4::translate(fix_dx, -fix_dy, 0.0f) * 
				surf_matrix4x4::scale(actual_vp_w / viewport.Width, actual_vp_h / viewport.Height,1.0f);
		}
		else {
			vp_fix_matrix = surf_matrix4x4::identity;
		}
        
        d3dContext->RSSetViewports(1, &viewport);
        
        crnt_view_matrix = surf_matrix4x4::identity;
        p_matrix = surf_matrix4x4::ortho(0, window_size.cx, 0, window_size.cy,-1.0,1.0);
        update_matrix();
    }
    
    void dx_context_data::end_frame(bool) {
        flush();
        crnt_batch = 0;
    }
    
    
    
    static void load_p_shader(const Microsoft::WRL::ComPtr<ID3D11Device1>& d3dDevice,const char* filename,Microsoft::WRL::ComPtr<ID3D11PixelShader>& ptr) {
        bin_data_t bin_data;
        if (!load_binary_data(filename,bin_data)) {
            sstl_assert(false);
        }
        DX::ThrowIfFailed(
                          d3dDevice->CreatePixelShader(
                                                        &bin_data.front(),
                                                        bin_data.size(),
                                                        nullptr,
                                                        &ptr
                                                        )
                          );
		DX::SetName(ptr, filename);
    }

	static UINT dump_format(DXGI_FORMAT fmt, char* name) {
		char buf[128];
		UINT support = 0;
		if (render_ctx->d3dDevice->CheckFormatSupport(fmt, &support) == S_OK) {
			::snprintf(buf,128,"%s: 0x%08X %s %s %s",name,support,(support&D3D11_FORMAT_SUPPORT_TEXTURE2D)?"tex2d":"no-tex2d",
				(support&D3D11_FORMAT_SUPPORT_SHADER_SAMPLE)?"sample":"no-sample",
				(support&D3D11_FORMAT_SUPPORT_RENDER_TARGET)?"RT":"no-RT");
			surf_info() << buf;
			return support;
		} else {
			surf_info() << name << ": not supported";
		}
		return 0;
	}
    
	static void make_samplers(ID3D11Device1* device, 
		const D3D11_SAMPLER_DESC& descr_, 
		Microsoft::WRL::ComPtr<ID3D11SamplerState>* samplers,
		const char* name) {
		D3D11_SAMPLER_DESC	desc = descr_;
		desc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
		DX::ThrowIfFailed(
		device->CreateSamplerState(&desc, &samplers[0])
			);
		DX::SetName(samplers[0], (surf_string(name) + "_default").c_str());
		desc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
		DX::ThrowIfFailed(
			device->CreateSamplerState(&desc, &samplers[1])
			);
		DX::SetName(samplers[1], (surf_string(name) + "_point").c_str());
		desc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
		DX::ThrowIfFailed(
			device->CreateSamplerState(&desc, &samplers[2])
			);
		DX::SetName(samplers[2], (surf_string(name) + "_mip").c_str());
	}
    void dx_context_data::init() {
        if (!need_init_)
            return;

		sstl_assert(d3dDevice.Get());

		m_feature_level = d3dDevice->GetFeatureLevel();


		need_init_ = false;
		is_4444_rt_unsupported = false;
		is_4444_unsupported = false;
		is_565_unsupported = false;
        
		dump_format(DXGI_FORMAT_B8G8R8A8_UNORM,"DXGI_FORMAT_B8G8R8A8_UNORM");
		dump_format(DXGI_FORMAT_B8G8R8X8_UNORM,"DXGI_FORMAT_B8G8R8X8_UNORM");
		UINT fmt4444 = dump_format(DXGI_FORMAT_B4G4R4A4_UNORM, "DXGI_FORMAT_B4G4R4A4_UNORM"); ;
		if (!fmt4444)
			is_4444_unsupported = true;
		if (!(fmt4444&D3D11_FORMAT_SUPPORT_RENDER_TARGET))
			is_4444_rt_unsupported = true;
		if (!dump_format(DXGI_FORMAT_B5G6R5_UNORM, "DXGI_FORMAT_B5G6R5_UNORM"))
			is_565_unsupported = true;
		dump_format(DXGI_FORMAT_R8_UNORM,"DXGI_FORMAT_R8_UNORM");


        stored_vertexes = 0;
        
        
        bin_data_t bin_data;
        if (!load_binary_data("SimpleVertexShader.cso",bin_data)) {
            sstl_assert(false && "failed load SimpleVertexShader.cso");
        }
        
        DX::ThrowIfFailed(
                          d3dDevice->CreateVertexShader(
                                                        &bin_data.front(),
                                                        bin_data.size(),
                                                        nullptr,
                                                        &simpleVertexShader
                                                        )
                          );
		DX::SetName(simpleVertexShader, "simpleVertexShader");
        DX::ThrowIfFailed(
                          d3dDevice->CreateInputLayout(
                                                       vertex_simple::InputElements,
                                                       vertex_simple::InputElementCount,
                                                       &bin_data.front(),
                                                       bin_data.size(),
                                                       &simpleInputLayout
                                                       )
                          );
		DX::SetName(simpleInputLayout, "simpleInputLayout");
        bin_data.clear();

		if (!load_binary_data("Vertex3DShader.cso", bin_data)) {
			sstl_assert(false && "failed load Vertex3DShader.cso");
		}

		DX::ThrowIfFailed(
			d3dDevice->CreateVertexShader(
			&bin_data.front(),
			bin_data.size(),
			nullptr,
			&vertex3dShader
			)
			);
		DX::SetName(vertex3dShader, "vertex3dShader");
		DX::ThrowIfFailed(
			d3dDevice->CreateInputLayout(
			vertex3d::InputElements,
			vertex3d::InputElementCount,
			&bin_data.front(),
			bin_data.size(),
			&input3dLayout
			)
			);
		DX::SetName(input3dLayout, "input3dLayout");

		bin_data.clear();
		if (!load_binary_data("BrushVertex3DShader.cso", bin_data)) {
			sstl_assert(false && "failed load Vertex3DShader.cso");
		}

		DX::ThrowIfFailed(
			d3dDevice->CreateVertexShader(
			&bin_data.front(),
			bin_data.size(),
			nullptr,
			&vertex3dBrushShader
			)
			);
		DX::SetName(vertex3dBrushShader, "vertex3dBrushShader");
		DX::ThrowIfFailed(
			d3dDevice->CreateInputLayout(
			brush3dInputElements,
			4,
			&bin_data.front(),
			bin_data.size(),
			&input3dBrushLayout
			)
			);
		DX::SetName(input3dBrushLayout, "input3dBrushLayout");

		bin_data.clear();
        if (!load_binary_data("BrushVertexShader.cso",bin_data)) {
            sstl_assert(false);
        }
        
        DX::ThrowIfFailed(
                          d3dDevice->CreateVertexShader(
                                                        &bin_data.front(),
                                                        bin_data.size(),
                                                        nullptr,
                                                        &brushVertexShader
                                                        )
                          );
		DX::SetName(brushVertexShader, "brushVertexShader");
        
        DX::ThrowIfFailed(
                          d3dDevice->CreateInputLayout(
                                                       brushInputElements,
                                                       4,
                                                       &bin_data.front(),
                                                       bin_data.size(),
                                                       &brushInputLayout
                                                       )
                          );
		DX::SetName(brushInputLayout, "brushInputLayout");
        
        load_p_shader(d3dDevice,"SimplePixelShader.cso",simplePixelShader);
		load_p_shader(d3dDevice, "SimplePixelShaderAT.cso", simplePixelShaderAT);
        load_p_shader(d3dDevice,"NoTexPixelShader.cso",noTexPixelShader);
        
        load_p_shader(d3dDevice,"FontPixelShader.cso",fontPixelShader);
		load_p_shader(d3dDevice, "FontPixelShaderAT.cso", fontPixelShaderAT);
       
        load_p_shader(d3dDevice,"BrushPixelShaderMaskAlpha.cso",brushPixelShader[surf_brush_mode_mask_alpha]);
        load_p_shader(d3dDevice,"BrushPixelShaderMultiply.cso",brushPixelShader[surf_brush_mode_multiply]);
        load_p_shader(d3dDevice,"BrushPixelShaderAdditive.cso",brushPixelShader[surf_brush_mode_additive]);
        load_p_shader(d3dDevice,"BrushPixelShaderOverlay.cso",brushPixelShader[surf_brush_mode_overlay]);
        load_p_shader(d3dDevice,"BrushPixelShaderMaskAlphaInv.cso",brushPixelShader[surf_brush_mode_mask_inv_alpha]);
        
		load_p_shader(d3dDevice, "BrushPixelShaderMaskAlphaAT.cso", brushPixelShaderAT[surf_brush_mode_mask_alpha]);
		load_p_shader(d3dDevice, "BrushPixelShaderMultiplyAT.cso", brushPixelShaderAT[surf_brush_mode_multiply]);
		load_p_shader(d3dDevice, "BrushPixelShaderAdditiveAT.cso", brushPixelShaderAT[surf_brush_mode_additive]);
		load_p_shader(d3dDevice, "BrushPixelShaderOverlayAT.cso", brushPixelShaderAT[surf_brush_mode_overlay]);
		load_p_shader(d3dDevice, "BrushPixelShaderMaskAlphaInvAT.cso", brushPixelShaderAT[surf_brush_mode_mask_inv_alpha]);

        D3D11_BUFFER_DESC constantBufferDesc;
        ZeroMemory(&constantBufferDesc, sizeof(constantBufferDesc));
        constantBufferDesc.ByteWidth = sizeof(VertexShaderConstantBuffer);
        constantBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        constantBufferDesc.Usage = D3D11_USAGE_DEFAULT;
        DX::ThrowIfFailed(
                          d3dDevice->CreateBuffer(
                                                  &constantBufferDesc,
                                                  nullptr,
                                                  &vertexConstantBuffer
                                                  )
                          );
		DX::SetName(vertexConstantBuffer, "vertexConstantBuffer");
		constantBufferDesc.ByteWidth = sizeof(PixelShaderConstantBuffer);
		DX::ThrowIfFailed(
			d3dDevice->CreateBuffer(
			&constantBufferDesc,
			nullptr,
			&pixelConstantBuffer
			)
			);
		DX::SetName(pixelConstantBuffer, "pixelConstantBuffer");
        D3D11_BUFFER_DESC indexBufferDesc = { 0 };

		size_t count = MAX_VERTICES * INDEXES_PER_QUAD / VERTEXES_PER_QUAD;
	
        
        indexBufferDesc.ByteWidth = sizeof(short) * count;
        indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
        
        std::vector<short> indices;
        
        indices.reserve(count);
        
        for (short i = 0; i < MAX_VERTICES*VERTEXES_PER_QUAD; i += VERTEXES_PER_QUAD)
        {
            indices.push_back(i);
            indices.push_back(i + 1);
            indices.push_back(i + 2);
            
            indices.push_back(i + 2);
            indices.push_back(i + 1);
            indices.push_back(i + 3);
        }
        
        D3D11_SUBRESOURCE_DATA indexDataDesc = { 0 };
        
        indexDataDesc.pSysMem = &indices.front();
        
        DX::ThrowIfFailed(
                      d3dDevice->CreateBuffer(&indexBufferDesc, &indexDataDesc, &batch_simple.indexBuffer)
                      );
		DX::SetName(batch_simple.indexBuffer, "batch_simple.indexBuffer");
		batch_simple.primitives = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

		/// lines
		count = MAX_VERTICES * 2;
	
        
        indexBufferDesc.ByteWidth = sizeof(short) * count;
		indices.clear();
        indices.reserve(count);
        
        for (short i = 0; i < MAX_VERTICES * 2; i += 2)
        {
            indices.push_back(i);
            indices.push_back(i + 1);
		}
        
        indexDataDesc.pSysMem = &indices.front();
        
        DX::ThrowIfFailed(
			d3dDevice->CreateBuffer(&indexBufferDesc, &indexDataDesc, &batch_line.indexBuffer)
                      );
		DX::SetName(batch_line.indexBuffer, "batch_line.indexBuffer");
		batch_line.primitives = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;

		/// triangles
		count = MAX_VERTICES - 2;


		indexBufferDesc.ByteWidth = sizeof(short) * count;
		indices.clear();
		indices.reserve(count);

		for (short i = 0; i < MAX_VERTICES; i += 3)
		{
			indices.push_back(i);
			indices.push_back(i + 1);
			indices.push_back(i + 2);
		}

		indexDataDesc.pSysMem = &indices.front();

		DX::ThrowIfFailed(
			d3dDevice->CreateBuffer(&indexBufferDesc, &indexDataDesc, &batch_triangles.indexBuffer)
			);
		DX::SetName(batch_triangles.indexBuffer, "batch_triangles.indexBuffer");
		batch_triangles.primitives = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        
        {
            D3D11_BUFFER_DESC vertexBufferDesc = { 0 };
            
            vertexBufferDesc.ByteWidth = sizeof(vertex_simple) * MAX_VERTICES;
            vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
            vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
            vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            
            DX::ThrowIfFailed(
                          d3dDevice->CreateBuffer(&vertexBufferDesc, nullptr, &simpleVertexBuffer)
                          );
			DX::SetName(simpleVertexBuffer, "simpleVertexBuffer");
        }
		{
			D3D11_BUFFER_DESC vertexBufferDesc = { 0 };

			vertexBufferDesc.ByteWidth = sizeof(vertex3d) * MAX_VERTICES;
			vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
			vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
			vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

			DX::ThrowIfFailed(
				d3dDevice->CreateBuffer(&vertexBufferDesc, nullptr, &vertex3dBuffer)
				);
			DX::SetName(vertex3dBuffer, "vertex3dBuffer");
		}
        {
            D3D11_BUFFER_DESC bufferDesc = { 0 };
            
            bufferDesc.ByteWidth = sizeof(float) * 2 * MAX_VERTICES;
            bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
            bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
            bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            
            DX::ThrowIfFailed(
                              d3dDevice->CreateBuffer(&bufferDesc, nullptr, &tex2CoordBuffer)
                              );
			DX::SetName(tex2CoordBuffer, "tex2CoordBuffer");
        }
        
        
        
        D3D11_SAMPLER_DESC desc;
		ZeroMemory(&desc, sizeof(desc));
        
		desc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        
		desc.BorderColor[0] = desc.BorderColor[1] = desc.BorderColor[2] = desc.BorderColor[3] = 0.0f;
        
		desc.MinLOD = -FLT_MAX;
        desc.MaxLOD = FLT_MAX;
		desc.MaxAnisotropy = 1;
        desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        
        {
            desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
            desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
            desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
			make_samplers(d3dDevice.Get(), desc, samplers[0],"default");
        }

        {
            desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
            desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
            desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
			make_samplers(d3dDevice.Get(), desc, samplers[tile_flag_both], "tile");
        }
        {
            desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
            desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
            desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
			make_samplers(d3dDevice.Get(), desc, samplers[tile_flag_horz], "tileH");
       
		}
        {
            desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
            desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
            desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
			make_samplers(d3dDevice.Get(), desc, samplers[tile_flag_vert], "tileV");
            
        }

    
        {
            D3D11_DEPTH_STENCIL_DESC desc;
            ZeroMemory(&desc, sizeof(desc));
            
            desc.DepthEnable = FALSE;
            desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
            desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
            
            desc.StencilEnable = FALSE;
            desc.StencilReadMask = D3D11_DEFAULT_STENCIL_READ_MASK;
            desc.StencilWriteMask = D3D11_DEFAULT_STENCIL_WRITE_MASK;
            
            desc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
            desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
            desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
            desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
            
            desc.BackFace = desc.FrontFace;
            DX::ThrowIfFailed(
                              d3dDevice->CreateDepthStencilState(&desc, depthState[0][0].GetAddressOf())
                              );
			DX::SetName(depthState[0][0], "depthNone");

			desc.DepthEnable = TRUE;
			desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
			desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
			DX::ThrowIfFailed(
				d3dDevice->CreateDepthStencilState(&desc, depthState[1][0].GetAddressOf())
				);
			DX::SetName(depthState[1][0], "depthTest");

			desc.DepthEnable = TRUE;
			desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
			desc.DepthFunc = D3D11_COMPARISON_ALWAYS;
			DX::ThrowIfFailed(
				d3dDevice->CreateDepthStencilState(&desc, depthState[0][1].GetAddressOf())
				);
			DX::SetName(depthState[0][1], "depthWrite");
			
			desc.DepthEnable = TRUE;
			desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
			desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
			DX::ThrowIfFailed(
				d3dDevice->CreateDepthStencilState(&desc, depthState[1][1].GetAddressOf())
				);
			DX::SetName(depthState[1][1], "depthTestWrite");
        }
        {
            D3D11_RASTERIZER_DESC desc;
            ZeroMemory(&desc, sizeof(desc));
            
            desc.CullMode = D3D11_CULL_NONE;
            desc.FillMode = D3D11_FILL_SOLID;
            desc.DepthClipEnable = TRUE;
			desc.MultisampleEnable = FALSE;
			desc.AntialiasedLineEnable = TRUE;
			desc.FrontCounterClockwise = TRUE;
			
            
            DX::ThrowIfFailed(
                              d3dDevice->CreateRasterizerState(&desc, &defaultRastState[0][0])
                              );
			DX::SetName(defaultRastState[0][0], "defaultRastState");
			desc.FrontCounterClockwise = FALSE;
			DX::ThrowIfFailed(
				d3dDevice->CreateRasterizerState(&desc, &defaultRastState[1][0])
				);
			DX::SetName(defaultRastState[1][0], "defaultRastStateRT");
			desc.FrontCounterClockwise = TRUE;
            desc.ScissorEnable = TRUE;
            DX::ThrowIfFailed(
                              d3dDevice->CreateRasterizerState(&desc, &clipRastState[0][0])
                              );
			DX::SetName(clipRastState[0][0], "clipRastState");
			desc.FrontCounterClockwise = FALSE;
			desc.ScissorEnable = TRUE;
			DX::ThrowIfFailed(
				d3dDevice->CreateRasterizerState(&desc, &clipRastState[1][0])
				);
			DX::SetName(clipRastState[1][0], "clipRastStateRT");

			desc.FrontCounterClockwise = TRUE;
			desc.ScissorEnable = FALSE;

			desc.CullMode = D3D11_CULL_BACK;
			DX::ThrowIfFailed(
				d3dDevice->CreateRasterizerState(&desc, &defaultRastState[0][1])
				);
			DX::SetName(defaultRastState[0][1], "defaultRastStateCull");
			desc.FrontCounterClockwise = FALSE;
			DX::ThrowIfFailed(
				d3dDevice->CreateRasterizerState(&desc, &defaultRastState[1][1])
				);
			DX::SetName(defaultRastState[1][1], "defaultRastStateRTCull");
			desc.FrontCounterClockwise = TRUE;
			desc.ScissorEnable = TRUE;
			DX::ThrowIfFailed(
				d3dDevice->CreateRasterizerState(&desc, &clipRastState[0][1])
				);
			DX::SetName(clipRastState[0][1], "clipRastStateCull");
			desc.FrontCounterClockwise = FALSE;
			desc.ScissorEnable = TRUE;
			DX::ThrowIfFailed(
				d3dDevice->CreateRasterizerState(&desc, &clipRastState[1][1])
				);
			DX::SetName(clipRastState[1][1], "clipRastStateRTCull");
        }
        
    }
    
	void dx_context_data::deinit() {
		for (size_t i = 0; i < 4; ++i) {
			crnt_texture_units[i].reset();
			crnt_sampler[i].Reset();
		}
		need_init_ = true;
        
		crnt_i_buffer.Reset();
		crnt_v_buffer.reset();

		crnt_depth_state.Reset();
		crnt_rast_state.Reset();

        simpleVertexBuffer.Reset();
		vertex3dBuffer.Reset();
        vertexConstantBuffer.Reset();
		pixelConstantBuffer.Reset();
        simpleInputLayout.Reset();
		input3dLayout.Reset();
        
        tex2CoordBuffer.Reset();
        
		samplers[0][0].Reset();
		samplers[0][1].Reset();
		samplers[0][2].Reset();

		samplers[1][0].Reset();
		samplers[1][1].Reset();
		samplers[1][2].Reset();

		samplers[2][0].Reset();
		samplers[2][1].Reset();
		samplers[2][2].Reset();

		samplers[3][0].Reset();
		samplers[3][1].Reset();
		samplers[3][2].Reset();
        
        depthState[0][0].Reset();
		depthState[0][1].Reset();
		depthState[1][0].Reset();
		depthState[1][1].Reset();
        
        defaultRastState[0][0].Reset();
		defaultRastState[1][0].Reset();
		clipRastState[0][0].Reset();
		clipRastState[1][0].Reset();
		defaultRastState[0][1].Reset();
		defaultRastState[1][1].Reset();
		clipRastState[0][1].Reset();
		clipRastState[1][1].Reset();


		blend_states.clear();
        
        

		simplePixelShader.Reset();
		simplePixelShaderAT.Reset();
		noTexPixelShader.Reset();
		fontPixelShader.Reset();
		fontPixelShaderAT.Reset();
		simpleVertexShader.Reset();
		vertex3dShader.Reset();
		brushVertexShader.Reset();
        for (size_t i=0;i<ARRAYSIZE(brushPixelShader);++i) {
			brushPixelShader[i].Reset();
			brushPixelShaderAT[i].Reset();
		}
        
        brushInputLayout.Reset();
        
        batch_simple.indexBuffer.Reset();
        batch_line.indexBuffer.Reset();
		debug_texture.reset();

		reset();



		renderTarget = nullptr;
		renderTargetView = nullptr;
		depthStencilView = nullptr;
		crnt_renderTargetView = nullptr;
		crnt_depthStencilView = nullptr;

		d3dContext = nullptr;
		d2dDevice = nullptr;
		d3dDevice = nullptr;
	}

    void dx_context_data::update_matrix( ) {
		
		static const float orientation_p[] = {
			0.0f, -1.0f, 0.0f, 0.0f,
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f};
		static const float orientation_p_r[] = {
			0.0f, 1.0f, 0.0f, 0.0f,
            -1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f};
		const surf_matrix4x4 orientation = 
			(((!draw_to_rt)&&need_rotate_landscape) ? surf_matrix4x4( rotate_landscape ? orientation_p_r : orientation_p ) : surf_matrix4x4::identity)
			* surf_matrix4x4::translate(0, 0, 0.5f)*surf_matrix4x4::scale(1.0f, 1.0f, 0.5f);
       
		
		crnt_vertex_constants_data.vpMatrix = 
			crnt_viewport ? ((orientation * vp_fix_matrix * crnt_viewport->projecton) *
			crnt_viewport->view_matrix) : ((orientation*vp_fix_matrix*p_matrix) * crnt_view_matrix);

		//crnt_vertex_constants_data.vpMatrix = p_matrix * v_matrix;

		d3dContext->UpdateSubresource(
			vertexConstantBuffer.Get(),
			0,
			NULL,
			&crnt_vertex_constants_data,
			0,
			0
			);
		//svp_matrix = p_matrix * v_matrix;
    }
    
    void dx_context_data::clear(const surf::surf_color& clr, bool depth, float depth_val ) {
		flush();
        const float midnightBlue[] = { clr.r, clr.g, clr.b, clr.a };
        d3dContext->ClearRenderTargetView(
			crnt_renderTargetView.Get(),
                                                    midnightBlue
                                                    );
        
        if (depth) {
            clear_depth(depth_val);
        }
    }
    
    void dx_context_data::clear_depth(float depth_val) {
		if (crnt_depthStencilView) {
			d3dContext->ClearDepthStencilView(
				crnt_depthStencilView.Get(),
				D3D11_CLEAR_DEPTH,
				depth_val,
				0
			);
		}

    }
    
    void dx_context_data::EndDrawText() {
        if ( shadow_draw ) {
            /// make shadow
			if (!crnt_batch || stored_vertexes == offset_vertexes) {
				sstl_assert(shadow_v_index==stored_vertexes);
				sstl_assert(stored_vertexes == offset_vertexes);
				LOG_BATCH("EndDrawText skip1");
				return;
			}
			sstl_assert(shadow_v_index<=stored_vertexes);
			sstl_assert(shadow_v_index>=offset_vertexes);
            size_t textVertices = stored_vertexes - shadow_v_index;
            size_t shadowVIndex = shadow_v_index;
			shadow_v_index = stored_vertexes;
			if (!textVertices) {
				LOG_BATCH("EndDrawText skip2");
				return;
			}
			LOG_BATCH( "EndDrawText append " << stored_vertexes << "+" << textVertices );
            stored_vertexes+=textVertices;
			sstl_assert(stored_vertexes<=MAX_VERTICES);
            sstl_assert(vertexes_data);
            vertex_simple* from = static_cast<vertex_simple*>(vertexes_data)+shadowVIndex;
            vertex_simple* to = static_cast<vertex_simple*>(vertexes_data)+shadowVIndex+textVertices;
            
            unsigned char sColor[4] = { shadow_color.r*shadow_color.a*255,
                shadow_color.g*shadow_color.a*255,
                shadow_color.b*shadow_color.a*255,
                shadow_color.a*255};
            for ( size_t i=0;i<textVertices;i++ ) {
                *to = *from;
                from->color[0]=sColor[0];
                from->color[1]=sColor[1];
                from->color[2]=sColor[2];
                from->color[3]=sColor[3];
                from->x+=shadow_offset.cx;
                from->y+=shadow_offset.cy;
                ++from;++to;
            }
            used_indices += INDEXES_PER_QUAD * (textVertices/4);
        } 
		shadow_v_index = stored_vertexes;
    }
    
    void dx_context_data::BeginDrawText() {
		//sstl_assert(shadow_v_index == stored_vertexes);
		shadow_v_index = stored_vertexes;
    }
    
    
	void dx_context_data::SetDepthState(bool test, bool write) {
		const Microsoft::WRL::ComPtr<ID3D11DepthStencilState>& state = depthState[test ? 1 : 0][write ? 1 : 0];
		if (state != crnt_depth_state) {
			flush();
			d3dContext->OMSetDepthStencilState(state.Get(), 0);
			crnt_depth_state = state;
		}
	}
    
    void dx_context_data::SetBlendEnabled(bool enabled) {
		
		blend_enabled = enabled;
		update_blend_state();

    }

	void dx_context_data::update_blend_state() {
		static float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		uint32_t hash = crnt_blend_type;
		hash |= (crnt_color_mask << 4);
		if (blend_enabled)
			hash |= (1 << 9);
		if (hash != crnt_blend_state_hash) {
			flush();
			Microsoft::WRL::ComPtr<ID3D11BlendState1> state = blend_states[hash];
			if (!state) {

				
					D3D11_BLEND_DESC1 desc;
					ZeroMemory(&desc, sizeof(desc));
					desc.AlphaToCoverageEnable = FALSE;
					desc.IndependentBlendEnable = FALSE;
					desc.RenderTarget[0].BlendEnable = blend_enabled;

					desc.RenderTarget[0].SrcBlend = desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_SRC_ALPHA;
					desc.RenderTarget[0].DestBlend = desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
					desc.RenderTarget[0].BlendOp = desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;

					if (crnt_blend_type == surf_blend_premultiplied) {
						desc.RenderTarget[0].SrcBlend = desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
						desc.RenderTarget[0].DestBlend = desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
						desc.RenderTarget[0].BlendOp = desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
					}
					else if (crnt_blend_type == surf_blend_alpha) {
						desc.RenderTarget[0].SrcBlend = desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_SRC_ALPHA;
						desc.RenderTarget[0].DestBlend = desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
						desc.RenderTarget[0].BlendOp = desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
					}
					else if (crnt_blend_type == surf_blend_alpha_additive) {
						desc.RenderTarget[0].SrcBlend = desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_SRC_ALPHA;
						desc.RenderTarget[0].DestBlend = desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
						desc.RenderTarget[0].BlendOp = desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
					}
					else if (crnt_blend_type == surf_blend_disabled) {
						desc.RenderTarget[0].BlendEnable = 0;
					}
					desc.RenderTarget[0].LogicOpEnable = FALSE;
					desc.RenderTarget[0].LogicOp = D3D11_LOGIC_OP_NOOP;
					desc.RenderTarget[0].RenderTargetWriteMask = crnt_color_mask;

					DX::ThrowIfFailed(
						d3dDevice->CreateBlendState1(&desc, state.GetAddressOf())
						);
				
				blend_states[hash] = state;
			}
			d3dContext->OMSetBlendState(state.Get(), blendFactor, 0xFFFFFFFF);
			crnt_blend_state_hash = hash;
		}
	}

	void dx_context_data::SetBlendType(surf_blend_type type) {
		SetBlendEnabled(type != surf_blend_disabled);
		
		if (type == crnt_blend_type)
			return;
		crnt_blend_type = type;
		update_blend_state();
	}

	void dx_context_data::SetAlphaTest(bool enabled, float alphaRef) {
		if (enabled != crnt_alpha_test || (enabled&&(crnt_pixel_constants_data.alphaRef != alphaRef))) {
			flush();

			crnt_alpha_test = enabled;

			if (!crnt_shader) {
				if (crnt_texture_font) {
					SetNoBrush();
					bindFont();
				}
				else {
					bindBasic();
				}
			}
			
			
			
			if (enabled) {
				crnt_pixel_constants_data.alphaRef = alphaRef;
				d3dContext->UpdateSubresource(
					pixelConstantBuffer.Get(),
					0,
					NULL,
					&crnt_pixel_constants_data,
					0,
					0
					);
			}
		}
	}
    
    void dx_context_data::set_clip_rect( bool enabled, const surf_nrect& rect ) {
		endShadow();
		flush();
		Microsoft::WRL::ComPtr<ID3D11RasterizerState> rs = crnt_rast_state;
        if (enabled) {
			
				D3D11_RECT r;
				if (draw_to_rt) {
					r.left = rect.left();
					r.right = rect.right();
					r.top = crnt_rt_size.cy - rect.top();
					r.bottom = crnt_rt_size.cy - rect.bottom();
				} else
				{
					if (!need_rotate_landscape) {
						r.left = rect.left();
						r.right = rect.right();
						r.top = window_size.cy - rect.top();
						r.bottom = window_size.cy - rect.bottom();
					}
					else {
						if (rotate_landscape) {
							r.left = window_size.cy - rect.top();
							r.right = window_size.cy - rect.bottom();
							r.top = window_size.cx - rect.right();
							r.bottom = window_size.cx - rect.left();
						}
						else {
							r.left = rect.bottom();
							r.right = rect.top();
							r.top = rect.x;
							r.bottom = rect.right();
						}
					}
				} 
				
				d3dContext->RSSetScissorRects(1, &r);
				crnt_clip_rect = rect;
			
				rs = clipRastState[0][crnt_cull_enabled ? 1 : 0];
	    } else {
			rs = defaultRastState[0][crnt_cull_enabled ? 1 : 0];
	    }
		crnt_clip_enabled = enabled;
		if (crnt_rast_state != rs) {
			crnt_rast_state = rs;
			d3dContext->RSSetState(crnt_rast_state.Get());
		}
    }
    
	void dx_context_data::SetDrawToRT(bool rt) {
		draw_to_rt = rt;
		set_clip_rect(crnt_clip_enabled, crnt_clip_rect);
	}
	void dx_context_data::SetCullEnabled(bool enabled) {
		if (crnt_cull_enabled != enabled) {
			crnt_cull_enabled = enabled;
			set_clip_rect(crnt_clip_enabled, crnt_clip_rect);
		}
	}
    void dx_context_data::beginShadow( const surf_color& clr, const surf_size& offset) {
//        SetNoBrush();
		if (!shadow_draw) {
			flush();
		}
		shadow_v_index = stored_vertexes;
        shadow_color = clr;
        crnt_transform.transform_notranslate(offset.cx, offset.cy, shadow_offset.cx, shadow_offset.cy);
        shadow_draw = true;
    }

	void dx_context_data::endShadow() {
		shadow_draw = false;
		shadow_v_index = stored_vertexes;
	}

	void dx_context_data::push_shadow()
	{
		prevShadow = shadowInfo(shadow_draw, shadow_color, shadow_offset);
	}
	void dx_context_data::pop_shadow()
	{
		if (prevShadow.draw)
		{
//			SetNoBrush();
			if (!shadow_draw) {
				flush();
			}
			shadow_v_index = stored_vertexes;
			shadow_color = prevShadow.color;
			shadow_offset = prevShadow.offset;
			shadow_draw = true;
		}
		else
		{
			shadow_draw = false;
			shadow_v_index = stored_vertexes;
		}
	}

    
    surf_dx_texture_ptr dx_context_data::GenerateTexture( surf_pixel_format fmt ) {
        //sstl_assert_if_no_main_thread();
        init();
        flush();
         
        surf_dx_texture_ptr tex;
        
        
        if (!tex) tex.reset(new surf_dx_texture(fmt));
        
        return tex;
    }

    static size_t texture_fill_buffer_size = 0;
    static surf_byte* texture_fill_buffer = 0;
    surf_byte*  dx_context_data::GetTextureFillBuffer( size_t size ) {
        if (size > texture_fill_buffer_size) {
            if ( texture_fill_buffer ) {
                delete [] texture_fill_buffer;
                texture_fill_buffer = 0;
            }
            texture_fill_buffer = new surf_byte [ size ];
            std::fill(texture_fill_buffer,texture_fill_buffer+size,surf_byte(0));
            texture_fill_buffer_size = size;
        }
        return texture_fill_buffer;
    }
    
    void dx_context_data::bindFont() {
		if (crnt_shader) return;
		crnt_pixel_shader = crnt_alpha_test ? fontPixelShaderAT : fontPixelShader;
        d3dContext->PSSetShader(crnt_pixel_shader.Get(), nullptr, 0);
        crnt_vertex_shader = simpleVertexShader;
        d3dContext->VSSetShader(crnt_vertex_shader.Get(),nullptr, 0);
		if (crnt_input_layout != simpleInputLayout) {
			d3dContext->IASetInputLayout(simpleInputLayout.Get());
			crnt_input_layout = simpleInputLayout;
		}
    }
    
    void dx_context_data::bindBasic() {
		if (crnt_shader) return;
        if (crnt_texture_units[0]) {
			crnt_pixel_shader = crnt_alpha_test ? simplePixelShaderAT : simplePixelShader;
            d3dContext->PSSetShader(crnt_pixel_shader.Get(), nullptr, 0);
            crnt_vertex_shader = crnt_mode3d ? vertex3dShader : simpleVertexShader;
            d3dContext->VSSetShader(crnt_vertex_shader.Get(),nullptr, 0);
        } else {
            crnt_pixel_shader = noTexPixelShader;
            d3dContext->PSSetShader(crnt_pixel_shader.Get(), nullptr, 0);
			crnt_vertex_shader = crnt_mode3d ? vertex3dShader : simpleVertexShader;
            d3dContext->VSSetShader(crnt_vertex_shader.Get(),nullptr, 0);
        }
		const Microsoft::WRL::ComPtr<ID3D11InputLayout>& inputLayout = crnt_mode3d ? input3dLayout : simpleInputLayout;
		if (crnt_input_layout != inputLayout) {
			d3dContext->IASetInputLayout(inputLayout.Get());
			crnt_input_layout = inputLayout;
		}
    }
    
    void dx_context_data::bindBrush(surf_brush_mode mode) {
		if (crnt_shader) return;
        sstl_assert(size_t(mode)<size_t(surf_brush_mode_custom));
		crnt_pixel_shader = crnt_alpha_test ? brushPixelShaderAT[mode] : brushPixelShader[mode];
		crnt_vertex_shader = crnt_mode3d ? vertex3dBrushShader : brushVertexShader;
        d3dContext->PSSetShader(crnt_pixel_shader.Get(), nullptr, 0);
        d3dContext->VSSetShader(crnt_vertex_shader.Get(),nullptr, 0);
		const Microsoft::WRL::ComPtr<ID3D11InputLayout>& inputLayout = crnt_mode3d ? input3dBrushLayout : brushInputLayout;
		if (crnt_input_layout != inputLayout) {
			d3dContext->IASetInputLayout(inputLayout.Get());
			crnt_input_layout = inputLayout;
		}
		d3dContext->GSSetShader(NULL, NULL, 0);
    }
    
	void dx_context_data::SetShader(const surf::surf_shader_program_ptr& prg) {
		if (prg != crnt_shader) {
			flush();
			if (draw_with_brush) {
				SetNoBrush();
			}
			
			if (!prg) {
				crnt_shader.reset();
				render_ctx->d3dContext->VSSetConstantBuffers(0, 1, vertexConstantBuffer.GetAddressOf());
				render_ctx->d3dContext->PSSetConstantBuffers(0, 1, pixelConstantBuffer.GetAddressOf());
				bindBasic();
			}
			else {
				crnt_shader = sstl::static_pointer_cast<surf_dx_shader_program>(prg);
				crnt_shader->bind();
			}

		}
	}
    
	void dx_context_data::SetTexture(const surf_dx_texture_ptr& tex, bool font, bool premultiplied) {
        
        bool rebind = false;
		if (crnt_texture_units[0] != tex) {
            flush();
            if (tex) {
                tex->bind(0);
            } else {
                surf_dx_texture::bind_zero(0);
            }
            
			rebind = bool(crnt_texture_units[0]) != bool(tex);
			crnt_texture_units[0] = tex;
        }
        if ( font != crnt_texture_font ) {
            rebind = true;
            crnt_texture_font = font;
        }
        if (rebind /*&& inFrame*/) {
            if (font) {
                SetNoBrush();
                bindFont();
            } else {
                bindBasic();
            }
        }
		if (crnt_premultiplied != premultiplied)
		{
			crnt_premultiplied = premultiplied;
			crnt_blend_type = crnt_premultiplied ? surf_blend_premultiplied : surf_blend_alpha;
			update_blend_state();
		}
        
        
	}
    
    void dx_context_data::SetTextureUnit(const surf_dx_texture_ptr& texture, int unit) {
		if (crnt_texture_units[unit] != texture) {
			flush();
			if (texture) {
				texture->bind(unit);
			}
			else {
				surf_dx_texture::bind_zero(unit);
			}
			crnt_texture_units[unit] = texture;
		}
    }

	void dx_context_data::SetIBuffer(const Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) {
		if (crnt_i_buffer != buffer) {
			flush();
			crnt_i_buffer = buffer;
			d3dContext->IASetIndexBuffer(buffer.Get(), DXGI_FORMAT_R16_UINT, 0);
		}
	}

	void dx_context_data::SetVBuffer(const surf_vbuffer_ptr& buffer) {
		if (crnt_v_buffer != buffer) {
			flush();
			crnt_v_buffer = sstl::static_pointer_cast<surf_dx_vbuffer>(buffer);
			Microsoft::WRL::ComPtr<ID3D11Buffer> dxbuff = crnt_v_buffer->m_buffer;
			UINT stride = buffer->get_declaration().vsize;
			UINT offset = 0;
			d3dContext->IASetVertexBuffers(0, 1, dxbuff.GetAddressOf(), &stride, &offset);
		}
	}

	static const DXGI_FORMAT float_formats[] = {
		DXGI_FORMAT_R32_FLOAT,
		DXGI_FORMAT_R32G32_FLOAT,
		DXGI_FORMAT_R32G32B32_FLOAT,
		DXGI_FORMAT_R32G32B32A32_FLOAT
	};
	static bool fill_descr(D3D11_INPUT_ELEMENT_DESC& descr, const surf_vertex_declaration::component* comp) {
		descr.SemanticIndex = 0;
		if (comp->type == surf_vertex_declaration::component::type_float) {
			if (comp->amount >= 1 && comp->amount <= 4){
				descr.Format = float_formats[comp->amount - 1];
			}
			else {
				sstl_assert(false && "unexpected");
				return false;
			}
		}
		else if (comp->type == surf_vertex_declaration::component::type_byte) {
			if (comp->amount == 4) {
				descr.Format = DXGI_FORMAT_R8G8B8A8_UINT;
			}
			else {
				sstl_assert(false && "unexpected");
				return false;
			}
		}
		else {
			sstl_assert(false && "unimplemented");
		}
		
		descr.InputSlot = 0;
		descr.AlignedByteOffset = comp->offset;
		descr.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
		descr.InstanceDataStepRate = 0;
		return true;
	}

	bool dx_context_data::ResolveLayout() {
		if (!crnt_shader)
			return false;
		surf_dx_vshader* shader = static_cast<surf_dx_vshader*>(crnt_shader->get_vshader().get());
		if (!shader->layout) {

			if (!crnt_v_buffer) {
				const D3D11_INPUT_ELEMENT_DESC *descr = 0;
				size_t count = 0;
				if (crnt_mode3d) {
					if (tex2coords_data) {
						descr = brush3dInputElements;
						count = 4;
					}
					else {
						descr = vertex3d::InputElements;
						count = vertex3d::InputElementCount;
					}
				}
				else {
					if (tex2coords_data) {
						descr = brushInputElements;
						count = 4;
					}
					else {
						descr = vertex_simple::InputElements;
						count = vertex_simple::InputElementCount;
					}
				}
				//shader->layout = crnt_mode3d ? (tex2coords_data ? input3dBrushLayout : input3dLayout
				//	) :
				//	(tex2coords_data ? brushInputLayout : simpleInputLayout);
				sstl_assert(shader->raw_data);
				if (FAILED(d3dDevice->CreateInputLayout(
					descr,
					count,
					shader->raw_data->data(),
					shader->raw_data->size(),
					shader->layout.GetAddressOf()
				))) {
					sstl_assert(false);
					return false;
				}
			}
			else {

				D3D11_INPUT_ELEMENT_DESC descr[8];
				UINT cnt = 0;
				const surf_vertex_declaration::component* comp = crnt_v_buffer->get_declaration().get_component("vPosition");
				if (comp) {
					descr[cnt].SemanticName = "POSITION";
					surf_info() << "create input layout POSITION " << comp->amount;
					if (!fill_descr(descr[cnt], comp))
						return false;
					++cnt;
				}
				else {
					int x = 1;
				}
				comp = crnt_v_buffer->get_declaration().get_component("vNormal");
				if (comp) {
					descr[cnt].SemanticName = "NORMAL";

					if (!fill_descr(descr[cnt], comp))
						return false;
					++cnt;
				}
				comp = crnt_v_buffer->get_declaration().get_component("vTexCoord");
				if (comp) {
					descr[cnt].SemanticName = "TEXCOORD";

					if (!fill_descr(descr[cnt], comp))
						return false;
					++cnt;
				}
				comp = crnt_v_buffer->get_declaration().get_component("vBoneWeights");
				if (comp) {
					descr[cnt].SemanticName = "BLENDWEIGHT";

					if (!fill_descr(descr[cnt], comp))
						return false;
					++cnt;
				}
				comp = crnt_v_buffer->get_declaration().get_component("vBoneIndex");
				if (comp) {
					descr[cnt].SemanticName = "BLENDINDICES";

					if (!fill_descr(descr[cnt], comp))
						return false;
					++cnt;
				}
				sstl_assert(shader->raw_data);
				if (FAILED(d3dDevice->CreateInputLayout(
					descr,
					cnt,
					shader->raw_data->data(),
					shader->raw_data->size(),
					shader->layout.GetAddressOf()
					))) {
					sstl_assert(false);
					return false;
				}
			}
		}
		if (crnt_input_layout != shader->layout) {
			d3dContext->IASetInputLayout(shader->layout.Get());
			crnt_input_layout = shader->layout;
		}
		return true;
	}

    void dx_context_data::DrawDebugText() {
        sstl_assert(!need_init_);
		endShadow();
        {
            if (!debug_texture)
            {
				debug_texture = GenerateTexture(surf::surf_pixel_format_rgba8);
                
                if (!debug_texture) return;
                
                SetTexture(debug_texture, false);
                
                debug_texture->allocate( lucida_console_regular_8_width, lucida_console_regular_8_height,
					(unsigned char*) lucida_console_regular_8_data);
            }
            SetTexture(debug_texture, false);
        }
    }
    

    void dx_context_data::flush_impl(bool overflow) {
       if (!crnt_batch || (stored_vertexes == offset_vertexes)) {
			if (overflow && (offset_vertexes > 0)) {
				LOG_BATCH("flush reset" << offset_vertexes << "-<" << stored_vertexes);
				//sstl_assert(stored_tex2coords == offset_tex2coords || stored_tex2coords == 0);
				if (vertexes_data) {
					d3dContext->Unmap(simpleVertexBuffer.Get(), 0);
					vertexes_data = 0;
				}
				if (vertexes3d_data) {
					d3dContext->Unmap(vertex3dBuffer.Get(), 0);
					vertexes3d_data = 0;
				}
				if (stored_tex2coords == offset_tex2coords || stored_tex2coords == 0) {
					if (tex2coords_data) {
						d3dContext->Unmap(tex2CoordBuffer.Get(), 0);
						tex2coords_data = 0;
					}
					offset_tex2coords = 0;
					stored_tex2coords = 0;
				}
				
				offset_vertexes = 0;
				stored_vertexes = 0;
				shadow_v_index = 0;
				
			}
			return;
		}
		
		sstl_assert(!(shadow_draw && (shadow_v_index!=stored_vertexes)));

		size_t vsize = crnt_mode3d ? vertex3d_size : vertex_size;

		UINT vertexStrides[2] = { vsize, 0 };
		UINT vertexOffsets[2] = { offset_vertexes*vsize, 0 };
		ID3D11Buffer* vertexBuffers[2] = { crnt_mode3d ? vertex3dBuffer.Get() : simpleVertexBuffer.Get(), 0 };
        
		d3dContext->Unmap(vertexBuffers[0], 0);
        vertexes_data = 0;
		vertexes3d_data = 0;
        
        UINT numVertexBuffers = 1;
        
		surf_string shader_name;

		if (crnt_shader) {
			ResolveLayout();
			crnt_shader->set_uniform(uniform_names::vpMatrix_hash, crnt_vertex_constants_data.vpMatrix);
			crnt_shader->FlushUniforms();
			shader_name = crnt_shader->dump_name();
		}
		else {
			if (!crnt_vertex_shader && !crnt_pixel_shader) {
				sstl_assert(false);
				return;
			}
			shader_name = "builtin";
		}

        // Set the vertex and index buffer.
       
        if (tex2coords_data) {
			

			sstl_assert((stored_tex2coords-offset_tex2coords)
				== (stored_vertexes-offset_vertexes)*2);
            vertexBuffers[1] = tex2CoordBuffer.Get();
            vertexStrides[1] = sizeof(float)*2;
            vertexOffsets[1] = offset_tex2coords * sizeof(float);
			d3dContext->Unmap(vertexBuffers[1], 0);
            tex2coords_data = 0;

			/*if (!crnt_shader) {
				sstl_assert(crnt_input_layout == input3dBrushLayout || crnt_input_layout == brushInputLayout);
			}*/

            numVertexBuffers = 2;
        } else {
			
        }
        d3dContext->IASetVertexBuffers(0, numVertexBuffers, vertexBuffers, vertexStrides, vertexOffsets);
        d3dContext->IASetIndexBuffer(crnt_batch->indexBuffer.Get(), DXGI_FORMAT_R16_UINT, 0);

        UINT startIndex = (UINT)0;
        UINT indexCount = (UINT)used_indices;
        
        
        used_indices = 0;
        
        crnt_batch = 0;
        
		if (!overflow && stored_vertexes!=MAX_VERTICES) {
			LOG_BATCH("flush " << offset_vertexes << "-<" << stored_vertexes << " " << (tex2coords_data?"2tex":"1tex") << " " 
				<< (crnt_texture_units[0] ? "t" : "-") << " " << (crnt_texture_units[1] ? "t" : "-") << " " << shader_name);
			offset_vertexes = stored_vertexes;
		} else {
			LOG_BATCH("flush " << 0 << "-<" << offset_vertexes << " " << (tex2coords_data ? "2tex" : "1tex") << " "
				<< (crnt_texture_units[0] ? "t" : "-") << " " << (crnt_texture_units[1] ? "t" : "-") << " " << shader_name);
		    offset_vertexes = 0;
            stored_vertexes = 0;
        }
		if (!overflow && stored_tex2coords!=MAX_VERTICES*2) {
		    offset_tex2coords = stored_tex2coords;
        } else {
			offset_tex2coords = 0;
            stored_tex2coords = 0;
		}
		shadow_v_index = offset_vertexes;

		#ifdef DEBUG_DX
		Microsoft::WRL::ComPtr<ID3D11Debug> debug;
		d3dDevice.As(&debug);
		if (debug) {
			if (debug->ValidateContext(d3dContext.Get()) != 0) {
				__debugbreak();
			}
		}
		#endif
		d3dContext->DrawIndexed(indexCount, startIndex, 0);


		//d3dContext->Flush();
	}
    vertex_simple* dx_context_data::map_vertexes() {
		if (vertexes_data) return vertexes_data;
		// Lock the vertex buffer.
        D3D11_MAP mapType = offset_vertexes == 0 ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE;
        
		D3D11_MAPPED_SUBRESOURCE mappedBuffer = { 0 };
            
            DX::ThrowIfFailed(
                          d3dContext->Map(simpleVertexBuffer.Get(), 0, mapType, 0, &mappedBuffer)
                          );
            vertexes_data = static_cast<vertex_simple*>(mappedBuffer.pData);
        return vertexes_data;
	}
	vertex3d* dx_context_data::map_vertexes3d() {
		if (vertexes3d_data) return vertexes3d_data;
		// Lock the vertex buffer.
		D3D11_MAP mapType = offset_vertexes == 0 ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE;

		D3D11_MAPPED_SUBRESOURCE mappedBuffer = { 0 };

		DX::ThrowIfFailed(
			d3dContext->Map(vertex3dBuffer.Get(), 0, mapType, 0, &mappedBuffer)
			);
		vertexes3d_data = static_cast<vertex3d*>(mappedBuffer.pData);
		return vertexes3d_data;
	}
    float* dx_context_data::map_tex2coords() {
        if (tex2coords_data) return tex2coords_data;
        // Lock the vertex buffer.
        D3D11_MAP mapType = offset_tex2coords == 0 ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE;
        
		D3D11_MAPPED_SUBRESOURCE mappedBuffer = { 0 };
        
        DX::ThrowIfFailed(
                          d3dContext->Map(tex2CoordBuffer.Get(), 0, mapType, 0, &mappedBuffer)
                          );
        tex2coords_data = static_cast<float*>(mappedBuffer.pData);
		return tex2coords_data;
    }
	void dx_context_data::reset_to_2d() {
		crnt_i_buffer.Reset();
		crnt_v_buffer.reset();
		/*
		if (crnt_mode3d) {
			flush_impl(true);
			crnt_mode3d = false;
			if (crnt_texture_font) {
				bindFont();
			}
			else {
				if (draw_with_brush) {
					bindBrush(brush_mode);
				}
				else {
					bindBasic();
				}
			}
		}*/
	}
	bool dx_context_data::begin_batch( batch_data* data , size_t num_vertexes,bool mode3d) {
		

		if (mode3d != crnt_mode3d) {
			flush_impl(true);
			crnt_mode3d = mode3d;
			if (crnt_texture_font) {
				bindFont();
			}
			else {
				if (draw_with_brush) {
					bindBrush(brush_mode);
				}
				else {
					bindBasic();
				}
			}
		}
		LOG_BATCH("begin batch " << offset_vertexes << "->" << stored_vertexes <<  "+" << num_vertexes);
        bool overflow = (stored_vertexes + num_vertexes)>MAX_VERTICES;
        if (data != crnt_batch || overflow) {
            flush_impl(overflow);
            
            crnt_batch = data;
            
            d3dContext->IASetPrimitiveTopology(crnt_batch->primitives);

            //XMMATRIX transformMatrix = mTransformMatrix * GetViewportTransform(deviceContext);
            //mContextResources->constantBuffer.SetData(deviceContext, transformMatrix);
            
            return true;
        }
        return false;
    }
    
    
    void dx_context_data::SetBrushMode(const float* coordinates, const surf_dx_texture_ptr& tex, surf_brush_mode mode , bool npot) {
     
		bool overflow = (stored_vertexes + VERTEXES_PER_QUAD)>MAX_VERTICES;

		if (!draw_with_brush || (brush_mode != mode) || (tex != brush_texture) || overflow) {
			flush_impl(overflow);
        }
        
        if (tex!=brush_texture || !draw_with_brush) {

			bool need_tiling = !npot;
            if (npot) {
                for (size_t i =0 ;i<8;++i) {
                    if (coordinates[i]>1.0f) {
                        need_tiling = true;
                        break;
                    }
                }
            }
            if (need_tiling) {
                if (npot) {
                    //surf_error() << "npot texture " << texture_id << " need tiling for use as brush";
                } else {
                    if (tex) {
						tex->set_tile_flags(tile_flag_both);
                    }
                }
            }

			crnt_texture_units[1] = tex;
			if (tex) {
				tex->bind(1);
			}
			else {
				surf_dx_texture::bind_zero(1);
			}
            
            brush_texture = tex;
        }

        if (brush_mode!=mode) {
            bindBrush(mode);
            brush_mode = mode;
        }
        float* data = map_tex2coords();
        for (size_t i=0;i<8;++i) {
            data[stored_tex2coords++]=coordinates[i];
        }
        draw_with_brush = true;
        brush_drawed = false;
    }
    
    void dx_context_data::SetNoBrush() {
        if (draw_with_brush) {
            flush();
            
            crnt_texture_units[1]=surf_dx_texture_ptr();
            surf_dx_texture::bind_zero(1);
            
            bindBasic();
            
            draw_with_brush = false;
            brush_mode = surf_brush_mode_unknown;
            brush_texture = surf_dx_texture_ptr();
        }
    }


	surf_shader_program_ptr dx_context_data::get_shader() const {
		return crnt_shader;
	}

	void dx_context_data::draw_triangles(const surf_texture_ptr& texture, const surf_image_point* points, size_t amount) {
		if (texture) {
			texture->set_tile_flags(tile_flag_none);
		}
		surf_nsize texture_raw_size = texture ? texture->get_size() : surf_nsize(1, 1);
		surf_val iw = 1.0f / texture_raw_size.cx;
		surf_val ih = 1.0f / texture_raw_size.cy;
		const surf_image_point* pnt = points;

		render_ctx->endShadow();
		if (draw_with_brush && brush_drawed) SetNoBrush();
		//
		begin_batch(&batch_triangles, amount, false);


		sstl_assert(amount< MAX_VERTICES);
		sstl_assert((amount % 3) == 0);

		size_t indx = stored_vertexes;
		vertex_simple* vtx = map_vertexes() + indx;
		stored_vertexes += amount;

		for (size_t i = 0; i<amount; ++i) {

			crnt_transform.transform(pnt->dst.x, pnt->dst.y, vtx->x, vtx->y); \
				vtx->tx = pnt->src.x * iw;
			vtx->ty = pnt->src.y * ih;

			const float premul = pnt->color.a;
			vtx->color[0] = pnt->color.r*crnt_color[0] * premul;
			vtx->color[1] = pnt->color.g*crnt_color[1] * premul;
			vtx->color[2] = pnt->color.b*crnt_color[2] * premul;
			vtx->color[3] = crnt_color[3] * premul;

			++pnt;
			++vtx;
		}
		used_indices += amount;

	}

	void dx_context_data::set_projection_matrix(const surf_matrix4x4& m) {
		flush();
		p_matrix = m;
		update_matrix();
	}

	void dx_context_data::set_view_matrix(const surf_matrix4x4& m) {
		flush();
		crnt_view_matrix = m;
		update_matrix();
	}

	void dx_context_data::draw_debug_rect(const surf_point& pos, const surf_size& size, const surf_color& clr) 
	{
		/*push_color();
		set_color(clr);

		std::vector<surf::surf_vector2> data1;
		data1.push_back(surf::surf_vector2(pos.x, pos.y));
		data1.push_back(surf::surf_vector2(pos.x, pos.y+size.cy));
		draw_lines(data1);

		std::vector<surf::surf_vector2> data2;
		data2.push_back(surf::surf_vector2(pos.x, pos.y + size.cy));
		data2.push_back(surf::surf_vector2(pos.x+size.cx, pos.y+size.cy));
		draw_lines(data2);
		
		std::vector<surf::surf_vector2> data3;
		data3.push_back(surf::surf_vector2(pos.x + size.cx, pos.y + size.cy));
		data3.push_back(surf::surf_vector2(pos.x + size.cx, pos.y));
		draw_lines(data3);

		std::vector<surf::surf_vector2> data4;
		data4.push_back(surf::surf_vector2(pos.x + size.cx, pos.y));
		data4.push_back(surf::surf_vector2(pos.x, pos.y));
		draw_lines(data4);
		pop_color();
		*/

		/*
		push_color();
		set_color(clr);

		render_ctx->endText();
		SetNoBrush();
		SetTexture(surf_dx_texture_ptr(), false);
		
		size_t amount = 2;

		begin_batch(&batch_line, amount, false);

		if (stored_vertexes + amount > MAX_VERTICES) flush_impl(true);


		size_t indx = stored_vertexes;
		
		stored_vertexes += amount;
		vertex_simple* vtx = map_vertexes() + indx;
		
		crnt_transform.transform(pos.x, pos.y, vtx->x, vtx->y);
		COPY_COLOR;
		++vtx;

		crnt_transform.transform(pos.x+size.cx, pos.y+size.cy, vtx->x, vtx->y);
		COPY_COLOR;
		++vtx;
		
		used_indices += amount;

		pop_color();
		*/
	}

	void dx_context_data::set_line_width(float w) {

	}

	void dx_context_data::set_polygon_offset(surf_val factor, surf_val units) {

	}

	void dx_context_data::set_color_mask(bool red, bool green, bool blue, bool alpha) {
		flush();
		
		unsigned mask = (red ? D3D11_COLOR_WRITE_ENABLE_RED : 0) 
			| (green ? D3D11_COLOR_WRITE_ENABLE_GREEN : 0) 
			| (blue ? D3D11_COLOR_WRITE_ENABLE_BLUE : 0) 
			| (alpha ? D3D11_COLOR_WRITE_ENABLE_ALPHA : 0);
		
		if (mask!=crnt_color_mask) {
			flush();
			crnt_color_mask = mask;
			update_blend_state();
		}
	}

	void dx_context_data::set_viewport(const surf_viewport* view_port) {
		flush();
		this->crnt_viewport = view_port;
		ResetMatrix();
	}

END_NAMESPACE_SURF_DX