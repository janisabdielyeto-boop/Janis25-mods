#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>

using namespace geode::prelude;

static int countTowerSecrets() {
    int c = 0;
    if (Mod::get()->getSavedValue<bool>("tower_secret_1", false)) c++;
    if (Mod::get()->getSavedValue<bool>("tower_secret_2", false)) c++;
    if (Mod::get()->getSavedValue<bool>("tower_secret_3", false)) c++;
    if (Mod::get()->getSavedValue<bool>("tower_secret_4", false)) c++;
    return c;
}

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
        FLAlertLayer::create(
            "Hidden Secrets in The Tower",
            fmt::format(
                "<cy>Tower Secrets Found: {}/4</c>\n"
                "<cg>#5001 The Tower:</c> [{}]\n"
                "<cg>#5002 The Sewers:</c> [{}]\n"
                "<cg>#5003 The Cellar:</c> [{}]\n"
                "<cg>#5004 The Secret Hollow:</c> [{}]",
                countTowerSecrets(),
                Mod::get()->getSavedValue<bool>("tower_secret_1", false) ? "FOUND!" : "LOCKED",
                Mod::get()->getSavedValue<bool>("tower_secret_2", false) ? "FOUND!" : "LOCKED",
                Mod::get()->getSavedValue<bool>("tower_secret_3", false) ? "FOUND!" : "LOCKED",
                Mod::get()->getSavedValue<bool>("tower_secret_4", false) ? "FOUND!" : "LOCKED"
            ),
            "Got it!"
        )->show();
    }
};