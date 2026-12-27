#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

bool isSafeModeActive() {
    return Mod::get()->getSettingValue<bool>("safe-mode") &&
           Mod::get()->getSettingValue<bool>("noclip");
}

class $modify(SafePlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip") && object != m_anticheatSpike) {
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void levelComplete() {
        if (isSafeModeActive()) {
            this->onQuit();
            return;
        }
        PlayLayer::levelComplete();
    }
};
