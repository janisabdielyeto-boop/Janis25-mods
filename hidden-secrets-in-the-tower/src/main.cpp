#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelAreaInnerLayer.hpp>

using namespace geode::prelude;

static bool isMonsterCageActive() { return Mod::get()->getSavedValue<bool>("monster_cage_active", false); }
static void toggleMonsterCage() { Mod::get()->setSavedValue("monster_cage_active", !isMonsterCageActive()); }
static bool isDefectiveRobotsActive() { return Mod::get()->getSavedValue<bool>("defective_robots_active", false); }
static void toggleDefectiveRobots() { Mod::get()->setSavedValue("defective_robots_active", !isDefectiveRobotsActive()); }
static CCSprite* makeMonsterCageSprite(float w) {
    auto s = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
    if (!s) s = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (s) { s->setColor({ 235, 45, 55 }); float sc = (w * 0.62f) / std::max(s->getContentSize().height, 1.0f); s->setScale(sc); }
    return s;
}
static CCSprite* makeDefectiveRobotsSprite(float w) {
    auto s = CCSprite::createWithSpriteFrameName("GJ_sCog01_001.png");
    if (!s) s = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
    if (s) { s->setColor({ 255, 165, 35 }); float sc = (w * 0.62f) / std::max(s->getContentSize().height, 1.0f); s->setScale(sc); }
    return s;
}
static bool isEarlyBombActive() {
    return Mod::get()->getSavedValue<bool>("tower_early_bomb_active", false);
}

static bool isPlayThorn2P() { return Mod::get()->getSavedValue<bool>("secret_play_thorn_2p", false); }
static void togglePlayThorn2P() { Mod::get()->setSavedValue("secret_play_thorn_2p", !isPlayThorn2P()); }
static bool isPlayThornActive() { return Mod::get()->getSavedValue<bool>("secret_play_cursed_thorn", false); }
static void togglePlayThorn() { Mod::get()->setSavedValue("secret_play_cursed_thorn", !isPlayThornActive()); }
static CCSprite* makePlayThornSprite(float w) {
    auto s = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
    if (!s) s = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (s) {
        s->setColor({ 190, 70, 255 });
        float sc = (w * 0.62f) / std::max(s->getContentSize().height, 1.0f);
        s->setScale(sc);
    }
    return s;
}
static bool isMonitorRoomActive() { return Mod::get()->getSavedValue<bool>("secret_monitor_room", true); } static void toggleMonitorRoom() { Mod::get()->setSavedValue("secret_monitor_room", !isMonitorRoomActive()); } static CCSprite* makeMonitorRoomSprite(float w) { auto s = CCSprite::create(Mod::get()->expandSpriteName("monitor_room_icon.png").c_str()); if (!s) s = CCSprite::createWithSpriteFrameName("GJ_diamondsIcon_001.png"); if (s && s->getContentSize().width > 0.0f) s->setScaleX(w / s->getContentSize().width); s->setScaleY((w * 0.58f) / s->getContentSize().height); return s; } static void toggleEarlyBomb() {
    bool next = !isEarlyBombActive();
    Mod::get()->setSavedValue("tower_early_bomb_active", next);
}

static CCSprite* makeEarlyBombSprite(float targetWidth) {
    auto spr = CCSprite::create("early_bomb_icon.png"_spr);
    if (!spr) spr = CCSprite::createWithSpriteFrameName("GJ_diamondsIcon_001.png");
    if (spr && spr->getContentSize().width > 0.0f) {
        spr->setScaleX(targetWidth / spr->getContentSize().width); spr->setScaleY((targetWidth * 0.58f) / spr->getContentSize().height);
    }
    return spr;
}

static bool isMonitorSyncActive() { return Mod::get()->getSavedValue<bool>("secret_monitor_sync_thorn", true); }
static void toggleMonitorSync() { Mod::get()->setSavedValue("secret_monitor_sync_thorn", !isMonitorSyncActive()); }
class MonitorRoomSettingsPopup : public FLAlertLayer {
protected:
    CCMenuItemSpriteExtra* m_syncBtn = nullptr;
    void refreshSyncUI() {
        if (m_syncBtn) { m_syncBtn->removeFromParent(); m_syncBtn = nullptr; }
        auto spr = CCSprite::createWithSpriteFrameName(isMonitorSyncActive() ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        spr->setScale(0.75f);
        m_syncBtn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MonitorRoomSettingsPopup::onToggleSync));
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_syncBtn->setPosition({ win.width * 0.5f - 115.0f, win.height * 0.5f + 5.0f });
        m_buttonMenu->addChild(m_syncBtn);
    }
    bool init() {
        if (!FLAlertLayer::init(150)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({ 330.0f, 185.0f });
        bg->setPosition(win * 0.5f);
        m_mainLayer->addChild(bg);
        auto title = CCLabelBMFont::create("Monitor Room Settings", "goldFont.fnt");
        title->setScale(0.62f);
        title->setPosition({ win.width * 0.5f, win.height * 0.5f + 68.0f });
        m_mainLayer->addChild(title);
        auto optLbl = CCLabelBMFont::create("Sync edits to The Secret Hollow\n(Save changes & replay them live on\nThe Cursed Thorn boss fight)", "bigFont.fnt");
        optLbl->setAnchorPoint({ 0.0f, 0.5f });
        optLbl->setScale(0.32f);
        optLbl->setPosition({ win.width * 0.5f - 90.0f, win.height * 0.5f + 5.0f });
        m_mainLayer->addChild(optLbl);
        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu);
        refreshSyncUI();
        auto okSpr = ButtonSprite::create("OK", 60, true, "goldFont.fnt", "GJ_button_01.png", 28.0f, 0.65f);
        auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(MonitorRoomSettingsPopup::onClose));
        okBtn->setPosition({ win.width * 0.5f, win.height * 0.5f - 62.0f });
        m_buttonMenu->addChild(okBtn);
        return true;
    }
    void onToggleSync(CCObject*) { toggleMonitorSync(); refreshSyncUI(); }
    void onClose(CCObject*) { this->setKeypadEnabled(false); this->removeFromParentAndCleanup(true); }
public:
    static MonitorRoomSettingsPopup* create() {
        auto r = new MonitorRoomSettingsPopup;
        if (r && r->init()) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r); return nullptr;
    }
};
class SecretDetailPopup : public FLAlertLayer {
protected:
    CCLabelBMFont* m_statusLabel = nullptr;
    CCLabelBMFont* m_bodyLabel = nullptr; CCMenuItemSpriteExtra* m_descBtn = nullptr; CCMenuItemSpriteExtra* m_logBtn = nullptr;
    CCMenuItemSpriteExtra* m_toggleBtn = nullptr;
    CCMenuItemSpriteExtra* m_descTabBtn = nullptr;
    CCMenuItemSpriteExtra* m_logTabBtn = nullptr;
    std::function<void()> m_onRefreshParent;
    int m_secretId = 0; bool m_showingChangelog = false;

