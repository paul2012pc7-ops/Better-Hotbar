#include "mod/MyMod.h"

#include <filesystem>
#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <pl/memory/Signature.hpp>

namespace clange_me {

namespace {
constexpr std::string_view kSelectSlotSig =
    "? ? ? A9 ? ? ? A9 ? ? ? A9 FD 03 00 91 F3 03 00 AA ? ? ? 91 F5 03 02 2A F6 03 01 AA";


using ItemInHandTickFn = void (*)(void*);
ItemInHandTickFn origItemInHandTick = nullptr;
pl::memory::HookHandle gHotbarHook;

void hookItemInHandTick(void* self) {
    if (origItemInHandTick) {
        origItemInHandTick(self);
    }
    if (self) {
        *reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(self) + 0x10) = 1.0f;
        *reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(self) + 0x14) = 1.0f;
    }
}
} // namespace

ClangeMeMod& ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    auto& self = getSelf();
    self.getLogger().info("Better-Hotbar wird geladen...");

    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    std::filesystem::create_directories(self.getConfigDir(), ec);
    return true;
}

bool ClangeMeMod::enable() {
    auto& self = getSelf();
        if (!kSelectSlotSig.empty()) {
        uintptr_t addr = pl::memory::resolveSignature(kSelectSlotSig, "libminecraftpe.so");

 

        if (addr != 0) {
            gHotbarHook = pl::memory::HookHandle(
                reinterpret_cast<void*>(addr),
                reinterpret_cast<void*>(&hookItemInHandTick),
                reinterpret_cast<void**>(&origItemInHandTick),
                pl::memory::HookPriority::Normal
            );
            if (gHotbarHook.installed()) {
                self.getLogger().info("Hotbar-Delay Hook erfolgreich installiert!");
            }
        } else {
            self.getLogger().warn("Signatur fuer diese Minecraft-Version nicht gefunden.");
        }
    }
    return true;
}

bool ClangeMeMod::disable() {
    gHotbarHook.reset();
    getSelf().getLogger().info("Better-Hotbar deaktiviert.");
    return true;
}

bool ClangeMeMod::unload() {
    return true;
}

} // namespace clange_me


