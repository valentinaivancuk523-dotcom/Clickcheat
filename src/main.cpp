#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <vector>
#include <unordered_map>

using namespace geode::prelude;

struct MacroAction {
    int frame;
    bool down;
    bool player1;
};

static std::vector<MacroAction> g_macro;
static std::unordered_map<CheckpointObject*, int> g_checkpointFrames;
static bool g_isRecording = false;
static bool g_isReplaying = false;
static int g_currentFrame = 0;
static size_t g_replayIndex = 0;

bool isSafeModeActive() {
    bool anyCheat = Mod::get()->getSettingValue<bool>("noclip") ||
                    Mod::get()->getSettingValue<bool>("speedhack") ||
                    g_isRecording || g_isReplaying;
    return Mod::get()->getSettingValue<bool>("safe-mode") && anyCheat;
}

class ClickcheatPopup : public geode::Popup {
protected:
    bool init() override {
        if (!Popup::init(280.f, 220.f)) return false;

        this->setTitle("Clickcheat Menu");

        auto menu = CCMenu::create();
        menu->setPosition(m_mainLayer->getContentSize() / 2);
        m_mainLayer->addChild(menu);

        auto addToggle = [&](const char* text, float y, bool initial, SEL_MenuHandler callback) {
            auto toggler = CCMenuItemToggler::createWithStandardSprites(this, callback, 0.7f);
            toggler->toggle(initial);
            toggler->setPosition({-95.f, y});

            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            label->setScale(0.45f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({-65.f, y});

            menu->addChild(toggler);
            menu->addChild(label);
        };

        addToggle("Noclip", 60.f, Mod::get()->getSettingValue<bool>("noclip"), menu_selector(ClickcheatPopup::onToggleNoclip));
        addToggle("Safe Mode", 28.f, Mod::get()->getSettingValue<bool>("safe-mode"), menu_selector(ClickcheatPopup::onToggleSafe));
        addToggle("Speed 0.5x", -4.f, Mod::get()->getSettingValue<bool>("speedhack"), menu_selector(ClickcheatPopup::onToggleSpeed));
        addToggle("Record Bot", -36.f, g_isRecording, menu_selector(ClickcheatPopup::onToggleRecord));
        addToggle("Replay Bot", -68.f, g_isReplaying, menu_selector(ClickcheatPopup::onToggleReplay));

        return true;
    }

    void onToggleNoclip(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue("noclip", !t->isToggled());
    }

    void onToggleSafe(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue("safe-mode", !t->isToggled());
    }

    void onToggleSpeed(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        bool enabled = !t->isToggled();
        Mod::get()->setSettingValue("speedhack", enabled);
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(enabled ? 0.5f : 1.0f);
    }

    void onToggleRecord(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        g_isRecording = !t->isToggled();
        if (g_isRecording) {
            g_isReplaying = false;
            g_macro.clear();
            g_checkpointFrames.clear();
        }
    }

    void onToggleReplay(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        g_isReplaying = !t->isToggled();
        if (g_isReplaying) {
            g_isRecording = false;
            g_replayIndex = 0;
        }
    }

public:
    static ClickcheatPopup* create() {
        auto ret = new ClickcheatPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(ClickcheatMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        sprite->setScale(0.75f);
        auto btn = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(ClickcheatMenuLayer::onOpenClickcheat)
        );

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onOpenClickcheat(CCObject*) {
        ClickcheatPopup::create()->show();
    }
};

class $modify(ClickcheatPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        sprite->setScale(0.75f);
        auto btn = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(ClickcheatPauseLayer::onOpenClickcheat)
        );

        if (auto menu = this->getChildByID("left-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
    }

    void onOpenClickcheat(CCObject*) {
        ClickcheatPopup::create()->show();
    }
};

class $modify(BotGameLayer, GJBaseGameLayer) {
    void processCommands(float dt) {
        if (g_isReplaying) {
            while (g_replayIndex < g_macro.size() && g_macro[g_replayIndex].frame <= g_currentFrame) {
                auto& act = g_macro[g_replayIndex];
                if (act.down) {
                    this->pushButton(1, act.player1);
                } else {
                    this->releaseButton(1, act.player1);
                }
                g_replayIndex++;
            }
        }
        GJBaseGameLayer::processCommands(dt);
        g_currentFrame++;
    }

    void pushButton(int button, bool player1) {
        if (g_isRecording) {
            g_macro.push_back({g_currentFrame, true, player1});
        }
        GJBaseGameLayer::pushButton(button, player1);
    }

    void releaseButton(int button, bool player1) {
        if (g_isRecording) {
            g_macro.push_back({g_currentFrame, false, player1});
        }
        GJBaseGameLayer::releaseButton(button, player1);
    }
};

class $modify(SafePlayLayer, PlayLayer) {
    void storeCheckpoint(CheckpointObject* cp) {
        PlayLayer::storeCheckpoint(cp);
        if (cp) {
            g_checkpointFrames[cp] = g_currentFrame;
        }
    }

    void loadFromCheckpoint(CheckpointObject* cp) {
        PlayLayer::loadFromCheckpoint(cp);
        if (cp && g_checkpointFrames.count(cp)) {
            int savedFrame = g_checkpointFrames[cp];
            g_currentFrame = savedFrame;
            if (g_isRecording) {
                while (!g_macro.empty() && g_macro.back().frame >= savedFrame) {
                    g_macro.pop_back();
                }
                g_macro.push_back({savedFrame, false, true});
            }
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        g_currentFrame = 0;
        g_replayIndex = 0;
        g_checkpointFrames.clear();
    }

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