    bool init(std::function<void()> onRefreshParent) {
        if (!FLAlertLayer::init(160)) return false;
        m_onRefreshParent = onRefreshParent;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 430.0f, 255.0f });
        bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg, -1);

        auto leftPanel = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        leftPanel->setColor({ 20, 24, 38 });
        leftPanel->setOpacity(190);
        leftPanel->setContentSize({ 135.0f, 220.0f });
        leftPanel->setPosition({ win.width * 0.5f - 132.0f, win.height * 0.5f });
        m_mainLayer->addChild(leftPanel);

        if (auto icon = makeEarlyBombSprite(96.0f)) {
            icon->setPosition({ win.width * 0.5f - 132.0f, win.height * 0.5f + 72.0f });
            m_mainLayer->addChild(icon);
        }

        auto titleLbl = CCLabelBMFont::create((m_secretId == 2 ? "Play as The Cursed Thorn" : (m_secretId == 1 ? "Monitor Room" : "Early Bomb")), "goldFont.fnt");
        titleLbl->setAlignment(kCCTextAlignmentCenter);
        titleLbl->setScale(0.52f);
        titleLbl->setPosition({ win.width * 0.5f - 132.0f, win.height * 0.5f + 26.0f });
        m_mainLayer->addChild(titleLbl);

        auto verLbl = CCLabelBMFont::create("v1.1.0", "bigFont.fnt");
        verLbl->setColor({ 110, 215, 255 });
        verLbl->setScale(0.32f);
        verLbl->setPosition({ win.width * 0.5f - 132.0f, win.height * 0.5f + 2.0f });
        m_mainLayer->addChild(verLbl);

        m_statusLabel = CCLabelBMFont::create("status", "bigFont.fnt");
        m_statusLabel->setScale(0.34f);
        m_statusLabel->setPosition({ win.width * 0.5f - 132.0f, win.height * 0.5f - 24.0f });
        m_mainLayer->addChild(m_statusLabel);

        auto rightPanel = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        rightPanel->setColor({ 20, 24, 38 });
        rightPanel->setOpacity(190);
        rightPanel->setContentSize({ 262.0f, 192.0f });
        rightPanel->setPosition({ win.width * 0.5f + 72.0f, win.height * 0.5f - 14.0f });
        m_mainLayer->addChild(rightPanel);

        m_bodyLabel = CCLabelBMFont::create("body", "chatFont.fnt");
        m_bodyLabel->setAlignment(kCCTextAlignmentLeft);
        m_bodyLabel->setScale(0.56f);
        m_bodyLabel->setAnchorPoint({ 0.0f, 0.5f }); m_bodyLabel->setPosition({ win.width * 0.5f - 50.0f, win.height * 0.5f - 14.0f });
        m_mainLayer->addChild(m_bodyLabel, 10); m_bodyLabel->setColor({ 255, 255, 255 });

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu, 10);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.85f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(SecretDetailPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 208.0f, win.height * 0.5f + 120.0f });
        m_buttonMenu->addChild(closeBtn);

        refreshTabs();
        refreshToggleUI();
        return true;
    }

            void refreshTabs() {
        auto descSpr = ButtonSprite::create("DESCRIPTION", 92, true, "bigFont.fnt", m_showingChangelog ? "GJ_button_04.png" : "GJ_button_01.png", 24.0f, 0.36f);
        auto logSpr = ButtonSprite::create("CHANGELOG", 92, true, "bigFont.fnt", m_showingChangelog ? "GJ_button_01.png" : "GJ_button_04.png", 24.0f, 0.36f);
        if (m_descBtn) m_descBtn->setNormalImage(descSpr);
        if (m_logBtn) m_logBtn->setNormalImage(logSpr);
        if (m_secretId == 2) {
            m_bodyLabel->setString(m_showingChangelog
                ? "Play as The Cursed Thorn Changelog\n\nv1.0.0\n- Play as The Cursed Thorn in The Secret Hollow.\n- Live sync with Monitor Room Gear Settings.\n- Fireball, Spikes & Laser attacks vs AI / 2P."
                : "Become The Cursed Thorn in The Secret Hollow!\nFly freely across the boss arena, unleash\ndark fireballs & lasers, and inherit your\nMonitor Room HP, Rage & Skill settings!\n\nCreated by Janis25.");
        } else if (m_secretId == 1) {
            m_bodyLabel->setString(m_showingChangelog
                ? "Monitor Room Changelog\n\nv1.0.0\n- Dissolving right wall past the 4 brown platforms.\n- Giant purple Cursed Thorn monitor room.\n- Yellow-to-green floor button with screen shake.\n- Live Cursed Thorn HP, Rage & Skill controls."
                : "Enter the secret Monitor Room in The Cellar\nby riding the 4 brown platforms through\nthe dissolving right wall! Press the glowing\nyellow button to wake up The Cursed Thorn\nand control its skills, HP & reactions.\n\nCreated by Janis25.");
        } else {
            m_bodyLabel->setString(m_showingChangelog
                ? "Early Bomb Changelog\n\nv1.0.0\n- Drops the blue bomb early on the bridge.\n- Triggers the bridge explosion right away.\n- Custom red bomb & angry skeleton icon."
                : "Trigger the blue bomb explosion early on\nthe wooden bridge in The Cellar without\nwaiting for the Robot's long speech!\n\nCreated by Janis25.");
        }
    }
    void refreshToggleUI() {
        bool active = (m_secretId == 2 ? isPlayThornActive() : (m_secretId == 1 ? isMonitorRoomActive() : isEarlyBombActive()));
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
        m_toggleBtn->setPosition({ win.width * 0.5f - 132.0f, win.height * 0.5f - 72.0f });
        m_buttonMenu->addChild(m_toggleBtn); if (m_secretId == 2) { if (m_showingChangelog) { m_bodyLabel->setString("Play as The Cursed Thorn Changelog\n\nv1.0.0\n- Added playable Cursed Thorn mode in The Secret Hollow.\n- Added live sync with Monitor Room Gear Settings.\n- Added boss projectiles, HP bar & Rage states."); } else { m_bodyLabel->setString("Become The Cursed Thorn in The Secret Hollow!\nFly freely across the boss arena, unleash\ndark fireballs & lasers, and inherit your\nMonitor Room HP, Rage & Skill settings!\n\nCreated by Janis25."); } return; } if (m_secretId == 1 || m_secretId == 2) { auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png"); gearSpr->setScale(0.65f); auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(SecretDetailPopup::onOpenMrSettings)); gearBtn->setPosition({ win.width * 0.5f - 118.0f, win.height * 0.5f - 42.0f }); m_buttonMenu->addChild(gearBtn); }
    }

    void onOpenMrSettings(CCObject*) { if (m_secretId == 2) { togglePlayThorn2P(); FLAlertLayer::create("Play as The Cursed Thorn Mode", isPlayThorn2P() ? "Mode switched to:\n2-PLAYER VERSUS (P1 Thorn vs P2 Hero)!" : "Mode switched to:\nSINGLEPLAYER (Thorn vs AI Hero Bot)!", "OK")->show(); } else { MonitorRoomSettingsPopup::create()->show(); } } void onToggleClick(CCObject*) {
        if (m_secretId == 2) togglePlayThorn(); else if (m_secretId == 1) toggleMonitorRoom(); else toggleEarlyBomb();
        refreshToggleUI();
        if (m_onRefreshParent) m_onRefreshParent();
    }

    void onClose(CCObject*) { this->keyBackClicked(); }

public:
    static SecretDetailPopup* create(int secretId, std::function<void()> cb) {
        auto ret = new SecretDetailPopup();
        if (ret) { ret->m_secretId = secretId; if (ret->init(cb)) { ret->autorelease(); return ret; } }
        CC_SAFE_DELETE(ret); return nullptr;
    }
};
class TowerSecretsListPopup : public FLAlertLayer {
protected:
    CCLayer* m_listContent = nullptr;
    CCMenu* m_scrollMenu = nullptr;
    CCMenuItemSpriteExtra* m_mcCheckBtn = nullptr;
    CCMenuItemSpriteExtra* m_drCheckBtn = nullptr;
    CCMenuItemSpriteExtra* m_checkBtn = nullptr;
    CCMenuItemSpriteExtra* m_mrCheckBtn = nullptr;
    CCMenuItemSpriteExtra* m_ptCheckBtn = nullptr;
    float m_towerCy = 0.0f;
    float m_cellarCy = 0.0f;
    float m_hollowCy = 0.0f;
    float m_baseX = 0.0f;
    float m_baseY = 0.0f;
    float m_minY = -168.0f;
    float m_maxY = 0.0f;
    bool init() {
        if (!FLAlertLayer::init(150)) return false;
        this->setMouseEnabled(true);
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 420.0f, 260.0f }); bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg);
        auto title = CCLabelBMFont::create("The Tower - Secrets", "goldFont.fnt");
        title->setScale(0.68f); title->setPosition({ win.width * 0.5f, win.height * 0.5f + 112.0f });
        m_mainLayer->addChild(title);
        auto listFrame = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        listFrame->setContentSize({ 390.0f, 202.0f }); listFrame->setColor({ 125, 68, 34 }); listFrame->setOpacity(175);
        listFrame->setPosition({ win.width * 0.5f, win.height * 0.5f - 10.0f });
        m_mainLayer->addChild(listFrame);
        m_baseX = win.width * 0.5f - 193.0f; m_baseY = win.height * 0.5f - 109.0f;
        auto stencil = CCLayerColor::create({ 255, 255, 255, 255 }, 386.0f, 198.0f);
        stencil->setPosition({ m_baseX, m_baseY });
        auto clip = CCClippingNode::create(stencil); m_mainLayer->addChild(clip, 5);
        float contentH = 382.0f; m_minY = 198.0f - contentH; m_maxY = 0.0f;
        m_listContent = CCLayer::create(); m_listContent->setContentSize({ 386.0f, contentH });
        m_listContent->setPosition({ m_baseX, m_baseY + m_minY }); clip->addChild(m_listContent);
        m_scrollMenu = CCMenu::create(); m_scrollMenu->setTouchEnabled(true); m_scrollMenu->setPosition({ 0.0f, 0.0f });
        m_listContent->addChild(m_scrollMenu, 10);
        auto addHdr = [&](const char* n, float y) { auto h = CCLabelBMFont::create(n, "goldFont.fnt"); h->setAnchorPoint({ 0.0f, 0.5f }); h->setScale(0.46f); h->setPosition({ 12.0f, y }); m_listContent->addChild(h); };
        auto makeCard = [&](float y, CCSprite* ic, const char* nm, SEL_MenuHandler sel) {
            auto card = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
            card->setContentSize({ 370.0f, 44.0f }); card->setColor({ 20, 20, 30 }); card->setOpacity(210); card->setPosition({ 193.0f, y }); m_listContent->addChild(card);
            if (ic) { ic->setPosition({ 47.0f, y }); m_listContent->addChild(ic); }
            auto l1 = CCLabelBMFont::create(nm, "bigFont.fnt"); l1->setAnchorPoint({ 0.0f, 0.5f }); l1->setScale(0.35f); l1->setPosition({ 79.0f, y + 7.0f }); m_listContent->addChild(l1);
            auto l2 = CCLabelBMFont::create("v1.1.0", "bigFont.fnt"); l2->setAnchorPoint({ 0.0f, 0.5f }); l2->setScale(0.30f); l2->setColor({ 110, 215, 255 }); l2->setPosition({ 79.0f, y - 9.0f }); m_listContent->addChild(l2);
            auto vBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("VIEW", 46, true, "bigFont.fnt", "GJ_button_04.png", 22.0f, 0.40f), this, sel);
            vBtn->setPosition({ 331.0f, y }); m_scrollMenu->addChild(vBtn);
        };
        float cy = contentH - 16.0f;
        addHdr("The Tower", cy); m_towerCy = cy;
        makeCard(cy - 28.0f, makeMonsterCageSprite(54.0f), "Monster Cage", menu_selector(TowerSecretsListPopup::onViewMonsterCage));
        makeCard(cy - 76.0f, makeDefectiveRobotsSprite(54.0f), "Defective Robots", menu_selector(TowerSecretsListPopup::onViewDefectiveRobots));
        cy -= 112.0f; addHdr("The Sewers", cy);
        auto note = CCLabelBMFont::create("Nothing yet...", "bigFont.fnt"); note->setAnchorPoint({ 0.0f, 0.5f }); note->setScale(0.30f); note->setColor({ 185, 185, 200 }); note->setPosition({ 16.0f, cy - 17.0f }); m_listContent->addChild(note);
        cy -= 38.0f; addHdr("The Cellar", cy); m_cellarCy = cy;
        makeCard(cy - 28.0f, makeEarlyBombSprite(54.0f), "Early Bomb", menu_selector(TowerSecretsListPopup::onViewSecret));
        makeCard(cy - 76.0f, makeMonitorRoomSprite(54.0f), "Monitor Room", menu_selector(TowerSecretsListPopup::onViewMonitorRoom));
        cy -= 112.0f; addHdr("The Secret Hollow", cy); m_hollowCy = cy;
        makeCard(cy - 28.0f, makePlayThornSprite(54.0f), "Play as The Cursed Thorn", menu_selector(TowerSecretsListPopup::onViewPlayThorn));
        m_buttonMenu = CCMenu::create(); m_buttonMenu->setPosition({ 0.0f, 0.0f }); m_mainLayer->addChild(m_buttonMenu, 15);
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"); closeSpr->setScale(0.85f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(TowerSecretsListPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 208.0f, win.height * 0.5f + 128.0f }); m_buttonMenu->addChild(closeBtn);
        refreshCheckbox(); return true;
    }
    float m_dragStartY = 0.0f;
    float m_listStartY = 0.0f;
    bool m_isDraggingList = false;
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (FLAlertLayer::ccTouchBegan(touch, event)) return true;
        if (m_listContent) {
            m_isDraggingList = true;
            m_dragStartY = touch->getLocation().y;
            m_listStartY = m_listContent->getPositionY();
            return true;
        }
        return false;
    }
    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        FLAlertLayer::ccTouchMoved(touch, event);
        if (m_isDraggingList && m_listContent) {
            float dy = touch->getLocation().y - m_dragStartY;
            float ny = std::clamp(m_listStartY + dy, m_baseY + m_minY, m_baseY + m_maxY);
            m_listContent->setPositionY(ny);
        }
    }
    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        FLAlertLayer::ccTouchEnded(touch, event);
        m_isDraggingList = false;
    }
    bool scrollWheel(float y, float x) override {
        if (!m_listContent) return false;
        m_listContent->setPositionY(std::clamp(m_listContent->getPositionY() + y * 0.65f, m_baseY + m_minY, m_baseY + m_maxY));
        return true;
    }
    void refreshCheckbox() {
        auto mk = [&](CCMenuItemSpriteExtra*& b, bool on, float y, SEL_MenuHandler s) {
            if (b) { b->removeFromParent(); b = nullptr; }
            auto sp = CCSprite::createWithSpriteFrameName(on ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png"); sp->setScale(0.70f);
            b = CCMenuItemSpriteExtra::create(sp, this, s); b->setPosition({ 279.0f, y }); m_scrollMenu->addChild(b);
        };
        mk(m_mcCheckBtn, isMonsterCageActive(), m_towerCy - 28.0f, menu_selector(TowerSecretsListPopup::onToggleMonsterCage));
        mk(m_drCheckBtn, isDefectiveRobotsActive(), m_towerCy - 76.0f, menu_selector(TowerSecretsListPopup::onToggleDefectiveRobots));
        mk(m_checkBtn, isEarlyBombActive(), m_cellarCy - 28.0f, menu_selector(TowerSecretsListPopup::onToggleRow));
        mk(m_mrCheckBtn, isMonitorRoomActive(), m_cellarCy - 76.0f, menu_selector(TowerSecretsListPopup::onToggleMonitorRow));
        mk(m_ptCheckBtn, isPlayThornActive(), m_hollowCy - 28.0f, menu_selector(TowerSecretsListPopup::onTogglePlayThornRow));
    }
    void onToggleMonsterCage(CCObject*) { toggleMonsterCage(); refreshCheckbox(); }
    void onToggleDefectiveRobots(CCObject*) { toggleDefectiveRobots(); refreshCheckbox(); }
    void onToggleRow(CCObject*) { toggleEarlyBomb(); refreshCheckbox(); }
    void onToggleMonitorRow(CCObject*) { toggleMonitorRoom(); refreshCheckbox(); }
    void onTogglePlayThornRow(CCObject*) { togglePlayThorn(); refreshCheckbox(); }
    void onViewMonsterCage(CCObject*) { SecretDetailPopup::create(3, [=]() { refreshCheckbox(); })->show(); }
    void onViewDefectiveRobots(CCObject*) { SecretDetailPopup::create(4, [=]() { refreshCheckbox(); })->show(); }
    void onViewSecret(CCObject*) { SecretDetailPopup::create(0, [=]() { refreshCheckbox(); })->show(); }
    void onViewMonitorRoom(CCObject*) { SecretDetailPopup::create(1, [=]() { refreshCheckbox(); })->show(); }
    void onViewPlayThorn(CCObject*) { SecretDetailPopup::create(2, [=]() { refreshCheckbox(); })->show(); }
    void onClose(CCObject*) { this->keyBackClicked(); }
public:
    static TowerSecretsListPopup* create() { auto r = new TowerSecretsListPopup(); if (r && r->init()) { r->autorelease(); return r; } CC_SAFE_DELETE(r); return nullptr; }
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

class $modify(EarlyBombCellarHook, PlayLayer) {
    struct Fields {
        int m_mcPhase = 0; float m_mcTimer = 0.0f; CCLayerColor* m_mcWall = nullptr; CCLabelBMFont* m_mcCountdown = nullptr; int m_drPhase = 0; float m_drTimer = 0.0f; bool m_active = false; bool m_isHollow = false; bool m_hollowThornInit = false; std::vector<GameObject*> m_realThornParts; std::vector<CCPoint> m_realThornOffsets; CCPoint m_realThornCenter = {0, 0}; CCLabelBMFont* m_hollowHpLbl = nullptr; float m_hollowShotCd = 0.0f; int m_hollowCurHp = 100; CCNode* m_heroBotObj = nullptr; float m_heroBotTime = 0.0f; bool m_bombTriggered = false; bool m_monitorRoomBuilt = false;
        int m_mrRidePhase = 0; float m_mrRideTimer = 0.0f; GameObject* m_mrPlat[4] = { nullptr, nullptr, nullptr, nullptr };
        GameObject* m_thornObj = nullptr; GameObject* m_floorBtn = nullptr; CCLayerColor* m_btnGlow = nullptr;
        CCParticleSystemQuad* m_btnParticles = nullptr; int m_btnState = 0; float m_btnSinkTimer = 0.0f;
        CCLabelBMFont* m_thornHpLbl = nullptr; float m_skillCooldown = 0.0f; float m_btnCooldown = 0.0f;
        int m_thornReaction = 0; int m_thornHp = 100; int m_thornSkill = 0; float m_bridgeTimer = 0.0f; int m_ebPhase = 0; float m_redBombTimer = 0.0f; CCNode* m_blueBombObj = nullptr; CCLayerColor* m_blueGlow = nullptr; CCNode* m_redBombObj = nullptr;
        CCLabelBMFont* m_coordLbl = nullptr;
    };
    void ensureCellarHUD() {
        if (!m_level) return;
        std::string name = m_level->m_levelName;
        bool isMainPlat = (m_level->m_levelType != GJLevelType::Editor && m_level->m_accountID == 0 && m_level->m_levelID >= 5001 && m_level->m_levelID <= 5010);
        bool isOtherTower = (m_level->m_levelID == 5001 || m_level->m_levelID == 5002 || m_level->m_levelID == 5003 || name.find("Tower") != std::string::npos || name.find("Sewer") != std::string::npos || name.find("Cellar") != std::string::npos);
        if ((isMainPlat && !isOtherTower) || m_level->m_levelID >= 5004 || name.find("Hollow") != std::string::npos) {
            m_fields->m_isHollow = true;
        }
        if (m_level->m_accountID == 0 && m_level->m_levelID == 5003) {
            m_fields->m_active = true;
            if (!m_fields->m_coordLbl) {
                auto win = CCDirector::sharedDirector()->getWinSize();
                m_fields->m_coordLbl = CCLabelBMFont::create("X: 0 | Y: 0", "bigFont.fnt");
                m_fields->m_coordLbl->setScale(0.32f); m_fields->m_coordLbl->setOpacity(255);
                m_fields->m_coordLbl->setPosition({ 88.0f, win.height - 18.0f }); m_fields->m_coordLbl->setZOrder(999);
                this->addChild(m_fields->m_coordLbl);
            }
        }
    }
    void setupHasCompleted() { PlayLayer::setupHasCompleted(); ensureCellarHUD(); }
    void resetLevel() {
        PlayLayer::resetLevel(); if (m_player1) { m_player1->setVisible(true); m_player1->toggleFlyMode(false, false); }
        m_fields->m_bombTriggered = false; m_fields->m_hollowThornInit = false; m_fields->m_realThornParts.clear(); m_fields->m_realThornOffsets.clear(); m_fields->m_hollowHpLbl = nullptr; m_fields->m_hollowShotCd = 0.0f; m_fields->m_monitorRoomBuilt = false; m_fields->m_mrRidePhase = 0; m_fields->m_mrRideTimer = 0.0f;
        for (int i = 0; i < 4; i++) m_fields->m_mrPlat[i] = nullptr;
        m_fields->m_thornObj = nullptr; m_fields->m_floorBtn = nullptr; m_fields->m_btnGlow = nullptr; m_fields->m_btnParticles = nullptr;
        m_fields->m_btnState = 0; m_fields->m_btnSinkTimer = 0.0f; m_fields->m_thornHpLbl = nullptr; m_fields->m_skillCooldown = 0.0f; m_fields->m_btnCooldown = 0.0f;
        m_fields->m_thornReaction = Mod::get()->getSavedValue<int>("mr_thorn_reaction", 0);
        m_fields->m_thornHp = Mod::get()->getSavedValue<int>("mr_thorn_hp", 100);
        m_fields->m_thornSkill = Mod::get()->getSavedValue<int>("mr_thorn_skill", 0);
        m_fields->m_bridgeTimer = 0.0f; m_fields->m_ebPhase = 0; m_fields->m_redBombTimer = 0.0f; m_fields->m_blueBombObj = nullptr; m_fields->m_blueGlow = nullptr; m_fields->m_redBombObj = nullptr;
    }    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_level || m_level->m_accountID != 0 || m_level->m_levelID < 5001 || m_level->m_levelID > 5010) return;
        if (m_level->m_levelID == 5001) {
            float px = m_player1->getPositionX();
            float py = m_player1->getPositionY();
            if (isMonsterCageActive()) {
                if (m_fields->m_mcPhase == 0 && px >= 320.0f && px <= 540.0f && py >= 150.0f) {
                    m_fields->m_mcPhase = 1; m_fields->m_mcTimer = 0.0f;
                    FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
                    for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                        if (obj && std::abs(obj->getPositionX() - 425.0f) < 60.0f && obj->getPositionY() > 170.0f && obj->getPositionY() < 260.0f)
                            obj->setColor({ 255, 30, 30 });
                    }
                    auto win = CCDirector::sharedDirector()->getWinSize();
                    auto cd = CCLabelBMFont::create("3", "bigFont.fnt");
                    cd->setScale(1.6f); cd->setColor({ 255, 220, 40 }); cd->setPosition({ win.width * 0.5f, win.height * 0.65f });
                    this->addChild(cd, 999); m_fields->m_mcCountdown = cd;
                } else if (m_fields->m_mcPhase == 1) {
                    m_fields->m_mcTimer += dt;
                    if (m_fields->m_mcCountdown) {
                        if (m_fields->m_mcTimer < 0.75f) m_fields->m_mcCountdown->setString("3");
                        else if (m_fields->m_mcTimer < 1.50f) m_fields->m_mcCountdown->setString("2");
                        else if (m_fields->m_mcTimer < 2.25f) m_fields->m_mcCountdown->setString("1");
                        else if (m_fields->m_mcTimer < 2.95f) { m_fields->m_mcCountdown->setString("GO!!!"); m_fields->m_mcCountdown->setColor({ 60, 255, 90 }); }
                        else { m_fields->m_mcCountdown->removeFromParent(); m_fields->m_mcCountdown = nullptr; m_fields->m_mcPhase = 2; m_fields->m_mcTimer = 0.0f; }
                    }
                    if (!m_fields->m_mcWall) {
                        auto win = CCDirector::sharedDirector()->getWinSize();
                        auto wall = CCLayerColor::create({ 25, 5, 10, 245 }, 135.0f, win.height);
                        auto edge = CCLayerColor::create({ 210, 20, 30, 255 }, 10.0f, win.height); edge->setPosition({ 125.0f, 0.0f }); wall->addChild(edge);
                        auto e1 = CCLayerColor::create({ 255, 40, 40, 255 }, 24.0f, 12.0f); e1->setPosition({ 86.0f, win.height * 0.56f }); wall->addChild(e1);
                        auto e2 = CCLayerColor::create({ 255, 40, 40, 255 }, 24.0f, 12.0f); e2->setPosition({ 86.0f, win.height * 0.44f }); wall->addChild(e2);
                        wall->setPosition({ -135.0f, 0.0f }); this->addChild(wall, 990); m_fields->m_mcWall = wall;
                    }
                } else if (m_fields->m_mcPhase == 2) {
                    m_fields->m_mcTimer += dt;
                    if (m_fields->m_mcWall) m_fields->m_mcWall->setPositionX(std::min(-135.0f + m_fields->m_mcTimer * 90.0f, 95.0f));
                }
            }
            if (isDefectiveRobotsActive()) {
                if (m_fields->m_drPhase == 0 && px >= 1220.0f && px <= 1650.0f) {
                    m_fields->m_drPhase = 1; FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
                    auto win = CCDirector::sharedDirector()->getWinSize();
                    auto warn = CCLabelBMFont::create("WARNING!", "bigFont.fnt");
                    warn->setScale(0.95f); warn->setColor({ 255, 60, 60 }); warn->setPosition({ win.width * 0.5f, win.height * 0.68f });
                    this->addChild(warn, 999); warn->runAction(CCSequence::create(CCDelayTime::create(0.9f), CCRemoveSelf::create(), nullptr));
                    for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                        if (obj && obj->getPositionX() >= 1340.0f && obj->getPositionX() <= 1700.0f && obj->getPositionY() >= 210.0f && obj->getPositionY() <= 320.0f)
                            obj->runAction(CCSequence::create(CCRotateBy::create(0.32f, 180.0f), CCMoveBy::create(0.28f, { 0.0f, -115.0f }), nullptr));
                    }
                }
            }
            return;
        }        if (!m_fields->m_active) ensureCellarHUD();
        if ((!m_fields->m_active && !m_fields->m_isHollow) || !m_player1) return;
        float px = m_player1->getPositionX(); float py = m_player1->getPositionY();
        if (m_fields->m_coordLbl) m_fields->m_coordLbl->setString(fmt::format("X: {} | Y: {}", (int)px, (int)py).c_str());
        if (isMonitorRoomActive() && !m_fields->m_monitorRoomBuilt && px >= 1250.0f && py >= 900.0f && py <= 1250.0f) {
            m_fields->m_monitorRoomBuilt = true;
            auto spawnEd = [this](int id, float x, float y, float sc = 1.0f, int z = 0, ccColor3B col = { 255, 255, 255 }, bool solid = false) -> GameObject* {
                if (auto* g = GameObject::createWithKey(id)) {
                    g->setPosition({ x, y }); g->setScale(sc); g->setColor(col);
                    if (solid) { g->m_objectType = GameObjectType::Solid; g->calculateOrientedBox(); }
                    this->addObject(g); this->addToSection(g);
                    if (m_objectLayer && g->getParent() != m_objectLayer) m_objectLayer->addChild(g, z);
                    return g;
                }
                return nullptr;
            };
            for (int x = 1830; x <= 2460; x += 30) { spawnEd(1, (float)x, 975.0f, 1.0f, 2, { 255, 255, 255 }, true); spawnEd(1, (float)x, 1335.0f, 1.0f, 2, { 255, 255, 255 }, true); }
            for (int y = 1005; y <= 1305; y += 30) spawnEd(1, 2460.0f, (float)y, 1.0f, 2, { 255, 255, 255 }, true);
            for (int y = 975; y <= 1125; y += 30) spawnEd(1, 1800.0f, (float)y, 1.0f, 2, { 255, 255, 255 }, true);
            for (int x = 1950; x <= 2340; x += 30) for (int y = 1050; y <= 1260; y += 30) { bool b = (x == 1950 || x == 2340 || y == 1050 || y == 1260); spawnEd(b ? 211 : 503, (float)x, (float)y, 1.0f, -3, b ? ccColor3B{ 35, 35, 45 } : ccColor3B{ 45, 15, 65 }); }
            spawnEd(211, 2040.0f, 1290.0f, 1.0f, -2, { 45, 45, 55 }); spawnEd(211, 2040.0f, 1315.0f, 1.0f, -2, { 45, 45, 55 }); spawnEd(211, 2250.0f, 1290.0f, 1.0f, -2, { 45, 45, 55 }); spawnEd(211, 2250.0f, 1315.0f, 1.0f, -2, { 45, 45, 55 });
            for (int sx = 2010; sx <= 2280; sx += 30) spawnEd(211, (float)sx, 1080.0f, 1.0f, -2, { 35, 25, 45 });
            spawnEd(211, 1980.0f, 1095.0f, 1.0f, -1, { 245, 125, 20 }); spawnEd(211, 2310.0f, 1095.0f, 1.0f, -1, { 245, 125, 20 });
            m_fields->m_floorBtn = spawnEd(211, 2145.0f, 977.0f, 1.0f, 1, { 255, 230, 40 });
            if (m_objectLayer) {
                m_fields->m_btnGlow = CCLayerColor::create({ 255, 230, 40, 120 }, 34.0f, 10.0f); m_fields->m_btnGlow->setPosition({ 2128.0f, 990.0f }); m_objectLayer->addChild(m_fields->m_btnGlow, 3);
                if (auto* pts = CCParticleSun::create()) { pts->setPosition({ 2145.0f, 993.0f }); pts->setScale(0.32f); pts->setStartColor({ 1.0f, 0.9f, 0.1f, 1.0f }); pts->setEndColor({ 1.0f, 0.8f, 0.0f, 0.0f }); m_objectLayer->addChild(pts, 4); m_fields->m_btnParticles = pts; }
                auto b1 = CCLabelBMFont::create("[REACTION]", "bigFont.fnt"); b1->setScale(0.24f); b1->setPosition({ 2040.0f, 1042.0f }); m_objectLayer->addChild(b1, 4);
                auto b2 = CCLabelBMFont::create("[HP BAR]", "bigFont.fnt"); b2->setScale(0.24f); b2->setPosition({ 2145.0f, 1042.0f }); m_objectLayer->addChild(b2, 4);
                auto b3 = CCLabelBMFont::create("[SKILL]", "bigFont.fnt"); b3->setScale(0.24f); b3->setPosition({ 2250.0f, 1042.0f }); m_objectLayer->addChild(b3, 4);
                m_fields->m_thornHpLbl = CCLabelBMFont::create("CURSED THORN HP: 100/100 [Zzz]", "bigFont.fnt"); m_fields->m_thornHpLbl->setScale(0.32f); m_fields->m_thornHpLbl->setColor({ 220, 150, 255 }); m_fields->m_thornHpLbl->setPosition({ 2145.0f, 1245.0f }); m_objectLayer->addChild(m_fields->m_thornHpLbl, 5);
            }
            spawnEd(36, 2040.0f, 1020.0f, 0.85f, 3, { 120, 255, 150 }); spawnEd(36, 2145.0f, 1020.0f, 0.85f, 3, { 255, 215, 90 }); spawnEd(36, 2250.0f, 1020.0f, 0.85f, 3, { 220, 120, 255 });
            m_fields->m_thornObj = spawnEd(3903, 2145.0f, 1185.0f, 1.4f, 1, { 110, 50, 135 });
        }        if (m_fields->m_monitorRoomBuilt) {
            if (m_fields->m_mrRidePhase == 0 && px >= 1665.0f && py >= 1110.0f && py <= 1220.0f) {
                m_fields->m_mrRidePhase = 1; m_fields->m_mrRideTimer = 0.0f;
                for (auto* obj : CCArrayExt<GameObject*>(m_objects)) { if (obj && obj->getPositionX() >= 1705.0f && obj->getPositionX() <= 1795.0f && obj->getPositionY() >= 990.0f && obj->getPositionY() <= 1230.0f) { obj->m_isDisabled = true; obj->runAction(CCFadeOut::create(0.45f)); } }
                for (int i = 0; i < 4; i++) { if (auto* p = GameObject::createWithKey(8)) { p->setPosition({ 1695.0f + i * 30.0f, 1135.0f }); p->m_objectType = GameObjectType::Solid; p->calculateOrientedBox(); this->addObject(p); this->addToSection(p); if (m_objectLayer && p->getParent() != m_objectLayer) m_objectLayer->addChild(p, 4); m_fields->m_mrPlat[i] = p; } }
            }
                    if (m_fields->m_mrRidePhase == 1) { this->toggleGroup(136, false); this->toggleGroup(416, false);
            m_fields->m_mrRideTimer += dt;
            float t = std::min(m_fields->m_mrRideTimer / 1.15f, 1.0f);
            float bx = 1695.0f + t * 235.0f;
            for (int i = 0; i < 4; ++i) { if (m_fields->m_mrPlat[i]) m_fields->m_mrPlat[i]->setPosition({ bx + i * 30.0f, 1135.0f }); }
            CCPoint ridePos = CCPoint{ bx + 45.0f, 1154.0f };
            m_player1->m_yVelocity = 0.0; m_player1->setPosition(ridePos); m_player1->m_position = ridePos;
            if (t >= 1.0f) { m_fields->m_mrRidePhase = 2; m_fields->m_mrRideTimer = 0.0f; if (m_gameState.m_cameraPosition.x < 1860.0f) m_gameState.m_cameraPosition = CCPoint{ 1860.0f, 960.0f }; m_gameState.m_cameraPosition2 = CCPoint{ 1860.0f, 960.0f }; }
        } else if (m_fields->m_mrRidePhase == 2) {
            m_fields->m_mrRideTimer += dt;
            float t = std::min(m_fields->m_mrRideTimer / 1.35f, 1.0f);
            float cy = 1135.0f - t * 145.0f;
            for (int i = 0; i < 4; ++i) { if (m_fields->m_mrPlat[i]) m_fields->m_mrPlat[i]->setPosition({ 1885.0f + i * 30.0f, cy }); }
            CCPoint ridePos = CCPoint{ 1930.0f, cy + 19.0f };
            m_player1->m_yVelocity = 0.0; m_player1->setPosition(ridePos); m_player1->m_position = ridePos;
            if (t >= 1.0f) { m_fields->m_mrRidePhase = 3; for (int i = 0; i < 4; ++i) { if (m_fields->m_mrPlat[i]) { m_fields->m_mrPlat[i]->setRotation(90.0f); m_fields->m_mrPlat[i]->setPosition({ 1875.0f, 1095.0f - i * 30.0f }); } } }
            } else if (m_fields->m_mrRidePhase == 3 && px >= 1770.0f && py >= 950.0f && py <= 1350.0f) {
                float sx = 0.0f, sy = 0.0f;
                if (m_fields->m_btnState == 0 && std::abs(px - 2145.0f) < 18.0f && py <= 1012.0f) { m_fields->m_btnState = 1; m_fields->m_btnSinkTimer = 0.0f; if (m_fields->m_floorBtn) m_fields->m_floorBtn->setColor({ 60, 255, 90 }); if (m_fields->m_btnGlow) m_fields->m_btnGlow->setColor({ 60, 255, 90 }); if (m_fields->m_btnParticles) { m_fields->m_btnParticles->setStartColor({ 0.2f, 1.0f, 0.35f, 1.0f }); m_fields->m_btnParticles->setEndColor({ 0.0f, 0.9f, 0.2f, 0.0f }); } }
                if (m_fields->m_btnState == 1) { m_fields->m_btnSinkTimer += dt; float st = std::min(m_fields->m_btnSinkTimer / 1.4f, 1.0f); float by = 977.0f - st * 18.0f; if (m_fields->m_floorBtn) m_fields->m_floorBtn->setPositionY(by); if (m_fields->m_btnGlow) m_fields->m_btnGlow->setPositionY(by + 13.0f); if (m_fields->m_btnParticles) m_fields->m_btnParticles->setPositionY(by + 16.0f); sx = std::sin(m_fields->m_btnSinkTimer * 55.0f) * 3.5f; sy = std::cos(m_fields->m_btnSinkTimer * 48.0f) * 3.5f; if (st >= 1.0f) { m_fields->m_btnState = 2; if (m_fields->m_floorBtn) m_fields->m_floorBtn->setVisible(false); if (m_fields->m_btnGlow) m_fields->m_btnGlow->setVisible(false); if (m_fields->m_btnParticles) m_fields->m_btnParticles->stopSystem(); if (m_fields->m_thornReaction == 0) m_fields->m_thornReaction = 1; } }
                m_gameState.m_cameraPosition = CCPoint{ 1860.0f + sx, 960.0f + sy };
                if (m_fields->m_btnCooldown > 0.0f) m_fields->m_btnCooldown -= dt;
                if (m_fields->m_skillCooldown > 0.0f) m_fields->m_skillCooldown -= dt;
                if ((!m_player1->m_isOnGround) && m_fields->m_btnCooldown <= 0.0f && py >= 995.0f && py <= 1055.0f) {
                    if (std::abs(px - 2040.0f) < 22.0f) { m_fields->m_btnCooldown = 0.45f; m_fields->m_thornReaction = (m_fields->m_thornReaction + 1) % 3; if (isMonitorSyncActive()) Mod::get()->setSavedValue("mr_thorn_reaction", m_fields->m_thornReaction); }
                    else if (std::abs(px - 2145.0f) < 22.0f) { m_fields->m_btnCooldown = 0.45f; m_fields->m_thornHp = (m_fields->m_thornHp == 100) ? 50 : (m_fields->m_thornHp == 50 ? 1 : 100); if (isMonitorSyncActive()) Mod::get()->setSavedValue("mr_thorn_hp", m_fields->m_thornHp); }
                    else if (std::abs(px - 2250.0f) < 22.0f) { m_fields->m_btnCooldown = 0.45f; m_fields->m_thornSkill = (m_fields->m_thornSkill + 1) % 3; if (isMonitorSyncActive()) Mod::get()->setSavedValue("mr_thorn_skill", m_fields->m_thornSkill); }
                }
                if (m_fields->m_thornObj && m_fields->m_btnState == 2) {
                    float tx = std::clamp(2145.0f + (px - 2145.0f) * 0.65f, 2010.0f, 2280.0f); float ty = (!m_player1->m_isOnGround) ? 1215.0f : 1175.0f; m_fields->m_thornObj->setPosition({ tx, ty });
                    if (m_fields->m_thornHpLbl) { const char* st = m_fields->m_thornReaction == 2 ? "ENRAGED!" : (m_fields->m_thornReaction == 1 ? "AWAKE" : "Zzz"); const char* sk = m_fields->m_thornSkill == 2 ? "LASER" : (m_fields->m_thornSkill == 1 ? "SPIKES" : "FIREBALL"); m_fields->m_thornHpLbl->setString(fmt::format("THORN HP: {}/100 [{}] | {}", m_fields->m_thornHp, st, sk).c_str()); m_fields->m_thornHpLbl->setColor(m_fields->m_thornReaction == 2 ? ccColor3B{ 255, 90, 90 } : (m_fields->m_thornReaction == 1 ? ccColor3B{ 140, 255, 170 } : ccColor3B{ 220, 150, 255 })); }
                    if ((!m_player1->m_isOnGround) && m_fields->m_skillCooldown <= 0.0f) { m_fields->m_skillCooldown = 0.35f; m_fields->m_thornObj->setColor({ 255, 70, 90 }); if (auto* proj = GameObject::createWithKey(467)) { proj->setPosition({ tx, ty - 30.0f }); proj->setScale(0.75f); this->addObject(proj); if (m_objectLayer && proj->getParent() != m_objectLayer) m_objectLayer->addChild(proj, 3); } }
                    else if (m_player1->m_isOnGround) m_fields->m_thornObj->setColor({ 180, 80, 220 });
                }
            }
        }
                                if (m_fields->m_isHollow && isPlayThornActive() && m_player1) {
            int react = isMonitorSyncActive() ? Mod::get()->getSavedValue<int>("mr_thorn_reaction", 1) : 1;
            int maxHp = isMonitorSyncActive() ? Mod::get()->getSavedValue<int>("mr_thorn_hp", 100) : 100;
            int sk = isMonitorSyncActive() ? Mod::get()->getSavedValue<int>("mr_thorn_skill", 0) : 0;
            if (!m_fields->m_hollowThornInit) {
                m_fields->m_hollowThornInit = true;
                m_fields->m_hollowCurHp = maxHp;
                m_fields->m_realThornParts.clear();
                m_fields->m_realThornOffsets.clear();
                float sumX = 0.0f, sumY = 0.0f;
                int cnt = 0;
                for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                    if (!obj) continue;
                    bool is575 = false; if (obj->m_groups) { for (int gi = 0; gi < obj->m_groupCount; ++gi) { if ((*obj->m_groups)[gi] == 575) { is575 = true; break; } } } if (is575) {
                        obj->setVisible(true);
                        obj->setOpacity(255);
                        m_fields->m_realThornParts.push_back(obj);
                        sumX += obj->getPositionX();
                        sumY += obj->getPositionY();
                        cnt++;
                    }
                }
                if (cnt > 0) {
                    m_fields->m_realThornCenter = CCPoint{ sumX / cnt, sumY / cnt };
                    for (auto* part : m_fields->m_realThornParts) {
                        m_fields->m_realThornOffsets.push_back(part->getPosition() - m_fields->m_realThornCenter);
                    }
                    CCPoint arenaStart = CCPoint{ 4680.0f, 360.0f }; m_player1->setPosition(arenaStart); m_player1->m_position = arenaStart; m_gameState.m_cameraPosition = CCPoint{ 4520.0f, 240.0f };
                }
                m_player1->setVisible(false);
                m_player1->toggleFlyMode(true, true);
                auto win = CCDirector::sharedDirector()->getWinSize();
                const char* st = react == 2 ? "ENRAGED!" : (react == 1 ? "AWAKE" : "Zzz");
                const char* skName = sk == 2 ? "LASER" : (sk == 1 ? "SPIKES" : "FIREBALL");
                m_fields->m_hollowHpLbl = CCLabelBMFont::create(fmt::format("TCT BOSS ({} PARTS) | HP: {}/{} [{}] | {}", cnt, m_fields->m_hollowCurHp, maxHp, st, skName).c_str(), "goldFont.fnt");
                m_fields->m_hollowHpLbl->setScale(0.35f);
                m_fields->m_hollowHpLbl->setPosition({ win.width * 0.5f, win.height - 20.0f });
                this->addChild(m_fields->m_hollowHpLbl, 999);
            }
            m_player1->setVisible(false);
            CCPoint pPos = m_player1->getPosition();
            for (size_t i = 0; i < m_fields->m_realThornParts.size(); ++i) {
                if (m_fields->m_realThornParts[i]) {
                    m_fields->m_realThornParts[i]->setPosition(pPos + m_fields->m_realThornOffsets[i]);
                }
            }
            if (m_fields->m_hollowShotCd > 0.0f) m_fields->m_hollowShotCd -= dt;
            if ((!m_player1->m_isOnGround) && m_fields->m_hollowShotCd <= 0.0f) {
                m_fields->m_hollowShotCd = (react == 2) ? 0.22f : 0.35f;
                int attackGrp = (sk == 2) ? 105 : (sk == 1 ? 102 : 101);
                this->spawnGroup(attackGrp, 0.0, false, {}, -1, -1);
                if (m_effectManager) m_effectManager->spawnGroup(attackGrp, 0.0, false, {}, -1, -1);
            }
            return;
        }
        if (!isEarlyBombActive()) return;
        if (py < 1700.0f || px < 1200.0f || px > 1750.0f) m_fields->m_bridgeTimer = 0.0f;
        else m_fields->m_bridgeTimer += dt;

        if (m_fields->m_ebPhase == 0 && m_player1->m_isOnGround && m_fields->m_bridgeTimer > 0.12f && m_objectLayer) {
            m_fields->m_ebPhase = 1;
            FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
            auto bb = CCSprite::createWithSpriteFrameName("GJ_bigMoon_001.png");
            if (!bb) bb = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
            if (bb) {
                bb->setPosition({ 1310.0f, 1828.0f });
                bb->setScale(0.62f);
                bb->setColor({ 35, 175, 255 });
                m_objectLayer->addChild(bb, 55);
                m_fields->m_blueBombObj = bb;
            }
            auto glow = CCLayerColor::create({ 40, 185, 255, 155 }, 44.0f, 44.0f);
            glow->setPosition({ 1288.0f, 1806.0f });
            m_objectLayer->addChild(glow, 54);
            m_fields->m_blueGlow = glow;
        } else if (m_fields->m_ebPhase == 1) {
            if (std::abs(px - 1310.0f) < 34.0f && py < 1885.0f) m_fields->m_ebPhase = 2;
        } else if (m_fields->m_ebPhase == 2) {
            if (m_fields->m_blueBombObj) m_fields->m_blueBombObj->setPosition({ px + 14.0f, py + 5.0f });
            if (m_fields->m_blueGlow) m_fields->m_blueGlow->setPosition({ px - 8.0f, py - 17.0f });
            if (px >= 1495.0f) {
                m_fields->m_ebPhase = 3;
                m_fields->m_redBombTimer = 0.0f;
                if (m_fields->m_blueBombObj) m_fields->m_blueBombObj->setVisible(false);
                if (m_fields->m_blueGlow) m_fields->m_blueGlow->setVisible(false);
                FMODAudioEngine::sharedEngine()->stopAllEffects();
                FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
                int pg[] = { 96, 97, 98, 99, 100, 101, 144, 145, 146, 147, 282, 1000 };
                for (int g : pg) { this->toggleGroup(g, true); this->spawnGroup(g, 0.0, false, {}, -1, -1); if (m_effectManager) { m_effectManager->toggleGroup(g, true); m_effectManager->spawnGroup(g, 0.0, false, {}, -1, -1); } }
            }
        } else if (m_fields->m_ebPhase == 3) {
            m_fields->m_redBombTimer += dt;
            if (!m_fields->m_redBombObj && m_fields->m_redBombTimer >= 1.5f && m_objectLayer) {
                FMODAudioEngine::sharedEngine()->stopAllEffects();
                auto rb = CCSprite::createWithSpriteFrameName("GJ_bigMoon_001.png");
                if (!rb) rb = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
                if (rb) {
                    rb->setPosition({ 1620.0f, 1852.0f });
                    rb->setScale(2.15f);
                    rb->setColor({ 240, 25, 25 });
                    rb->runAction(CCRepeatForever::create(CCSequence::create(CCScaleTo::create(0.22f, 2.45f), CCScaleTo::create(0.22f, 2.05f), nullptr)));
                    m_objectLayer->addChild(rb, 60);
                    m_fields->m_redBombObj = rb;
                }
            }
            if (m_fields->m_redBombObj && m_fields->m_redBombTimer >= 3.2f) {
                m_fields->m_ebPhase = 4;
                m_fields->m_redBombObj->setVisible(false);
                FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
                auto win = CCDirector::sharedDirector()->getWinSize();
                auto flash = CCLayerColor::create({ 255, 225, 40, 255 }, win.width, win.height);
                this->addChild(flash, 998);
                flash->runAction(CCSequence::create(CCFadeOut::create(1.1f), CCRemoveSelf::create(), nullptr));
                if (auto* pts = CCParticleSun::create()) {
                    pts->setPosition({ win.width * 0.5f, win.height * 0.5f });
                    pts->setScale(3.5f); this->addChild(pts, 999);
                    pts->runAction(CCSequence::create(CCDelayTime::create(1.1f), CCRemoveSelf::create(), nullptr));
                }
            }
        }
    }
};
