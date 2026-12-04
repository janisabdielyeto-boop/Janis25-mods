#include <Geode/Geode.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelAreaInnerLayer.hpp>

using namespace geode::prelude;

static bool isCellarSecretActive() {
    return Mod::get()->getSavedValue<bool>("tower_cellar_active", false);
}

static void toggleCellarSecret() {
    bool next = !isCellarSecretActive();
    Mod::get()->setSavedValue("tower_cellar_active", next);
    if (next) Mod::get()->setSavedValue("tower_secret_3", true);
}

class SecretDetailPopup : public FLAlertLayer {
protected:
    CCLabelBMFont* m_statusLabel = nullptr;
    CCLabelBMFont* m_bodyLabel = nullptr;
    CCMenuItemSpriteExtra* m_toggleBtn = nullptr;
    CCMenuItemSpriteExtra* m_descTabBtn = nullptr;
    CCMenuItemSpriteExtra* m_logTabBtn = nullptr;
    std::function<void()> m_onRefreshParent;
    bool m_showingChangelog = false;

    bool init(std::function<void()> onRefreshParent) {
        if (!FLAlertLayer::init(160)) return false;
        m_onRefreshParent = onRefreshParent;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 410.0f, 245.0f });
        bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg, -1);

        auto leftPanel = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        leftPanel->setColor({ 20, 24, 38 });
        leftPanel->setOpacity(190);
        leftPanel->setContentSize({ 135.0f, 210.0f });
        leftPanel->setPosition({ win.width * 0.5f - 122.0f, win.height * 0.5f });
        m_mainLayer->addChild(leftPanel);

        if (auto icon = CCSprite::createWithSpriteFrameName("GJ_diamondsIcon_001.png")) {
            icon->setScale(1.40f);
            icon->setPosition({ win.width * 0.5f - 122.0f, win.height * 0.5f + 72.0f });
            m_mainLayer->addChild(icon);
        }

        auto titleLbl = CCLabelBMFont::create("The Crystalised\nCellar", "goldFont.fnt");
        titleLbl->setAlignment(kCCTextAlignmentCenter);
        titleLbl->setScale(0.45f);
        titleLbl->setPosition({ win.width * 0.5f - 122.0f, win.height * 0.5f + 28.0f });
        m_mainLayer->addChild(titleLbl);

        auto verLbl = CCLabelBMFont::create("v1.0.0", "bigFont.fnt");
        verLbl->setColor({ 110, 215, 255 });
        verLbl->setScale(0.32f);
        verLbl->setPosition({ win.width * 0.5f - 122.0f, win.height * 0.5f + 2.0f });
        m_mainLayer->addChild(verLbl);

        m_statusLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_statusLabel->setScale(0.35f);
        m_statusLabel->setPosition({ win.width * 0.5f - 122.0f, win.height * 0.5f - 22.0f });
        m_mainLayer->addChild(m_statusLabel);

        auto rightPanel = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        rightPanel->setColor({ 20, 24, 38 });
        rightPanel->setOpacity(190);
        rightPanel->setContentSize({ 242.0f, 182.0f });
        rightPanel->setPosition({ win.width * 0.5f + 72.0f, win.height * 0.5f - 14.0f });
        m_mainLayer->addChild(rightPanel);

        m_bodyLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_bodyLabel->setAlignment(kCCTextAlignmentLeft);
        m_bodyLabel->setScale(0.60f);
        m_bodyLabel->setPosition({ win.width * 0.5f + 72.0f, win.height * 0.5f - 16.0f });
        m_mainLayer->addChild(m_bodyLabel);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu, 10);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(SecretDetailPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 198.0f, win.height * 0.5f + 115.0f });
        m_buttonMenu->addChild(closeBtn);

        refreshTabs();
        refreshToggleUI();
        return true;
    }
    void refreshTabs() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        if (m_descTabBtn) { m_descTabBtn->removeFromParent(); m_descTabBtn = nullptr; }
        if (m_logTabBtn) { m_logTabBtn->removeFromParent(); m_logTabBtn = nullptr; }

        auto descSpr = ButtonSprite::create("DESCRIPTION", 86, true, "bigFont.fnt", m_showingChangelog ? "GJ_button_04.png" : "GJ_button_01.png", 22.0f, 0.34f);
        m_descTabBtn = CCMenuItemSpriteExtra::create(descSpr, this, menu_selector(SecretDetailPopup::onShowDesc));
        m_descTabBtn->setPosition({ win.width * 0.5f + 16.0f, win.height * 0.5f + 92.0f });
        m_buttonMenu->addChild(m_descTabBtn);

        auto logSpr = ButtonSprite::create("CHANGELOG", 82, true, "bigFont.fnt", m_showingChangelog ? "GJ_button_01.png" : "GJ_button_04.png", 22.0f, 0.34f);
        m_logTabBtn = CCMenuItemSpriteExtra::create(logSpr, this, menu_selector(SecretDetailPopup::onShowLog));
        m_logTabBtn->setPosition({ win.width * 0.5f + 128.0f, win.height * 0.5f + 92.0f });
        m_buttonMenu->addChild(m_logTabBtn);

        if (!m_showingChangelog) {
            m_bodyLabel->setString(
                "#5003 The Crystalised Cellar (v1.0.0)\n\n"
                "What it does:\n"
                "Transforms The Cellar with native\n"
                "Editor glowing crystals!\n\n"
                "Where & How to find it:\n"
                "1. Click ACTIVATE on the left.\n"
                "2. Enter The Cellar (3rd door)\n"
                "   inside The Tower!"
            );
        } else {
            m_bodyLabel->setString(
                "v1.0.0 - Initial Secret Release\n"
                "- Added #5003 The Crystalised Cellar\n"
                "  inside The Tower (3rd door).\n"
                "- Spawned native GD Editor crystals\n"
                "  (ID 1705 & 1706) in the cavern.\n"
                "- Added instant ACTIVATE / DESACTIVATE\n"
                "  toggle & status indicator."
            );
        }
    }

    void onShowDesc(CCObject*) { m_showingChangelog = false; refreshTabs(); }
    void onShowLog(CCObject*) { m_showingChangelog = true; refreshTabs(); }

    void refreshToggleUI() {
        bool active = isCellarSecretActive();
        m_statusLabel->setString(active ? "STATUS: ACTIVE" : "STATUS: DISABLED");
        m_statusLabel->setColor(active ? ccColor3B{ 100, 255, 120 } : ccColor3B{ 255, 100, 100 });
        if (m_toggleBtn) { m_toggleBtn->removeFromParent(); m_toggleBtn = nullptr; }
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto btnSpr = ButtonSprite::create(
            active ? "DESACTIVATE" : "ACTIVATE",
            95, true, "bigFont.fnt",
            active ? "GJ_button_06.png" : "GJ_button_01.png",
            28.0f, 0.42f
        );
        m_toggleBtn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(SecretDetailPopup::onToggleClick));
        m_toggleBtn->setPosition({ win.width * 0.5f - 122.0f, win.height * 0.5f - 68.0f });
        m_buttonMenu->addChild(m_toggleBtn);
    }

    void onToggleClick(CCObject*) {
        toggleCellarSecret();
        refreshToggleUI();
        if (m_onRefreshParent) m_onRefreshParent();
    }

    void onClose(CCObject*) { this->keyBackClicked(); }

