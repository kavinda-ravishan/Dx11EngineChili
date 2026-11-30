#include <DX3D/Core/WinSwitches.hpp>
#include <DX3D/Window/ImGUI/imgui_impl_dx11.h>
#include <DX3D/Window/ImGUI/imgui_impl_win32.h>

#include <DX3D/Core/ConditionalNoexcept.hpp>
#include <DX3D/Graphics/GraphicsLogUtils.hpp>
#include <DX3D/Graphics/DepthStencil.hpp>
#include <DX3D/Graphics/Graphics.hpp>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "D3DCompiler.lib")

#define NEW_FLIP_MODE

dx3d::Graphics::Graphics(const GraphicsDesc& desc) 
: Base(desc.base), _window_size(desc.window_size) {
	DX3DLogInfo("Initializing Graphics");

	DXGI_SWAP_CHAIN_DESC swap_chain_desc{};

	swap_chain_desc.BufferDesc.Height = std::max(1, _window_size.height);
	swap_chain_desc.BufferDesc.Width = std::max(1, _window_size.width);
	swap_chain_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swap_chain_desc.BufferDesc.RefreshRate.Numerator = 0;
	swap_chain_desc.BufferDesc.RefreshRate.Denominator = 0;
	swap_chain_desc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	swap_chain_desc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	swap_chain_desc.SampleDesc.Count = 1;
	swap_chain_desc.SampleDesc.Quality = 0;
	swap_chain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
#ifdef NEW_FLIP_MODE
	swap_chain_desc.BufferCount = 2;
	swap_chain_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
#else // NEW_FLIP_MODE
	swap_chain_desc.BufferCount = 1;
	swap_chain_desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
#endif // NEW_FLIP_MODE
	swap_chain_desc.OutputWindow = static_cast<HWND>(desc.win_handle);
	swap_chain_desc.Windowed = TRUE;
	swap_chain_desc.Flags = 0;

	UINT create_device_flags{};

	D3D_FEATURE_LEVEL feature_levels_requested[] = {
		 D3D_FEATURE_LEVEL_11_1,
		 D3D_FEATURE_LEVEL_11_0,
		 D3D_FEATURE_LEVEL_10_1,
		 D3D_FEATURE_LEVEL_10_0,
		 D3D_FEATURE_LEVEL_9_3,
		 D3D_FEATURE_LEVEL_9_2,
		 D3D_FEATURE_LEVEL_9_1
	};

	D3D_FEATURE_LEVEL feature_levels{};

#ifndef NDEBUG
	create_device_flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif // NDEBUG

	DX3DGraphicsLogThrowOnFail(
		D3D11CreateDeviceAndSwapChain(
			nullptr,
			D3D_DRIVER_TYPE_HARDWARE,
			nullptr,
			create_device_flags,
			feature_levels_requested,
			ARRAYSIZE(feature_levels_requested),
			D3D11_SDK_VERSION,
			&swap_chain_desc,
			&_swap_chain,
			&_device,
			&feature_levels,
			&_context
		),
		"Failed to create D3D11 device, swap chain and context"
	);

	switch (feature_levels) {
		case D3D_FEATURE_LEVEL_11_1: DX3DLogInfo("Feature Level: 11.1"); break;
		case D3D_FEATURE_LEVEL_11_0: DX3DLogInfo("Feature Level: 11.0"); break;
		case D3D_FEATURE_LEVEL_10_1: DX3DLogInfo("Feature Level: 10.1"); break;
		case D3D_FEATURE_LEVEL_10_0: DX3DLogInfo("Feature Level: 10.0"); break;
		case D3D_FEATURE_LEVEL_9_3:  DX3DLogInfo("Feature Level: 9.3"); break;
		case D3D_FEATURE_LEVEL_9_2:  DX3DLogInfo("Feature Level: 9.2"); break;
		case D3D_FEATURE_LEVEL_9_1:  DX3DLogInfo("Feature Level: 9.1"); break;
		default: DX3DLogInfo("Unknown Feature Level"); break;
	}

#ifndef NDEBUG
	Microsoft::WRL::ComPtr<ID3D11InfoQueue> info_queue;

	DX3DGraphicsLogThrowOnFail(
		_device->QueryInterface(IID_PPV_ARGS(&info_queue)), 
		"Failed to query info-queue"
	);
	
	info_queue->SetBreakOnSeverity(
		D3D11_MESSAGE_SEVERITY_WARNING,
		TRUE);

	info_queue->SetBreakOnSeverity(
		D3D11_MESSAGE_SEVERITY_ERROR,
		TRUE);

	info_queue->SetBreakOnSeverity(
		D3D11_MESSAGE_SEVERITY_CORRUPTION,
		TRUE);
#endif // NDEBUG

	Microsoft::WRL::ComPtr<ID3D11Resource> back_buffer{};
	DX3DGraphicsLogThrowOnFail(
		_swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer)),
		"Failed to get back buffer"
	);

	DX3DGraphicsLogThrowOnFail(
		_device->CreateRenderTargetView(back_buffer.Get(), nullptr, &_target_view),
		"Failed to create render target view"
	);

	// init imgui d3d impl
	ImGui_ImplDX11_Init(_device.Get(), _context.Get());
}

