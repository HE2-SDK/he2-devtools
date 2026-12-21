#include "ImGuiUI.h"
#include "Desktop.h"
#include "operation-modes/modes/object-inspection/ObjectInspection.h"
#include <utilities/Helpers.h>
#include <ui/common/icons.h>
#include "fonts/Inter.h"
#include "common/Theme.h"
#include "SettingsManager.h"

#ifdef DEVTOOLS_TARGET_SDK_wars
constexpr size_t appResetAddr = 0x145400300;
constexpr size_t appShutdownAddr = 0x145401AE0;
constexpr size_t wndProcAddr = 0x1406EC680;
constexpr size_t displaySwapDeviceResizeBuffersAddr = 0x14082FD50;
constexpr size_t displaySwapDevicePresentAddr = 0x1463FA880;
constexpr size_t keyboardUpdateAddr = 0x145D51920;
constexpr size_t mouseUpdateAddr = 0x145EFCC00;
constexpr size_t pointingGetTargetAddr = 0x145CC1970;
#endif
#ifdef DEVTOOLS_TARGET_SDK_hite
constexpr size_t appResetAddr = 0x14C356FA0;
constexpr size_t appShutdownAddr = 0x14C33A1B0;
constexpr size_t wndProcAddr = 0x1405F0130;
constexpr size_t displaySwapDeviceResizeBuffersAddr = 0x140957E60;
constexpr size_t displaySwapDevicePresentAddr = 0x140957D40;
constexpr size_t keyboardUpdateAddr = 0x1407CCFB0;
constexpr size_t mouseUpdateAddr = 0x1407CE910;
#endif
#ifdef DEVTOOLS_TARGET_SDK_rangers
constexpr size_t appResetAddr = 0x14FEF16E0;
constexpr size_t appShutdownAddr = 0x14FEE88A0;
constexpr size_t wndProcAddr = 0x140D68F80;
constexpr size_t displaySwapDeviceResizeBuffersAddr = 0x1410FB090;
constexpr size_t displaySwapDevicePresentAddr = 0x1410FAEE0;
constexpr size_t keyboardUpdateAddr = 0x140F22430;
constexpr size_t mouseUpdateAddr = 0x140F16F00;
constexpr size_t pointingGetTargetAddr = 0x140F22F70;
#endif
#ifdef DEVTOOLS_TARGET_SDK_miller
constexpr size_t appResetAddr = 0x145E64E30;
constexpr size_t appShutdownAddr = 0x14F2BF7C0;
constexpr size_t wndProcAddr = 0x140A56B60;
constexpr size_t displaySwapDeviceResizeBuffersAddr = 0x140F09030;
constexpr size_t displaySwapDevicePresentAddr = 0x140F08E60;
constexpr size_t keyboardUpdateAddr = 0x140C0D240;
constexpr size_t mouseUpdateAddr = 0x140C3B030;
#endif

HOOK(LRESULT, __fastcall, WndProcHook, wndProcAddr, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (auto* imGuiUI = ImGuiUI::instance)
	if (imGuiUI->HandleWndProc(hWnd, msg, wParam, lParam))
		return true;

	return originalWndProcHook(hWnd, msg, wParam, lParam);
}

HOOK(bool, __fastcall, DisplaySwapDevice_ResizeBuffers, displaySwapDeviceResizeBuffersAddr, hh::needle::ImplDX11::DisplaySwapDeviceDX11* self, unsigned int* width, unsigned int* height) {
	if (auto* imGuiUI = ImGuiUI::instance) {
		imGuiUI->CleanupRenderTarget();

		auto result = originalDisplaySwapDevice_ResizeBuffers(self, width, height);

		imGuiUI->CreateRenderTarget(self);
		imGuiUI->CheckViewportsSwitch(self);

		return result;
	}

	return originalDisplaySwapDevice_ResizeBuffers(self, width, height);
}

HOOK(bool, __fastcall, DisplaySwapDevice_Present, displaySwapDevicePresentAddr, hh::needle::ImplDX11::DisplaySwapDeviceDX11* self, unsigned int flags) {
	if (auto* imGuiUI = ImGuiUI::instance)
		imGuiUI->Present(self);

	return originalDisplaySwapDevice_Present(self, flags);
}

HOOK(void, __fastcall, KeyboardUpdate, keyboardUpdateAddr, hh::hid::Keyboard* self, float unkParam) {
	if (auto* imGuiUI = ImGuiUI::instance)
	if (imGuiUI->WantCaptureKeyboard())
		return;

	originalKeyboardUpdate(self, unkParam);
}

