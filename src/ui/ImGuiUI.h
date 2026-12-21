#pragma once
#include <modules/Module.h>

class ImGuiUI : public Module {
    ID3D11Device* device{};
    ID3D11DeviceContext* deviceContext{};
    ID3D11RenderTargetView* renderTargetView{};
    ID3D11Texture2D* backBuffer{};
    static bool enableViewports;
    static float fontSize;
    bool imguiInited{};
    bool visible{};
    bool passThroughMouse{};
    bool wantedToCaptureMouse{};
    bool reinitImGuiNextFrame{};
    bool rebuildFontsNextFrame{};

    void RebuildFonts();
    void Render();
    bool ShouldEnableViewportsConsideringFullScreen(hh::needle::DisplaySwapDevice* swapDevice);

public:
    static ImGuiUI* instance;
    static constexpr unsigned int id = 0x33333333;

    static void InstallHooks();

    ImGuiUI(csl::fnd::IAllocator* allocator);
    virtual ~ImGuiUI();

    virtual unsigned int GetId() const override;
    virtual void Update() override;

    void InitImGui();
    void DeinitImGui();
    void ReinitImGui();

    bool WantCaptureKeyboard();
    bool WantCaptureMouse();
    bool HandleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void Present(hh::needle::ImplDX11::DisplaySwapDeviceDX11* swapDevice);
    void CreateRenderTarget(hh::needle::ImplDX11::DisplaySwapDeviceDX11* swapDevice);
    void CleanupRenderTarget();
    static void SetFontSize(float size);
    static void SetEnableViewports(bool enable);
    void CheckViewportsSwitch(hh::needle::DisplaySwapDevice* swapDevice);
};
