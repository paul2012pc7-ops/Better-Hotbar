#include "mod/MyMod.h"

#include <filesystem>
#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <pl/memory/Signature.hpp>

namespace clange_me {

namespace {
// Signatur für ItemInHandRenderer::tick / Slot-Wechsel-Cooldown in libminecraftpe.so
constexpr std::string_view kHotbarSwapTickSig = "";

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
    self.getLogger().info("Better-Hotbar aktiviert!");

    if (!kHotbarSwapTickSig.empty()) {
        uintptr_t addr = pl::memory::resolveSignature(kHotbarSwapTickSig, "libminecraftpe.so");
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


