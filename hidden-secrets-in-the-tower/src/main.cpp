#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/LevelAreaInnerLayer.hpp>

using namespace geode::prelude;

static void showTowerSecretsModal() {
    FLAlertLayer::create(
        "The Tower - Secrets",
        "<cy>NO SECRETS. THEY ARE COMING SOON...</c>",
        "Got it!"
    )->show();
}

class $modify(TowerInnerSecretsHook, LevelAreaInnerLayer) {
    bool init(bool returning) {
        if (!LevelAreaInnerLayer::init(returning)) return false;

        auto qLbl = CCLabelBMFont::create("?", "goldFont.fnt");
        qLbl->setScale(0.85f);
        auto qSpr = CircleButtonSprite::create(qLbl, CircleBaseColor::Green, CircleBaseSize::Small);
        qSpr->setScale(0.56f);

        auto qBtn = CCMenuItemSpriteExtra::create(
            qSpr, this, menu_selector(TowerInnerSecretsHook::onTowerQuestionMark)
        );
        auto menu = CCMenu::createWithItem(qBtn);
        menu->setPosition({ -25.0f, 112.0f });
        menu->setZOrder(100);

        if (this->getChildrenCount() > 0) {
            auto container = static_cast<CCNode*>(this->getChildren()->objectAtIndex(0));
            container->addChild(menu);
        } else {
            this->addChild(menu);
        }

        return true;
    }

    void onTowerQuestionMark(CCObject*) {
        showTowerSecretsModal();
    }
};

class $modify(TowerPauseHook, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto spr = ButtonSprite::create("Tower Secrets", 78, true, "goldFont.fnt", "GJ_button_05.png", 24.0f, 0.42f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(TowerPauseHook::onOpenTowerSecrets));
        auto menu = CCMenu::createWithItem(btn);
        menu->setPosition({ 58.0f, win.height - 172.0f });
        menu->setZOrder(100);
        this->addChild(menu);
    }

    void onOpenTowerSecrets(CCObject*) {
        showTowerSecretsModal();
    }
};