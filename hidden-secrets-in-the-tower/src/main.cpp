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
            "<cb>#5003 The Crystallised Cellar</c> [{}]\n"
            "<cy>What it does:</c> Unleashes the Crystal Golem boss, cyan lasers & ESCAPE! sequence!\n"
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

class $modify(CrystalisedCellarHook, PlayLayer) {
    struct Fields {
        bool m_enabled = false;
        int m_phase = 0;
        CCLayerColor* m_tint = nullptr;
        CCNode* m_golem = nullptr;
    };

    void spawnBanner(const char* text, ccColor3B color, float scale = 0.72f) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setColor(color);
        lbl->setScale(scale);
        lbl->setPosition({ win.width * 0.5f, win.height - 52.0f });
        lbl->setZOrder(120);
        this->addChild(lbl);
        lbl->runAction(CCSequence::create(
            CCDelayTime::create(2.0f),
            CCFadeOut::create(0.6f),
            CCRemoveSelf::create(),
            nullptr
        ));
    }

    void flashScreen(ccColor4B col) {
        auto flash = CCLayerColor::create(col);
        flash->setZOrder(115);
        this->addChild(flash);
        flash->runAction(CCSequence::create(
            CCFadeOut::create(0.45f),
            CCRemoveSelf::create(),
            nullptr
        ));
    }

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (!level) return true;
        std::string name = level->m_levelName;
        bool isCellar = (level->m_levelID == 5003 || name == "The Cellar" || name == "The Crystal Cellar" || name == "The Crystalised Cellar");
        if (isCellar && isCellarSecretActive()) {
            m_fields->m_enabled = true;
            m_fields->m_tint = CCLayerColor::create({ 40, 210, 255, 28 });
            m_fields->m_tint->setZOrder(40);
            this->addChild(m_fields->m_tint);
        }
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_fields->m_enabled || !m_player1) return;
        float px = m_player1->getPositionX();
        auto win = CCDirector::sharedDirector()->getWinSize();

        // Phase 1 : Entree Crystalised Cellar + TAKE HIM DOWN
        if (m_fields->m_phase == 0 && px > 350.0f) {
            m_fields->m_phase = 1;
            flashScreen({ 120, 240, 255, 160 });
            spawnBanner("TAKE HIM DOWN", { 120, 240, 255 }, 0.68f);
        }
        // Phase 2 : I'M WARNING YOU
        else if (m_fields->m_phase == 1 && px > 2200.0f) {
            m_fields->m_phase = 2;
            if (m_fields->m_tint) m_fields->m_tint->setOpacity(45);
            flashScreen({ 255, 90, 90, 140 });
            spawnBanner("I'M WARNING YOU", { 255, 110, 110 }, 0.68f);
        }
        // Phase 3 : Crystal Golem Boss + Cyan Laser Beam
        else if (m_fields->m_phase == 2 && px > 4200.0f) {
            m_fields->m_phase = 3;
            flashScreen({ 160, 255, 255, 200 });
            auto golem = CCNode::create();
            golem->setPosition({ 55.0f, win.height * 0.5f });
            golem->setZOrder(95);

            auto body = CCLayerColor::create({ 25, 70, 95, 235 }, 78.0f, 150.0f);
            body->setPosition({ -39.0f, -75.0f });
            golem->addChild(body);

            auto eyeL = CCLayerColor::create({ 120, 255, 255, 255 }, 14.0f, 10.0f);
            eyeL->setPosition({ 8.0f, 32.0f });
            golem->addChild(eyeL);

            auto laser = CCLayerColor::create({ 100, 245, 255, 190 }, win.width, 26.0f);
            laser->setPosition({ 35.0f, 22.0f });
            laser->runAction(CCRepeatForever::create(CCSequence::create(
                CCFadeTo::create(0.35f, 230),
                CCFadeTo::create(0.35f, 40),
                nullptr
            )));
            golem->addChild(laser);

            this->addChild(golem);
            m_fields->m_golem = golem;
        }
        // Phase 4 : ESCAPE!
        else if (m_fields->m_phase == 3 && px > 5800.0f) {
            m_fields->m_phase = 4;
            flashScreen({ 255, 255, 255, 220 });
            spawnBanner("ESCAPE!", { 255, 255, 255 }, 0.95f);
            if (m_fields->m_golem) {
                m_fields->m_golem->runAction(CCMoveBy::create(3.5f, { 110.0f, 0.0f }));
            }
        }
    }
};