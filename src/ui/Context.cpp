#include "Context.h"
#include <debug-rendering/DebugRenderingSystem.h>
#include <resources/ReloadManager.h>
#include <resources/ManagedMemoryRegistry.h>
#ifndef DEVTOOLS_TARGET_SDK_hite
#include <modules/PhotoMode.h>
#endif
#include <api/API.h>
#include "input/Input.h"
#include "ImGuiUI.h"

bool Context::inited = false;
bool Context::enableApi = false;
char Context::apiHost[] = "127.0.0.1";
unsigned short Context::apiPort = 7007;
csl::fnd::IAllocator* Context::allocator = nullptr;
csl::ut::MoveArray<hh::fnd::Reference<Module>> Context::modules{};

#ifdef DEVTOOLS_TARGET_SDK_wars
constexpr size_t appResetAddr = 0x145400300;
constexpr size_t appShutdownAddr = 0x145401AE0;
constexpr size_t displaySwapDevicePresentAddr = 0x1463FA880;
#endif
#ifdef DEVTOOLS_TARGET_SDK_hite
constexpr size_t appResetAddr = 0x14C356FA0;
constexpr size_t appShutdownAddr = 0x14C33A1B0;
constexpr size_t wndProcAddr = 0x1405F0130;
constexpr size_t displaySwapDeviceResizeBuffersAddr = 0x140957E60;
constexpr size_t displaySwapDevicePresentAddr = 0x140957D40;
#endif
#ifdef DEVTOOLS_TARGET_SDK_rangers
constexpr size_t appResetAddr = 0x14FEF16E0;
constexpr size_t appShutdownAddr = 0x14FEE88A0;
constexpr size_t displaySwapDevicePresentAddr = 0x1410FAEE0;
#endif
#ifdef DEVTOOLS_TARGET_SDK_miller
constexpr size_t appResetAddr = 0x145E64E30;
constexpr size_t appShutdownAddr = 0x14F2BF7C0;
constexpr size_t displaySwapDevicePresentAddr = 0x140F08E60;
#endif

HOOK(uint64_t, __fastcall, GameApplication_Reset, appResetAddr, hh::game::GameApplication* self) {
	auto res = originalGameApplication_Reset(self);
	Context::init();
	return res;
}

HOOK(uint64_t, __fastcall, GameApplication_Shutdown, appShutdownAddr, hh::game::GameApplication* self) {
	Context::deinit();
	return originalGameApplication_Shutdown(self);
}

HOOK(bool, __fastcall, Context_DisplaySwapDevice_Present, displaySwapDevicePresentAddr, hh::needle::ImplDX11::DisplaySwapDeviceDX11* self, unsigned int flags) {
	if (Context::inited)
		Context::update();

	return originalContext_DisplaySwapDevice_Present(self, flags);
}

void Context::update() {
	for (auto& module : modules)
		module->Update();
}

void Context::install_hooks() {
	INSTALL_HOOK(GameApplication_Reset);
	INSTALL_HOOK(GameApplication_Shutdown);
	INSTALL_HOOK(Context_DisplaySwapDevice_Present);
	InstallInputHooks();
	ImGuiUI::InstallHooks();
	devtools::debug_rendering::renderables::GOCVisualDebugDraws::InstallHooks();
}

void Context::init() {
	if (inited)
		return;
	
	devtools::debug_rendering::renderables::GOCVisualDebugDraws::RegisterClasses();
	init_modules();

	inited = true;
}

void Context::deinit() {
	if (!inited)
		return;

	inited = false;

	deinit_modules();
}

void Context::init_modules() {
	auto* moduleAllocator = hh::fnd::MemoryRouter::GetModuleAllocator();
	//auto* allocator = moduleAllocator;

#ifdef DEVTOOLS_TARGET_SDK_wars
	//static hh::fnd::ThreadSafePooledAllocator devtoolsAllocator{ "devtools" };
	//devtoolsAllocator.Setup(moduleAllocator, 100 * 1024 * 1024, nullptr, 0, true);
	//devtoolsAllocator.SetName("devtools");
	//auto* allocator = &devtoolsAllocator;
	allocator = moduleAllocator;
#endif
#ifdef DEVTOOLS_TARGET_SDK_hite
	allocator = moduleAllocator;
#endif
#ifdef DEVTOOLS_TARGET_SDK_rangers
	auto* devtoolsAllocator = new (moduleAllocator) hh::fnd::ThreadSafeTlsfHeapAllocator{ "devtools" };
	devtoolsAllocator->Setup(moduleAllocator, { 100 * 1024 * 1024, true });
	allocator = devtoolsAllocator;
#endif
#ifdef DEVTOOLS_TARGET_SDK_miller
	allocator = moduleAllocator;
#endif

#ifndef DEVTOOLS_TARGET_SDK_miller
	ReloadManager::instance = new (allocator) ReloadManager(allocator);
#endif
#ifdef DEVTOOLS_TARGET_SDK_wars
	RESOLVE_STATIC_VARIABLE(hh::game::DebugCameraManager::instance) = hh::game::DebugCameraManager::Create();
#endif
	devtools::debug_rendering::DebugRenderingSystem::Init(allocator);
	resources::ManagedMemoryRegistry::Init(allocator);
	modules = { allocator };
	modules.push_back(new (allocator) ImGuiUI{ allocator });
#ifndef DEVTOOLS_TARGET_SDK_hite
	modules.push_back(new (allocator) PhotoMode{ allocator });
#endif
}

void Context::deinit_modules() {
	modules.~MoveArray();
	resources::ManagedMemoryRegistry::Deinit();
	devtools::debug_rendering::DebugRenderingSystem::Deinit();
#ifndef DEVTOOLS_TARGET_SDK_miller
	ReloadManager::instance->GetAllocator()->Free(ReloadManager::instance);
#endif
#ifdef DEVTOOLS_TARGET_SDK_rangers
	allocator->~IAllocator();
	hh::fnd::MemoryRouter::GetModuleAllocator()->Free(allocator);
#endif
}

void Context::set_api_config(bool enable, const char* host, unsigned short port) {
	if (enable != enableApi || strcmp(apiHost, host) || apiPort != port) {
		for (size_t i = 0; i < modules.size(); i++) {
			if (modules[i]->GetId() == devtools::api::API::id)
				modules.remove(i);
		}

		if (enable)
			modules.push_back(new (allocator) devtools::api::API{ allocator, host, port });
	}
	enableApi = enable;
	strcpy_s(apiHost, host);
	apiPort = port;
}