public:
    static SecretDetailPopup* create(std::function<void()> cb) {
        auto ret = new SecretDetailPopup();
        if (ret && ret->init(cb)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
class TowerSecretsListPopup : public FLAlertLayer {
protected:
    CCMenuItemSpriteExtra* m_checkBtn = nullptr;

    bool init() {
        if (!FLAlertLayer::init(150)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 390.0f, 220.0f });
        bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg, -1);

        auto title = CCLabelBMFont::create("The Tower - Secrets", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({ win.width * 0.5f, win.height * 0.5f + 86.0f });
        m_mainLayer->addChild(title);

        auto rowCard = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        rowCard->setColor({ 25, 30, 48 });
        rowCard->setOpacity(210);
        rowCard->setContentSize({ 350.0f, 54.0f });
        rowCard->setPosition({ win.width * 0.5f, win.height * 0.5f + 22.0f });
        m_mainLayer->addChild(rowCard);

        if (auto crystalIcon = CCSprite::createWithSpriteFrameName("GJ_diamondsIcon_001.png")) {
            crystalIcon->setScale(0.95f);
            crystalIcon->setPosition({ win.width * 0.5f - 150.0f, win.height * 0.5f + 22.0f });
            m_mainLayer->addChild(crystalIcon);
        }

        auto secretName = CCLabelBMFont::create("The Crystalised Cellar", "bigFont.fnt");
        secretName->setAnchorPoint({ 0.0f, 0.5f });
        secretName->setScale(0.44f);
        secretName->setPosition({ win.width * 0.5f - 125.0f, win.height * 0.5f + 29.0f });
        m_mainLayer->addChild(secretName);

        auto secretVer = CCLabelBMFont::create("v1.0.0", "bigFont.fnt");
        secretVer->setAnchorPoint({ 0.0f, 0.5f });
        secretVer->setColor({ 110, 215, 255 });
        secretVer->setScale(0.30f);
        secretVer->setPosition({ win.width * 0.5f - 125.0f, win.height * 0.5f + 12.0f });
        m_mainLayer->addChild(secretVer);

        auto moreLbl = CCLabelBMFont::create("More secrets coming soon...", "chatFont.fnt");
        moreLbl->setOpacity(150);
        moreLbl->setScale(0.65f);
        moreLbl->setPosition({ win.width * 0.5f, win.height * 0.5f - 45.0f });
        m_mainLayer->addChild(moreLbl);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu, 10);

        auto viewSpr = ButtonSprite::create("VIEW", 48, true, "bigFont.fnt", "GJ_button_04.png", 24.0f, 0.42f);
        auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(TowerSecretsListPopup::onViewSecret));
        viewBtn->setPosition({ win.width * 0.5f + 135.0f, win.height * 0.5f + 22.0f });
        m_buttonMenu->addChild(viewBtn);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(TowerSecretsListPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 188.0f, win.height * 0.5f + 102.0f });
        m_buttonMenu->addChild(closeBtn);

        refreshCheckbox();
        return true;
    }

    void refreshCheckbox() {
        if (m_checkBtn) { m_checkBtn->removeFromParent(); m_checkBtn = nullptr; }
        auto win = CCDirector::sharedDirector()->getWinSize();
        bool active = isCellarSecretActive();
        auto chkSpr = CCSprite::createWithSpriteFrameName(active ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        chkSpr->setScale(0.72f);
        m_checkBtn = CCMenuItemSpriteExtra::create(chkSpr, this, menu_selector(TowerSecretsListPopup::onToggleRow));
        m_checkBtn->setPosition({ win.width * 0.5f + 82.0f, win.height * 0.5f + 22.0f });
        m_buttonMenu->addChild(m_checkBtn);
    }

    void onToggleRow(CCObject*) { toggleCellarSecret(); refreshCheckbox(); }
    void onViewSecret(CCObject*) {
        if (auto detail = SecretDetailPopup::create([this]() { this->refreshCheckbox(); })) detail->show();
    }
    void onClose(CCObject*) { this->keyBackClicked(); }

public:
    static TowerSecretsListPopup* create() {
        auto ret = new TowerSecretsListPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(TowerInnerSecretsHook, LevelAreaInnerLayer) {
    bool init(bool returning) {
        if (!LevelAreaInnerLayer::init(returning)) return false;

        auto spr = ButtonSprite::create("Secrets", 54, true, "goldFont.fnt", "GJ_button_05.png", 22.0f, 0.42f);
        spr->setCascadeOpacityEnabled(true);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(TowerInnerSecretsHook::onTowerQuestionMark));
        btn->setCascadeOpacityEnabled(true);

        auto menu = CCMenu::createWithItem(btn);
        menu->setCascadeOpacityEnabled(true);
        menu->setPosition({ 48.0f, 32.0f });
        menu->setZOrder(999);
        this->addChild(menu);

        menu->setOpacity(0);
        menu->runAction(CCSequence::create(
            CCDelayTime::create(returning ? 0.0f : 0.35f),
            CCFadeIn::create(0.45f),
            nullptr
        ));
        return true;
    }

    void onTowerQuestionMark(CCObject*) {
        if (auto listPop = TowerSecretsListPopup::create()) listPop->show();
    }
};

 class $modify(CrystalisedCellarEditorHook, PlayLayer) {
    struct Fields {
        bool m_active = false;
        bool m_triggered = false;
        bool m_wasHolding = false;
        CCLabelBMFont* m_coordLbl = nullptr;
        CCNode* m_crystalRoot = nullptr;
        CCSprite* m_aura = nullptr;
        CCLabelBMFont* m_qMark = nullptr;
    };

    void spawnRealCyanCrystal(float x, float y) {
        if (!m_objectLayer) return;

        auto root = CCNode::create();
        root->setPosition({ x, y });
        root->setZOrder(60);
        m_objectLayer->addChild(root);
        m_fields->m_crystalRoot = root;

        auto aura = CCSprite::createWithSpriteFrameName("d_circle_02_001.png");
        if (!aura) aura = CCSprite::createWithSpriteFrameName("GJ_diamondsIcon_001.png");
        if (aura) {
            aura->setPosition({ 0.0f, 14.0f });
            aura->setScale(0.01f);
            aura->setColor({ 70, 235, 255 });
            aura->setOpacity(0);
            aura->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
            root->addChild(aura, -1);
            m_fields->m_aura = aura;
        }

        auto buildShard = [&](float ox, float oy, float w, float h, float rot, ccColor3B col, GLubyte op) {
            auto node = CCDrawNode::create();
            CCPoint verts[4] = { { 0.0f, h }, { w, 0.0f }, { 0.0f, -h * 0.35f }, { -w, 0.0f } };
            ccColor4F fill = { col.r / 255.0f, col.g / 255.0f, col.b / 255.0f, op / 255.0f };
            ccColor4F border = { 0.85f, 0.98f, 1.0f, 0.95f };
            node->drawPolygon(verts, 4, fill, 1.2f, border);
            node->setPosition({ ox, oy });
            node->setRotation(rot);
            root->addChild(node, 2);
        };

        buildShard(-11.0f, 2.0f, 5.5f, 22.0f, -24.0f, { 40, 195, 235 }, 235);
        buildShard(11.0f, 2.0f, 5.5f, 22.0f, 24.0f, { 40, 195, 235 }, 235);
        buildShard(-6.0f, 6.5f, 6.5f, 30.0f, -11.0f, { 95, 235, 255 }, 245);
        buildShard(6.0f, 6.5f, 6.5f, 30.0f, 11.0f, { 95, 235, 255 }, 245);
        buildShard(0.0f, 10.0f, 8.0f, 40.0f, 0.0f, { 185, 250, 255 }, 255);

        auto qMark = CCLabelBMFont::create("?", "gjFont01.fnt");
        qMark->setColor({ 80, 210, 255 });
        qMark->setScale(0.75f);
        qMark->setOpacity(0);
        qMark->setPosition({ 0.0f, 66.0f });
        root->addChild(qMark, 5);
        m_fields->m_qMark = qMark;
    }

    void triggerCrystalBurst() {
        if (m_fields->m_triggered || !m_objectLayer || !m_fields->m_crystalRoot) return;
        m_fields->m_triggered = true;
        CCPoint pos = m_fields->m_crystalRoot->getPosition();

        if (m_fields->m_qMark) m_fields->m_qMark->setVisible(false);
        if (m_fields->m_aura) m_fields->m_aura->setVisible(false);

        // 1. Le cristal s'eleve en levitation puis retombe en brillant
        m_fields->m_crystalRoot->runAction(CCSequence::create(
            CCEaseSineOut::create(CCMoveBy::create(0.32f, { 0.0f, 36.0f })),
            CCDelayTime::create(0.35f),
            CCEaseBounceOut::create(CCMoveBy::create(0.45f, { 0.0f, -36.0f })),
            nullptr
        ));

        // 2. Flash blanc + rayon laser cyan diagonale vers le plafond (X=945, Y=525)
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto flash = CCLayerColor::create({ 220, 252, 255, 235 }, win.width, win.height);
        flash->setZOrder(990);
        this->addChild(flash);
        flash->runAction(CCSequence::create(CCFadeOut::create(0.45f), CCRemoveSelf::create(), nullptr));

        auto beam = CCDrawNode::create();
        CCPoint bVerts[4] = { { -11.0f, 0.0f }, { 11.0f, 0.0f }, { 22.0f, 255.0f }, { -22.0f, 255.0f } };
        beam->drawPolygon(bVerts, 4, { 0.78f, 0.99f, 1.0f, 0.94f }, 2.0f, { 0.2f, 0.85f, 1.0f, 1.0f });
        beam->setPosition({ pos.x, pos.y + 42.0f });
        beam->setRotation(31.0f);
        beam->setZOrder(75);
        m_objectLayer->addChild(beam);
        beam->runAction(CCSequence::create(
            CCScaleTo::create(0.16f, 1.3f, 1.08f),
            CCDelayTime::create(0.50f),
            CCScaleTo::create(0.25f, 0.0f, 1.0f),
            CCRemoveSelf::create(),
            nullptr
        ));

        // 3. Destruction reelle des briques du plafond au point d'impact (X: 910..990, Y: 470..565) !
        if (m_objects) {
            for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                if (!obj) continue;
                float ox = obj->getPositionX();
                float oy = obj->getPositionY();
                if (ox >= 905.0f && ox <= 995.0f && oy >= 465.0f && oy <= 575.0f) {
                    obj->setVisible(false);
                    obj->m_isDisabled = true;
                    obj->m_isDisabled2 = true;
                }
            }
        }

        // 4. Eclairs cyan & debris de briques projetes a l'endroit de la breche
        for (int i = 0; i < 10; ++i) {
            auto debris = CCDrawNode::create();
            CCPoint dVerts[4] = { { -6.0f, -6.0f }, { 6.0f, -6.0f }, { 6.0f, 6.0f }, { -6.0f, 6.0f } };
            debris->drawPolygon(dVerts, 4, { 0.28f, 0.30f, 0.34f, 1.0f }, 1.0f, { 0.1f, 0.1f, 0.12f, 1.0f });
            debris->setPosition({ 945.0f + (i - 5) * 7.0f, 515.0f });
            debris->setZOrder(80);
            m_objectLayer->addChild(debris);
            debris->runAction(CCSequence::create(
                CCSpawn::create(
                    CCJumpBy::create(0.75f, { (i - 5) * 18.0f, -180.0f }, 45.0f, 1),
                    CCRotateBy::create(0.75f, (i % 2 == 0) ? 260.0f : -260.0f),
                    nullptr
                ),
                CCFadeOut::create(0.25f),
                CCRemoveSelf::create(),
                nullptr
            ));
        }

        // Fissure lumineuse cyan au bord des briques brisees (comme sur la video !)
        auto crack = CCDrawNode::create();
        crack->drawSegment({ 915.0f, 520.0f }, { 945.0f, 495.0f }, 2.2f, { 0.35f, 0.92f, 1.0f, 0.95f });
        crack->drawSegment({ 945.0f, 495.0f }, { 980.0f, 525.0f }, 2.2f, { 0.35f, 0.92f, 1.0f, 0.95f });
        crack->drawSegment({ 945.0f, 495.0f }, { 952.0f, 468.0f }, 1.8f, { 0.65f, 0.98f, 1.0f, 0.90f });
        crack->setZOrder(78);
        m_objectLayer->addChild(crack);

        // 5. Tremblement de camera de l'impact
        m_objectLayer->runAction(CCSequence::create(
            CCMoveBy::create(0.05f, { 8.0f, -6.0f }),
            CCMoveBy::create(0.05f, { -16.0f, 12.0f }),
            CCMoveBy::create(0.05f, { 11.0f, -9.0f }),
            CCMoveBy::create(0.05f, { -3.0f, 3.0f }),
            nullptr
        ));
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (!m_level || !isCellarSecretActive()) return;
        std::string name = m_level->m_levelName;
        if (m_level->m_levelID == 5003 || name == "The Cellar" || name == "The Crystal Cellar" || name == "The Crystalised Cellar") {
            m_fields->m_active = true;
            auto win = CCDirector::sharedDirector()->getWinSize();
            m_fields->m_coordLbl = CCLabelBMFont::create("X: 0 | Y: 0", "bigFont.fnt");
            m_fields->m_coordLbl->setScale(0.32f);
            m_fields->m_coordLbl->setOpacity(170);
            m_fields->m_coordLbl->setPosition({ 88.0f, win.height - 18.0f });
            m_fields->m_coordLbl->setZOrder(999);
            this->addChild(m_fields->m_coordLbl);

            spawnRealCyanCrystal(825.0f, 315.0f);

            auto escLbl = CCLabelBMFont::create("Escape!", "gjFont01.fnt");
            escLbl->setColor({ 255, 85, 85 });
            escLbl->setScale(1.1f);
            escLbl->setPosition({ 5600.0f, 380.0f });
            escLbl->setZOrder(65);
            if (m_objectLayer) m_objectLayer->addChild(escLbl);
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_fields->m_active || !m_player1) return;

        float px = m_player1->getPositionX();
        float py = m_player1->getPositionY();
        if (m_fields->m_coordLbl) {
            m_fields->m_coordLbl->setString(fmt::format("X: {:.0f} | Y: {:.0f}", px, py).c_str());
        }

        if (!m_fields->m_crystalRoot || m_fields->m_triggered) return;
        float dist = ccpDistance({ px, py }, m_fields->m_crystalRoot->getPosition());

        // State Trigger : Enter/Exit de la zone du cristal fait apparaitre/disparaitre le rond & le "?"
        bool isNear = (dist < 68.0f);
        if (m_fields->m_aura) {
            GLubyte targetOp = isNear ? 115 : 0;
            GLubyte curOp = m_fields->m_aura->getOpacity();
            m_fields->m_aura->setOpacity(curOp + (targetOp - curOp) * 0.22f);
            float targetSc = isNear ? 2.25f : 0.4f;
            float curSc = m_fields->m_aura->getScale();
            m_fields->m_aura->setScale(curSc + (targetSc - curSc) * 0.22f);
        }
        if (m_fields->m_qMark) {
            GLubyte targetQ = isNear ? 255 : 0;
            GLubyte curQ = m_fields->m_qMark->getOpacity();
            m_fields->m_qMark->setOpacity(curQ + (targetQ - curQ) * 0.25f);
        }

        // Declenchement UNIQUEMENT quand on clique / saute alors que le rond et le "?" sont affiches !
        bool isHolding = (m_player1->m_yVelocity > 120.0);
        bool justClicked = (isHolding && !m_fields->m_wasHolding);
        m_fields->m_wasHolding = isHolding;

        if (isNear && justClicked) {
            triggerCrystalBurst();
        }
    }
};

