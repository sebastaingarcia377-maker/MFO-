#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MFOMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto btnSprite = ButtonSprite::create("MFO");
        auto btn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(MFOMenuLayer::onMFOButton)
        );

        auto menu = this->getChildByID("bottom-menu");
        if (!menu) {
            menu = CCMenu::create();
            menu->setID("mfo-menu");
            menu->setPosition({ 240.f, 30.f });
            this->addChild(menu);
        }

        menu->addChild(btn);
        menu->updateLayout();

        return true;
    }

    void onMFOButton(CCObject*) {
        FLAlertLayer::create(
            "MFO",
            "Build working properly.",
            "OK"
        )->show();
    }
};

