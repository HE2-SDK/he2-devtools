#pragma once
#include <modules/Module.h>

class Context {
public:
    static bool inited;
    static csl::ut::MoveArray<hh::fnd::Reference<Module>> modules;
    static csl::fnd::IAllocator* allocator;
    static bool enableApi;
    static char apiHost[128];
    static unsigned short apiPort;

    static void update();
    static void install_hooks();
    static void init();
    static void deinit();

    static void init_modules();
    static void deinit_modules();

    static void set_api_config(bool enable, const char* host, unsigned short port);
};
