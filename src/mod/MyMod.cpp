#include "mod/MyMod.h"

#include <filesystem>
#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <pl/memory/Signature.hpp>

namespace clange_me {

namespace {
// Platzhalter-Signatur für ItemInHandRenderer::tick / Slot-Wechsel-Cooldown (libminecraftpe.so arm64)
// Sobald die 26.71-Signatur aus BedrockTools vorliegt, hier eintragen:
constexpr std::string_view kHotbarSwapTickSig = "";

void (*origItemInHandTick)(void* self) = nullptr;

void hookItemInHandTick(void* self) {
    if (origItemInHandTick) {
        origItemInHandTick(self);
    }
    // Setzt den Wechsel-Fortschritt (mHeight / mOldHeight) direkt auf 1.0f (kein Swap-Delay)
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
        if (auto addr = pl::memory::Signature::resolve(kHotbarSwapTickSig); addr != 0) {
            pl::hook::install(
                reinterpret_cast<void*>(addr),
                reinterpret_cast<void*>(&hookItemInHandTick),
                reinterpret_cast<void**>(&origItemInHandTick)
            );
            self.getLogger().info("Hotbar-Delay Hook erfolgreich installiert!");
        } else {
            self.getLogger().warn("Signatur fuer diese Minecraft-Version nicht gefunden.");
        }
    }
    return true;
}

bool ClangeMeMod::disable() {
    getSelf().getLogger().info("Better-Hotbar deaktiviert.");
    return true;
}

bool ClangeMeMod::unload() {
    return true;
}

} // namespace clange_me

