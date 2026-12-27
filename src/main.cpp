#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

bool isSafeModeActive() {
    return Mod::get()->getSettingValue<bool>("safe-mode") &&
           Mod::get()->getSettingValue<bool>("noclip");
}

class ClickcheatPopup : public geode::Popup {
protected:
    bool init() override {
        if (!Popup::init(260.f, 160.f)) return false;

        this->setTitle("Clickcheat Menu");

        auto menu = CCMenu::create();
        menu->setPosition(m_mainLayer->getContentSize() / 2);
        m_mainLayer->addChild(menu);

        auto noclipToggle = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(ClickcheatPopup::onToggleNoclip), 0.8f
        );
        noclipToggle->toggle(Mod::get()->getSettingValue<bool>("noclip"));
        noclipToggle->setPosition({-80.f, 20.f});

        auto noclipLabel = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        noclipLabel->setScale(0.5f);
        noclipLabel->setPosition({10.f, 20.f});

        auto safeToggle = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(ClickcheatPopup::onToggleSafe), 0.8f
        );
        safeToggle->toggle(Mod::get()->getSettingValue<bool>("safe-mode"));
        safeToggle->setPosition({-80.f, -25.f});

        auto safeLabel = CCLabelBMFont::create("Safe Mode", "bigFont.fnt");
        safeLabel->setScale(0.5f);
        safeLabel->setPosition({25.f, -25.f});

        menu->addChild(noclipToggle);
        menu->addChild(noclipLabel);
        menu->addChild(safeToggle);
        menu->addChild(safeLabel);

        return true;
    }

    void onToggleNoclip(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue("noclip", !toggler->isToggled());
    }

    void onToggleSafe(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue("safe-mode", !toggler->isToggled());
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
