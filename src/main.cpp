#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <vector>

using namespace geode::prelude;

bool g_noclip = false;
bool g_speedhack = false;
float g_speedValue = 1.0f;
bool g_showHitboxes = false;
bool g_recording = false;
bool g_playing = false;

struct MacroInput {
    int frame;
    bool down;
    bool player2;
};

std::vector<MacroInput> g_macro;
int g_currentFrame = 0;
size_t g_macroIndex = 0;

void loadSettings() {
    auto mod = Mod::get();
    g_noclip = mod->getSettingValue<bool>("noclip");
    g_speedhack = mod->getSettingValue<bool>("speedhack");
    g_speedValue = mod->getSettingValue<float>("speed-value");
    g_showHitboxes = mod->getSettingValue<bool>("show-hitboxes");
    g_recording = mod->getSettingValue<bool>("macro-record");
    g_playing = mod->getSettingValue<bool>("macro-play");
}

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (g_noclip) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        g_currentFrame = 0;
        g_macroIndex = 0;
        loadSettings();

        if (g_recording) {
            g_macro.clear();
            log::info("Carbonate: Recording started");
        }
    }
};

class $modify(GJBaseGameLayer) {
    void update(float dt) {
        loadSettings();

        float realDt = dt;
        if (g_speedhack) realDt *= g_speedValue;

        GJBaseGameLayer::update(realDt);

        if (g_showHitboxes) {
            this->m_debugDrawNode->setVisible(true);
        }

        g_currentFrame++;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (g_recording) {
            MacroInput input;
            input.frame = g_currentFrame;
            input.down = down;
            input.player2 = !isPlayer1;
            g_macro.push_back(input);
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (g_playing && !g_macro.empty()) {
            while (g_macroIndex < g_macro.size() && g_macro[g_macroIndex].frame <= g_currentFrame) {
                auto& inp = g_macro[g_macroIndex];
                this->handleButton(inp.down, 1, !inp.player2);
                g_macroIndex++;
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};