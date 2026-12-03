#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/LevelTowerLayer.hpp>

using namespace geode::prelude;

static bool isCellarActive() {
    return Mod::get()->getSavedValue<bool>("tower_cellar_active", false);
}

static void showTowerSecretsModal() {
    bool active = isCellarActive();
    geode::createQuickPopup(
        "The Tower - Available Secrets",
        fmt::format(
            "<cg>#5003 The Crystallized Cellar</c> [{}]\n"
            "<cy>What it does:</c> Turns The Cellar into a glowing crystal cavern!\n"
            "<cb>Where & How:</c> Toggle Activate below, then enter <cy>The Cellar</c> (3rd door) and go deep inside!",
            active ? "ACTIVE" : "DISABLED"
        ),
        "Close",
        active ? "DESACTIVATE" : "ACTIVATE",
        [](auto, bool btn2) {
            if (btn2) {
                bool nextState = !isCellarActive();
                Mod::get()->setSavedValue("tower_cellar_active", nextState);
                if (nextState) {
                    Mod::get()->setSavedValue("tower_secret_3", true);
                }
                showTowerSecretsModal();
            }
        }
    );
}

class $modify(TowerDoorSecretsHook, LevelTowerLayer) {
    bool init() {
        if (!LevelTowerLayer::init()) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        // Bouton rond avec "?" juste a droite de la fleche cadenassée en haut a gauche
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

class $modify(CrystallizedCellarHook, PlayLayer) {
    struct Fields {
        bool m_isCellar = false;
        bool m_crystalTriggered = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (!level) return true;
        std::string name = level->m_levelName;
        if ((level->m_levelID == 5003 || name == "The Cellar" || name == "The Crystallized Cellar") && isCellarActive()) {
            m_fields->m_isCellar = true;
        }
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_fields->m_isCellar || m_fields->m_crystalTriggered || !m_player1) return;

        if (m_player1->getPositionX() > 600.0f) {
            m_fields->m_crystalTriggered = true;
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto crystalOverlay = CCLayerColor::create({ 80, 210, 255, 45 });
            crystalOverlay->setZOrder(50);
            this->addChild(crystalOverlay);

            auto banner = CCLabelBMFont::create("THE CRYSTALLIZED CELLAR", "goldFont.fnt");
            banner->setScale(0.65f);
            banner->setPosition({ win.width * 0.5f, win.height - 45.0f });
            banner->setZOrder(100);
            this->addChild(banner);
            banner->runAction(CCSequence::create(
                CCDelayTime::create(2.5f),
                CCFadeOut::create(0.8f),
                CCRemoveSelf::create(),
                nullptr
            ));
        }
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