#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelAreaInnerLayer.hpp>

using namespace geode::prelude;

static bool isCellarSecretActive() {
    return Mod::get()->getSavedValue<bool>("tower_cellar_active", false);
}

static void showTowerSecretsModal() {
    bool active = isCellarSecretActive();
    geode::createQuickPopup(
        "The Tower - Available Secrets",
        fmt::format(
            "<cb>#5003 The Crystalised Cellar</c> [{}]\n"
            "<cy>What it does:</c> Injects native Editor crystals, Text Objects, Pulse & Shake triggers into The Cellar!\n"
            "<cg>Where & How:</c> Click Activate below, then enter <cy>The Cellar</c> (3rd door) or <cy>The Crystal Cellar</c>!",
            active ? "ACTIVE" : "DISABLED"
        ),
        "Close",
        active ? "DESACTIVATE" : "ACTIVATE",
        [](auto, bool btn2) {
            if (btn2) {
                bool next = !isCellarSecretActive();
                Mod::get()->setSavedValue("tower_cellar_active", next);
                if (next) Mod::get()->setSavedValue("tower_secret_3", true);
                showTowerSecretsModal();
            }
        }
    );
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
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (!level) return true;

        std::string name = level->m_levelName;
        bool isCellar = (level->m_levelID == 5003 || name == "The Cellar" || name == "The Crystal Cellar" || name == "The Crystalised Cellar");

        if (isCellar && isCellarSecretActive()) {
            // Injection de vrais objets natifs de l'editeur GD (Text Objects ID 914, Pulse ID 1006, Shake ID 1520, Cristaux ID 1705/1706)
            std::string editorObjects =
                "1,914,2,420,3,225,31,VEhFIENSSVNUQUxJU0VEIENFTExBUg==;"
                "1,1006,2,420,3,150,7,80,8,220,9,255,10,0.5,36,1;"
                "1,1520,2,450,3,150,75,3.5,84,0.8,36,1;"
                "1,914,2,620,3,240,31,VEFLRSBISU0gRE9XTg==;"
                "1,1705,2,510,3,105,21,2;"
                "1,1706,2,540,3,105,21,2;"
                "1,1705,2,930,3,195,21,2;"
                "1,914,2,2350,3,250,31,SSdNIFdBUk5JTkcgWU9V;"
                "1,1006,2,2350,3,150,7,40,8,190,9,255,10,0.8,36,1;"
                "1,914,2,5600,3,260,31,RVNDQVBFITA=;"
                "1,1520,2,5600,3,150,75,4.5,84,2.5,36,1;";

            this->GJBaseGameLayer::createObjectsFromSetup(editorObjects);
        }
        return true;
    }
};