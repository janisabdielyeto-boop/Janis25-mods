#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelAreaInnerLayer.hpp>

using namespace geode::prelude;

static bool isCellarSecretActive() {
    return Mod::get()->getSavedValue<bool>("tower_cellar_active", false);
}

static void showTowerSecretsModal();

class TowerSecretsDelegate : public FLAlertLayerProtocol {
public:
    void FLAlert_Clicked(FLAlertLayer*, bool btn2) override {
        if (btn2) {
            bool next = !isCellarSecretActive();
            Mod::get()->setSavedValue("tower_cellar_active", next);
            if (next) Mod::get()->setSavedValue("tower_secret_3", true);
            showTowerSecretsModal();
        }
    }
};

static TowerSecretsDelegate s_towerDelegate;

static void showTowerSecretsModal() {
    bool active = isCellarSecretActive();
    FLAlertLayer::create(
        &s_towerDelegate,
        "The Tower - Available Secrets",
        fmt::format(
            "<cb>#5003 The Crystalised Cellar</c> [{}]\n"
            "<cy>What it does:</c> Spawns native GD Editor crystals (ID 1705/1706) into The Cellar!\n"
            "<cg>Where & How:</c> Click Activate below, then enter <cy>The Cellar</c> (3rd door) or <cy>The Crystal Cellar</c>!",
            active ? "ACTIVE" : "DISABLED"
        ),
        "Close",
        active ? "DESACTIVATE" : "ACTIVATE"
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
            static_cast<CCNode*>(this->getChildren()->objectAtIndex(0))->addChild(menu);
        } else {
            this->addChild(menu);
        }
        return true;
    }

    void onTowerQuestionMark(CCObject*) {
        showTowerSecretsModal();
    }
};

class $modify(CrystalisedCellarEditorHook, PlayLayer) {
    void spawnEditorCrystal(int objectID, float x, float y, float scale = 1.0f) {
        if (auto obj = GameObject::createWithKey(objectID)) {
            obj->setPosition({ x, y });
            obj->setScale(scale);
            this->addObject(obj);
        }
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (!m_level || !isCellarSecretActive()) return;

        std::string name = m_level->m_levelName;
        bool isCellar = (m_level->m_levelID == 5003 || name == "The Cellar" || name == "The Crystal Cellar" || name == "The Crystalised Cellar");
        if (!isCellar) return;

        spawnEditorCrystal(1705, 420.0f, 105.0f, 1.2f);
        spawnEditorCrystal(1706, 455.0f, 105.0f, 1.0f);
        spawnEditorCrystal(1705, 620.0f, 105.0f, 1.3f);
        spawnEditorCrystal(1706, 930.0f, 195.0f, 1.1f);
        spawnEditorCrystal(1705, 1350.0f, 105.0f, 1.4f);
        spawnEditorCrystal(1706, 2350.0f, 105.0f, 1.5f);
        spawnEditorCrystal(1705, 4200.0f, 135.0f, 1.8f);
        spawnEditorCrystal(1706, 5600.0f, 135.0f, 2.0f);
    }
};