#ifdef DEVTOOLS_TARGET_SDK_wars
HOOK(void, __fastcall, MouseUpdate, mouseUpdateAddr, hh::hid::MouseWin32* self) {
	if (auto* imGuiUI = ImGuiUI::instance)
	if (imGuiUI->WantCaptureMouse()) {
		hh::hid::Mouse::MouseState tmp = self->state;
		self->UpdateMouseState(tmp);
		self->state.deltaX = 0;
		self->state.deltaY = 0;
		self->state.cursorPosX = tmp.cursorPosX;
		self->state.cursorPosY = tmp.cursorPosY;
		self->state.prevCursorPosX = tmp.cursorPosX;
		self->state.prevCursorPosY = tmp.cursorPosY;
	}
    else {
		originalMouseUpdate(self);
	}
}
#else
HOOK(void, __fastcall, MouseUpdate, mouseUpdateAddr, hh::hid::MouseWin32* self, float unkParam) {
	static bool capturing{};

	if (auto* imGuiUI = ImGuiUI::instance)
	if (imGuiUI->WantCaptureMouse()) {
		self->state.deltaX = 0;
		self->state.deltaY = 0;
		self->deltaX = 0;
		self->deltaY = 0;
		self->prevX = self->absoluteX;
		self->prevY = self->absoluteY;
		capturing = true;
		return;
	}

	originalMouseUpdate(self, unkParam);

	if (capturing) {
		self->state.deltaX = 0;
		self->state.deltaY = 0;
		capturing = false;
	}
}
#endif

#if !defined(DEVTOOLS_TARGET_SDK_miller) && !defined(DEVTOOLS_TARGET_SDK_hite)
HOOK(csl::math::Vector3*, __fastcall, PointingGetTarget, pointingGetTargetAddr, hh::hid::InputDevice* self, csl::math::Vector3* resstr, unsigned int inputId) {
	if (auto* imGuiUI = ImGuiUI::instance)
	if (imGuiUI->WantCaptureMouse()) {
		*resstr = csl::math::Vector3{ 0.0f, 0.0f, 0.0f };
		return resstr;
	}

	return originalPointingGetTarget(self, resstr, inputId);
}
#endif

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

bool ImGuiUI::enableViewports{ false };
float ImGuiUI::fontSize{ 14.0f };
ImGuiUI* ImGuiUI::instance{};

void ImGuiUI::InstallHooks() {
	INSTALL_HOOK(WndProcHook);
	INSTALL_HOOK(DisplaySwapDevice_ResizeBuffers);
	INSTALL_HOOK(DisplaySwapDevice_Present);
	INSTALL_HOOK(KeyboardUpdate);
	INSTALL_HOOK(MouseUpdate);

#if !defined(DEVTOOLS_TARGET_SDK_miller) && !defined(DEVTOOLS_TARGET_SDK_hite)
	INSTALL_HOOK(PointingGetTarget);
#endif
}

bool ImGuiUI::WantCaptureKeyboard() {
	return imguiInited && visible && ImGui::GetIO().WantCaptureKeyboard;
}

bool ImGuiUI::WantCaptureMouse() {
	return imguiInited && visible && ((!passThroughMouse && !ImGui::IsMouseDragging(ImGuiMouseButton_Right)) || ImGui::GetIO().WantCaptureMouse);
}

bool ImGuiUI::HandleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (msg == WM_DESTROY) {
		DeinitImGui();
	}
	if (msg == WM_KEYDOWN && wParam == VK_F8) {
		visible = !visible;
		return true;
	}
	if (msg == WM_KEYDOWN && wParam == VK_F7 && visible) {
		passThroughMouse = !passThroughMouse;
		return true;
	}
	if (imguiInited && visible) {
		if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
			return true;

		if (WantCaptureMouse() && msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST)
			return true;

		if (WantCaptureKeyboard() && msg >= WM_KEYFIRST && msg <= WM_KEYLAST)
			return true;
	}

	return false;
}

void ImGuiUI::Present(hh::needle::ImplDX11::DisplaySwapDeviceDX11* swapDevice) {
	if (imguiInited && visible) {
		bool wantCptMouse{ WantCaptureMouse() };

		//if (wantedToCaptureMouse != wantCptMouse)
			ShowCursor(wantCptMouse);

		wantedToCaptureMouse = wantCptMouse;

		if (!renderTargetView) {
			CreateRenderTarget(swapDevice);
		}

		Render();
	}
}

