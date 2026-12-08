#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelAreaInnerLayer.hpp>

using namespace geode::prelude;

static bool isEarlyBombActive() {
    return Mod::get()->getSavedValue<bool>("tower_early_bomb_active", false);
}

static bool isPlayThornActive() { return Mod::get()->getSavedValue<bool>("secret_play_cursed_thorn", false); }
static void togglePlayThorn() { Mod::get()->setSavedValue("secret_play_cursed_thorn", !isPlayThornActive()); }
static CCSprite* makePlayThornSprite(float w) {
    auto s = CCSprite::create(Mod::get()->expandSpriteName("play_cursed_thorn_icon.png").c_str());
    if (!s) s = CCSprite::create(Mod::get()->expandSpriteName("monitor_room_icon.png").c_str());
    if (!s) s = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
    if (s && s->getContentSize().width > 0.0f) { s->setScaleX(w / s->getContentSize().width); s->setScaleY((w * 0.58f) / s->getContentSize().height); }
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
    CCLabelBMFont* m_bodyLabel = nullptr;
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

        auto verLbl = CCLabelBMFont::create("v1.0.0", "bigFont.fnt");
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
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(SecretDetailPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 208.0f, win.height * 0.5f + 120.0f });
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
        m_descTabBtn->setPosition({ win.width * 0.5f + 16.0f, win.height * 0.5f + 98.0f });
        m_buttonMenu->addChild(m_descTabBtn);

        auto logSpr = ButtonSprite::create("CHANGELOG", 82, true, "bigFont.fnt", m_showingChangelog ? "GJ_button_01.png" : "GJ_button_04.png", 22.0f, 0.34f);
        m_logTabBtn = CCMenuItemSpriteExtra::create(logSpr, this, menu_selector(SecretDetailPopup::onShowLog));
        m_logTabBtn->setPosition({ win.width * 0.5f + 128.0f, win.height * 0.5f + 98.0f });
        m_buttonMenu->addChild(m_logTabBtn);

        if (!m_showingChangelog) {
            m_bodyLabel->setString(
                "Early Bomb (v1.0.0)\n"
                "Why wait for the end of the speech\n"
                "when you can blow everything up?\n\n"
                "What it does:\n"
                "Usually the blue bomb drops after\n"
                "'Another time!'. Here it drops early\n"
                "when the Bot talks! Throw it at him\n"
                "to blow him up—enraged with orange\n"
                "eyes, the skeleton throws a giant\n"
                "red bomb that blasts you in Robot\n"
                "mode straight into the cyan spikes!\n\n"
                "How to find it:\n"
                "Rush to the final bridge in The Cellar,\n"
                "grab the early blue bomb, and boom!"
            );
        } else {
            m_bodyLabel->setString(
                "v1.0.0 - First Release\n"
                "- Added Early Bomb in The Cellar!\n"
                "- Drops the blue bomb right when\n"
                "  the Bot starts his big speech.\n"
                "- Custom red bomb & angry\n"
                "  skeleton icon included!"
            );
        }
    }

    void onShowDesc(CCObject*) { m_showingChangelog = false; refreshTabs(); }
    void onShowLog(CCObject*) { m_showingChangelog = true; refreshTabs(); }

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
        m_buttonMenu->addChild(m_toggleBtn); if (m_secretId == 2) { if (m_showingChangelog) { m_bodyLabel->setString("Play as The Cursed Thorn Changelog\n\nv1.0.0\n• Added playable Cursed Thorn mode in The Secret Hollow.\n• Added live sync with Monitor Room Gear Settings.\n• Added boss projectiles, HP bar & Rage states."); } else { m_bodyLabel->setString("Become The Cursed Thorn in The Secret Hollow!\nFly freely across the boss arena, unleash\ndark fireballs & lasers, and inherit your\nMonitor Room HP, Rage & Skill settings!\n\nCreated by Janis25."); } return; } if (m_secretId == 1) { auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png"); gearSpr->setScale(0.65f); auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(SecretDetailPopup::onOpenMrSettings)); gearBtn->setPosition({ win.width * 0.5f - 135.0f, win.height * 0.5f - 36.0f }); m_buttonMenu->addChild(gearBtn); }
    }

    void onOpenMrSettings(CCObject*) { MonitorRoomSettingsPopup::create()->show(); } void onToggleClick(CCObject*) {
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
    CCMenuItemSpriteExtra* m_checkBtn = nullptr; CCMenuItemSpriteExtra* m_mrCheckBtn = nullptr; CCMenuItemSpriteExtra* m_ptCheckBtn = nullptr; float m_cellarCy = 0.0f;

    void addFloorHeader(const char* name, float y) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto lbl = CCLabelBMFont::create(name, "goldFont.fnt");
        lbl->setAnchorPoint({ 0.0f, 0.5f });
        lbl->setScale(0.52f);
        lbl->setPosition({ win.width * 0.5f - 175.0f, y });
        m_mainLayer->addChild(lbl);
    }

    void addEmptyFloorNote(float y) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto lbl = CCLabelBMFont::create("Nothing yet...", "chatFont.fnt");
        lbl->setAnchorPoint({ 0.0f, 0.5f });
        lbl->setOpacity(140);
        lbl->setScale(0.58f);
        lbl->setPosition({ win.width * 0.5f - 160.0f, y });
        m_mainLayer->addChild(lbl);
    }

    bool init() {
        if (!FLAlertLayer::init(150)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 400.0f, 268.0f });
        bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg, -1);

        auto title = CCLabelBMFont::create("The Tower - Secrets", "goldFont.fnt");
        title->setScale(0.72f);
        title->setPosition({ win.width * 0.5f, win.height * 0.5f + 114.0f });
        m_mainLayer->addChild(title);

        float cy = win.height * 0.5f;
        addFloorHeader("The Tower", cy + 88.0f);
        addEmptyFloorNote(cy + 71.0f);

        addFloorHeader("The Sewers", cy + 48.0f);
        addEmptyFloorNote(cy + 31.0f);

        addFloorHeader("The Cellar", cy + 8.0f);

        auto rowCard = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        rowCard->setColor({ 25, 30, 48 });
        rowCard->setOpacity(210);
        rowCard->setContentSize({ 356.0f, 46.0f });
        rowCard->setPosition({ win.width * 0.5f, cy - 24.0f });
        m_mainLayer->addChild(rowCard);

        if (auto icon = makeEarlyBombSprite(42.0f)) {
            icon->setPosition({ win.width * 0.5f - 148.0f, cy - 24.0f });
            m_mainLayer->addChild(icon);
        }

        auto secretName = CCLabelBMFont::create("Early Bomb", "bigFont.fnt");
        secretName->setAnchorPoint({ 0.0f, 0.5f });
        secretName->setScale(0.44f);
        secretName->setPosition({ win.width * 0.5f - 118.0f, cy - 17.0f });
        m_mainLayer->addChild(secretName);

        auto secretVer = CCLabelBMFont::create("v1.0.0", "bigFont.fnt");
        secretVer->setAnchorPoint({ 0.0f, 0.5f });
        secretVer->setColor({ 110, 215, 255 });
        secretVer->setScale(0.28f);
        secretVer->setPosition({ win.width * 0.5f - 118.0f, cy - 33.0f });
        m_mainLayer->addChild(secretVer);

        m_cellarCy = cy; auto mrCard = cocos2d::extension::CCScale9Sprite::create("square02b_001.png"); mrCard->setContentSize({ 370.0f, 44.0f }); mrCard->setColor({ 20, 20, 30 }); mrCard->setOpacity(210); mrCard->setPosition({ win.width * 0.5f, cy - 72.0f }); m_mainLayer->addChild(mrCard); if (auto mrIcon = makeMonitorRoomSprite(54.0f)) { mrIcon->setPosition({ win.width * 0.5f - 146.0f, cy - 72.0f }); m_mainLayer->addChild(mrIcon); } auto mrName = CCLabelBMFont::create("Monitor Room", "bigFont.fnt"); mrName->setAnchorPoint({ 0.0f, 0.5f }); mrName->setScale(0.42f); mrName->setPosition({ win.width * 0.5f - 114.0f, cy - 65.0f }); m_mainLayer->addChild(mrName); auto mrVer = CCLabelBMFont::create("v1.0.0", "bigFont.fnt"); mrVer->setAnchorPoint({ 0.0f, 0.5f }); mrVer->setScale(0.32f); mrVer->setColor({ 110, 215, 255 }); mrVer->setPosition({ win.width * 0.5f - 114.0f, cy - 81.0f }); m_mainLayer->addChild(mrVer); addFloorHeader("The Secret Hollow", cy - 104.0f); auto ptCard = cocos2d::extension::CCScale9Sprite::create("square02b_001.png"); ptCard->setContentSize({ 370.0f, 44.0f }); ptCard->setColor({ 20, 20, 30 }); ptCard->setOpacity(210); ptCard->setPosition({ win.width * 0.5f, cy - 134.0f }); m_mainLayer->addChild(ptCard); if (auto ptIcon = makePlayThornSprite(54.0f)) { ptIcon->setPosition({ win.width * 0.5f - 146.0f, cy - 134.0f }); m_mainLayer->addChild(ptIcon); } auto ptName = CCLabelBMFont::create("Play as The Cursed Thorn", "bigFont.fnt"); ptName->setAnchorPoint({ 0.0f, 0.5f }); ptName->setScale(0.36f); ptName->setPosition({ win.width * 0.5f - 114.0f, cy - 127.0f }); m_mainLayer->addChild(ptName); auto ptVer = CCLabelBMFont::create("v1.0.0", "bigFont.fnt"); ptVer->setAnchorPoint({ 0.0f, 0.5f }); ptVer->setScale(0.32f); ptVer->setColor({ 110, 215, 255 }); ptVer->setPosition({ win.width * 0.5f - 114.0f, cy - 143.0f }); m_mainLayer->addChild(ptVer);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu, 10);

        auto viewSpr = ButtonSprite::create("VIEW", 46, true, "bigFont.fnt", "GJ_button_04.png", 22.0f, 0.40f);
        auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(TowerSecretsListPopup::onViewSecret));
        viewBtn->setPosition({ win.width * 0.5f + 138.0f, cy - 24.0f });
        m_buttonMenu->addChild(viewBtn); auto mrViewSpr = ButtonSprite::create("VIEW", 46, true, "bigFont.fnt", "GJ_button_04.png", 22.0f, 0.40f); auto mrViewBtn = CCMenuItemSpriteExtra::create(mrViewSpr, this, menu_selector(TowerSecretsListPopup::onViewMonitorRoom)); mrViewBtn->setPosition({ win.width * 0.5f + 138.0f, cy - 72.0f }); m_buttonMenu->addChild(mrViewBtn); auto ptViewSpr = ButtonSprite::create("VIEW", 46, true, "bigFont.fnt", "GJ_button_04.png", 22.0f, 0.40f); auto ptViewBtn = CCMenuItemSpriteExtra::create(ptViewSpr, this, menu_selector(TowerSecretsListPopup::onViewPlayThorn)); ptViewBtn->setPosition({ win.width * 0.5f + 138.0f, cy - 134.0f }); m_buttonMenu->addChild(ptViewBtn);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(TowerSecretsListPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 194.0f, win.height * 0.5f + 126.0f });
        m_buttonMenu->addChild(closeBtn);

        refreshCheckbox();
        return true;
    }

    void refreshCheckbox() {
        if (m_checkBtn) { m_checkBtn->removeFromParent(); m_checkBtn = nullptr; }
        auto win = CCDirector::sharedDirector()->getWinSize();
    bool active = isEarlyBombActive();
        auto chkSpr = CCSprite::createWithSpriteFrameName(active ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        chkSpr->setScale(0.70f);
        m_checkBtn = CCMenuItemSpriteExtra::create(chkSpr, this, menu_selector(TowerSecretsListPopup::onToggleRow));
        m_checkBtn->setPosition({ win.width * 0.5f + 86.0f, win.height * 0.5f - 24.0f });
        m_buttonMenu->addChild(m_checkBtn); if (m_mrCheckBtn) { m_mrCheckBtn->removeFromParent(); m_mrCheckBtn = nullptr; } auto mrChkSpr = CCSprite::createWithSpriteFrameName(isMonitorRoomActive() ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png"); mrChkSpr->setScale(0.70f); m_mrCheckBtn = CCMenuItemSpriteExtra::create(mrChkSpr, this, menu_selector(TowerSecretsListPopup::onToggleMonitorRow)); m_mrCheckBtn->setPosition({ win.width * 0.5f + 86.0f, m_cellarCy - 72.0f }); m_buttonMenu->addChild(m_mrCheckBtn); if (m_ptCheckBtn) { m_ptCheckBtn->removeFromParent(); m_ptCheckBtn = nullptr; } auto ptChkSpr = CCSprite::createWithSpriteFrameName(isPlayThornActive() ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png"); ptChkSpr->setScale(0.70f); m_ptCheckBtn = CCMenuItemSpriteExtra::create(ptChkSpr, this, menu_selector(TowerSecretsListPopup::onTogglePlayThornRow)); m_ptCheckBtn->setPosition({ win.width * 0.5f + 86.0f, m_cellarCy - 134.0f }); m_buttonMenu->addChild(m_ptCheckBtn);
    }

    void onToggleRow(CCObject*) { toggleEarlyBomb(); refreshCheckbox(); } void onToggleMonitorRow(CCObject*) { toggleMonitorRoom(); refreshCheckbox(); } void onViewMonitorRoom(CCObject*) { SecretDetailPopup::create(1, [this]() { refreshCheckbox(); })->show(); } void onTogglePlayThornRow(CCObject*) { togglePlayThorn(); refreshCheckbox(); } void onViewPlayThorn(CCObject*) { SecretDetailPopup::create(2, [this]() { refreshCheckbox(); })->show(); }
    void onViewSecret(CCObject*) { SecretDetailPopup::create(0, [this]() { refreshCheckbox(); })->show(); } void onClose(CCObject*) { this->keyBackClicked(); }

public:
    static TowerSecretsListPopup* create() {
        auto ret = new TowerSecretsListPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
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

class $modify(EarlyBombCellarHook, PlayLayer) {
    struct Fields {
        bool m_active = false; bool m_bombTriggered = false; bool m_monitorRoomBuilt = false;
        int m_mrRidePhase = 0; float m_mrRideTimer = 0.0f; GameObject* m_mrPlat[4] = { nullptr, nullptr, nullptr, nullptr };
        GameObject* m_thornObj = nullptr; GameObject* m_floorBtn = nullptr; CCLayerColor* m_btnGlow = nullptr;
        CCParticleSystemQuad* m_btnParticles = nullptr; int m_btnState = 0; float m_btnSinkTimer = 0.0f;
        CCLabelBMFont* m_thornHpLbl = nullptr; float m_skillCooldown = 0.0f; float m_btnCooldown = 0.0f;
        int m_thornReaction = 0; int m_thornHp = 100; int m_thornSkill = 0; float m_bridgeTimer = 0.0f;
        CCLabelBMFont* m_coordLbl = nullptr;
    };
    void ensureCellarHUD() {
        if (!m_level) return;
        std::string name = m_level->m_levelName;
        if (m_level->m_levelID == 5003 || name.find("Cellar") != std::string::npos) {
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
        PlayLayer::resetLevel();
        m_fields->m_bombTriggered = false; m_fields->m_monitorRoomBuilt = false; m_fields->m_mrRidePhase = 0; m_fields->m_mrRideTimer = 0.0f;
        for (int i = 0; i < 4; i++) m_fields->m_mrPlat[i] = nullptr;
        m_fields->m_thornObj = nullptr; m_fields->m_floorBtn = nullptr; m_fields->m_btnGlow = nullptr; m_fields->m_btnParticles = nullptr;
        m_fields->m_btnState = 0; m_fields->m_btnSinkTimer = 0.0f; m_fields->m_thornHpLbl = nullptr; m_fields->m_skillCooldown = 0.0f; m_fields->m_btnCooldown = 0.0f;
        m_fields->m_thornReaction = Mod::get()->getSavedValue<int>("mr_thorn_reaction", 0);
        m_fields->m_thornHp = Mod::get()->getSavedValue<int>("mr_thorn_hp", 100);
        m_fields->m_thornSkill = Mod::get()->getSavedValue<int>("mr_thorn_skill", 0);
        m_fields->m_bridgeTimer = 0.0f;
    }    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_fields->m_active) ensureCellarHUD();
        if (!m_fields->m_active || !m_player1) return;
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
            if (m_fields->m_mrRidePhase == 1) {
                m_fields->m_mrRideTimer += dt; float t = std::min(m_fields->m_mrRideTimer / 1.35f, 1.0f); float bx = 1695.0f + t * 165.0f;
                for (int i = 0; i < 4; i++) if (m_fields->m_mrPlat[i]) m_fields->m_mrPlat[i]->setPosition({ bx + i * 30.0f, 1135.0f });
                m_player1->setPosition({ bx + 45.0f, 1152.0f }); m_gameState.m_cameraPosition = CCPoint{ bx - 90.0f, 990.0f };
                if (t >= 1.0f) { m_fields->m_mrRidePhase = 2; m_fields->m_mrRideTimer = 0.0f; }
            } else if (m_fields->m_mrRidePhase == 2) {
                m_fields->m_mrRideTimer += dt; float t = std::min(m_fields->m_mrRideTimer / 1.25f, 1.0f); float cy = 1135.0f - t * 140.0f;
                for (int i = 0; i < 4; i++) if (m_fields->m_mrPlat[i]) m_fields->m_mrPlat[i]->setPosition({ 1860.0f, cy - i * 30.0f });
                m_player1->setPosition({ 1860.0f, cy + 17.0f }); m_gameState.m_cameraPosition = CCPoint{ 1860.0f, 960.0f };
                if (t >= 1.0f) { m_fields->m_mrRidePhase = 3; for (int i = 0; i < 4; i++) if (m_fields->m_mrPlat[i]) m_fields->m_mrPlat[i]->setVisible(false); }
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
        if (!isEarlyBombActive()) return;
        if (py < 1700.0f || px < 1200.0f || px > 1750.0f) m_fields->m_bridgeTimer = 0.0f; else m_fields->m_bridgeTimer += dt;
        if (!m_fields->m_bombTriggered && m_player1->m_isOnGround && m_fields->m_bridgeTimer > 0.15f) {
            m_fields->m_bombTriggered = true; int pg[] = { 96, 97, 98, 99, 100, 101, 144, 145, 146, 147, 282, 1000 };
            for (int g : pg) { this->toggleGroup(g, true); this->spawnGroup(g, 0.0, false, {}, -1, -1); if (m_effectManager) { m_effectManager->toggleGroup(g, true); m_effectManager->spawnGroup(g, 0.0, false, {}, -1, -1); } }
            for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                if (!obj) continue;
                if (obj->m_objectID == 2065 && std::abs(obj->getPositionY() - 1855.0f) < 20.0f) { obj->setVisible(true); obj->triggerObject(this, 0, nullptr); }
                bool in139 = false; if (obj->m_groups) for (int i = 0; i < obj->m_groupCount; i++) if ((*obj->m_groups)[i] == 139) in139 = true;
                if (auto* eff = typeinfo_cast<EffectGameObject*>(obj)) if ((obj->m_objectID == 1006 && eff->m_targetGroupID == 1000) || (in139 && (obj->m_objectID == 3602 || obj->m_objectID == 1006 || obj->m_objectID == 901 || obj->m_objectID == 1268 || obj->m_objectID == 1585))) { eff->triggerObject(this, 0, nullptr); eff->m_isDisabled = true; eff->m_isActivated = true; }
            }
        }
    }
};