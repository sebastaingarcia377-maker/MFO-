#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class MFOPopup : public Popup {
protected:
    bool setup() override {
        this->setTitle("MFO");

        auto winSize = m_mainLayer->getContentSize();

        auto label = CCLabelBMFont::create("MFO listo!", "bigFont.fnt");
        label->setScale(0.75f);
        label->setPosition({ winSize.width / 2.f, winSize.height / 2.f + 10.f });
        m_mainLayer->addChild(label);

        auto subLabel = CCLabelBMFont::create("Build funcionando correctamente", "goldFont.fnt");
        subLabel->setScale(0.45f);
        subLabel->setPosition({ winSize.width / 2.f, winSize.height / 2.f - 20.f });
        m_mainLayer->addChild(subLabel);

        return true;
    }

public:
    static MFOPopup* create() {
        auto ret = new MFOPopup();
        if (ret->init(260.f, 150.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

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
        if (auto popup = MFOPopup::create()) {
            popup->show();
        }
    }
};
