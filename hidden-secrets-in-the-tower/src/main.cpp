#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/LevelTowerLayer.hpp>

using namespace geode::prelude;

static void showTowerSecretsModal() {
    FLAlertLayer::create(
        "The Tower - Secrets",
        "<cy>NO SECRETS. THEY ARE COMING SOON...</c>",
        "Got it!"
    )->show();
}

class $modify(TowerDoorSecretsHook, LevelTowerLayer) {
    bool init() {
        if (!LevelTowerLayer::init()) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto qSpr = CCSprite::createWithSpriteFrameName("GJ_helpBtn_001.png");
        if (!qSpr) qSpr = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");
        qSpr->setScale(0.85f);

        auto qBtn = CCMenuItemSpriteExtra::create(
            qSpr, this, menu_selector(TowerDoorSecretsHook::onTowerQuestionMark)
        );
        auto menu = CCMenu::createWithItem(qBtn);
        menu->setPosition({ win.width * 0.5f - 45.0f, win.height - 52.0f });
        menu->setZOrder(100);
        this->addChild(menu);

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