void ImGuiUI::CreateRenderTarget(hh::needle::ImplDX11::DisplaySwapDeviceDX11* swapDevice) {
	swapDevice->swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
	device->CreateRenderTargetView(backBuffer, nullptr, &renderTargetView);
	backBuffer->Release();
}

void ImGuiUI::CleanupRenderTarget() {
	if (renderTargetView) {
		renderTargetView->Release();
		renderTargetView = nullptr;
	}
}

ImGuiUI::ImGuiUI(csl::fnd::IAllocator* allocator) : Module{ allocator } {
	instance = this;
	Desktop::instance = new (allocator) Desktop{ allocator };
	Desktop::instance->SwitchToOperationMode<ui::operation_modes::modes::object_inspection::ObjectInspection>();
	InitImGui();
}

ImGuiUI::~ImGuiUI() {
	DeinitImGui();
	Desktop::instance->~Desktop();
	Desktop::instance->GetAllocator()->Free(Desktop::instance);
}

void ImGuiUI::InitImGui() {
	if (imguiInited)
		return;

	auto* renderManager = static_cast<hh::gfx::RenderManager*>(hh::gfx::RenderManager::GetInstance());
	auto* renderingEngine = renderManager->GetNeedleResourceDevice();

	device = renderingEngine->GetNativeDevice();

	device->GetImmediateContext(&deviceContext);

	HWND hwnd = reinterpret_cast<HWND>(hh::fw::Application::GetInstance()->frameworkEnvironment->window->hWnd);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImPlot::CreateContext();

	SettingsManager::Init();

	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	if (ShouldEnableViewportsConsideringFullScreen(renderingEngine->GetSupportFX()->swapDevice))
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

	RebuildFonts();

	// Setup Platform/Renderer backends
	ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplDX11_Init(device, deviceContext);

	imguiInited = true;
}

void ImGuiUI::DeinitImGui() {
	if (!imguiInited)
		return;

	imguiInited = false;

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImPlot::DestroyContext();
	ImGui::DestroyContext();
}

void ImGuiUI::ReinitImGui() {
	DeinitImGui();
	InitImGui();
}

void ImGuiUI::RebuildFonts() {
	ImGuiIO& io = ImGui::GetIO();

	ImFontConfig fontConfig{};
	io.Fonts->Clear();

	auto* font = io.Fonts->AddFontFromMemoryCompressedTTF((void*)inter_compressed_data, inter_compressed_size, fontSize, &fontConfig);
	RegisterIconGlyphs(font);
	io.Fonts->Build();
	AddIconTextures();

	if (imguiInited)
		ImGui_ImplDX11_InvalidateDeviceObjects();
}

unsigned int ImGuiUI::GetId() const {
	return id;
}

void ImGuiUI::Update() {

}

void ImGuiUI::Render() {
	if (reinitImGuiNextFrame) {
		ReinitImGui();
		reinitImGuiNextFrame = false;
	}

	if (rebuildFontsNextFrame) {
		RebuildFonts();
		rebuildFontsNextFrame = false;
	}

	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();

	ImGui::NewFrame();
	Desktop::instance->Render();
#ifdef DEVTOOLS_ENABLE_IMGUI_DEMO_WINDOW
	ImGui::ShowDemoWindow();
#endif
#ifdef DEVTOOLS_ENABLE_IMPLOT_DEMO_WINDOW
	ImPlot::ShowDemoWindow();
#endif
	ImGui::Render();

	deviceContext->OMSetRenderTargets(1, &renderTargetView, nullptr);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
}

void ImGuiUI::CheckViewportsSwitch(hh::needle::DisplaySwapDevice* swapDevice) {
	if (!imguiInited)
		return;

	bool shouldEnableViewports = ShouldEnableViewportsConsideringFullScreen(swapDevice);
	bool viewportsEnabled = ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable;

	if (shouldEnableViewports != viewportsEnabled)
		ReinitImGui();
}

void ImGuiUI::SetFontSize(float size) {
	if (fontSize == size)
		return;

	fontSize = size;

	if (instance == nullptr)
		return;

	if (!instance->imguiInited)
		return;

	instance->rebuildFontsNextFrame = true;
}

void ImGuiUI::SetEnableViewports(bool enable) {
	if (enableViewports == enable)
		return;

	enableViewports = enable;

	if (instance == nullptr)
		return;

	if (!instance->imguiInited)
		return;

	instance->reinitImGuiNextFrame = true;
}

bool ImGuiUI::ShouldEnableViewportsConsideringFullScreen(hh::needle::DisplaySwapDevice* swapDevice) {
	return enableViewports && !swapDevice->GetFullScreenState();
}