dx3d::Graphics::~Graphics() {
	DX3DLogInfo("Destroying Graphics");
	ImGui_ImplDX11_Shutdown();
}

void dx3d::Graphics::EndFrame() {
	if (_imgui_enabled) {
		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	}

	// Change this logic in EndFrame:
	HRESULT hr{};
	if (FAILED(hr = _swap_chain->Present(1u, 0u))) {
		if (hr == DXGI_ERROR_DEVICE_REMOVED) {
			DX3DGraphicsLogThrowOnFail(_device->GetDeviceRemovedReason(), "Device Removed");
		}
		else {
			DX3DGraphicsLogThrowOnFail(hr, "Failed the Present call");
		}
	}
}

void dx3d::Graphics::BeginFrame(float red, float green, float blue) noexcept {
#ifdef NEW_FLIP_MODE
	_context->OMSetRenderTargets(1u, _target_view.GetAddressOf(), _depth_stencil_view.Get());
#endif // NEW_FLIP_MODE
	
	if (_imgui_enabled) {
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();
	}

	const float color[] = { red, green, blue, 1.0f };
	_context->ClearRenderTargetView(_target_view.Get(), color);
}

void dx3d::Graphics::DrawIndexed(UINT count) noxnd {
	_context->DrawIndexed(count, 0u, 0u);
}

void dx3d::Graphics::BindSwapBuffer() noexcept {
	_context->OMSetRenderTargets(1u, _target_view.GetAddressOf(), nullptr);

	// configure viewport
	D3D11_VIEWPORT vp;
	vp.Width = (float)_window_size.width;
	vp.Height = (float)_window_size.height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	vp.TopLeftX = 0.0f;
	vp.TopLeftY = 0.0f;
	_context->RSSetViewports(1u, &vp);
}

void dx3d::Graphics::BindSwapBuffer(const dx3d::DepthStencil& ds) noexcept {
	_context->OMSetRenderTargets(1u, _target_view.GetAddressOf(), ds._depth_stencil_view.Get());

	// configure viewport
	D3D11_VIEWPORT vp;
	vp.Width = (float)_window_size.width;
	vp.Height = (float)_window_size.height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	vp.TopLeftX = 0.0f;
	vp.TopLeftY = 0.0f;
	_context->RSSetViewports(1u, &vp);
}

uint32_t dx3d::Graphics::GetWidth() const noexcept {
	return _window_size.width;
}

uint32_t dx3d::Graphics::GetHeight() const noexcept {
	return _window_size.height;
}

void dx3d::Graphics::SetProjection(DirectX::FXMMATRIX projection) noexcept {
	_projection = projection;
}

DirectX::XMMATRIX dx3d::Graphics::GetProjection() const noexcept {
	return _projection;
}

void dx3d::Graphics::SetCamera(DirectX::FXMMATRIX camera) noexcept {
	_camera = camera;
}

DirectX::XMMATRIX dx3d::Graphics::GetCamera() const noexcept {
	return _camera;
}

void dx3d::Graphics::EnableImgui() noexcept {
	_imgui_enabled = true;
}

void dx3d::Graphics::DisableImgui() noexcept {
	_imgui_enabled = false;
}

const bool& dx3d::Graphics::IsImguiEnabled() const noexcept {
	return _imgui_enabled;
}
