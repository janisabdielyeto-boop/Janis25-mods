#include <fstream>
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

static bool isRevMadnessOn() { return Mod::get()->getSavedValue<bool>("rev_madness_on", true); }
static void toggleRevMadness() { Mod::get()->setSavedValue("rev_madness_on", !isRevMadnessOn()); }
static bool isOffTrackOn() { return Mod::get()->getSavedValue<bool>("off_track_on", true); }
static void toggleOffTrack() { Mod::get()->setSavedValue("off_track_on", !isOffTrackOn()); }
static bool g_triggerEndRewind = false;

struct RewindFrame {
    float x;
    float y;
    float rotation;
    bool isUpsideDown;
    bool isShip;
    unsigned int musicMS;
};

static bool isPhantomVoidOn() { return Mod::get()->getSavedValue<bool>("phantom_void_on", true); } static void togglePhantomVoid() { Mod::get()->setSavedValue("phantom_void_on", !isPhantomVoidOn()); } static int countTotalCreatedSecrets() { return 3; } static int countFoundMainSecrets() {
    int c = 0;
    if (Mod::get()->getSavedValue<bool>("found_rev_madness", false)) c++;
    if (Mod::get()->getSavedValue<bool>("found_off_track", false)) c++; if (Mod::get()->getSavedValue<bool>("found_phantom_void", false)) c++;
    return c;
}

class MainSecretViewPopup : public FLAlertLayer {
protected:
    ScrollLayer* m_scroll = nullptr; float m_contentH = 0.0f; cocos2d::extension::CCScale9Sprite* m_thumb = nullptr;
    std::function<void()> m_onBack;

    bool init(int idx, std::function<void()> onBack) {
        if (!FLAlertLayer::init(160)) return false;
        m_onBack = onBack;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 380.0f, 240.0f });
        bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg);

        const char* titleStr = (idx == 0) ? "1. Reverse Madness" : (idx == 1 ? "2. Off-Track Ceiling" : "3. Phantom Void");
        auto title = CCLabelBMFont::create(titleStr, "goldFont.fnt");
        title->setScale(0.62f);
        title->setPosition({ win.width * 0.5f, win.height * 0.5f + 98.0f });
        m_mainLayer->addChild(title);

        auto box = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        box->setContentSize({ 344.0f, 142.0f });
        box->setColor({ 18, 28, 52 });
        box->setOpacity(220);
        box->setPosition({ win.width * 0.5f, win.height * 0.5f + 4.0f });
        m_mainLayer->addChild(box);

        float clipW = 328.0f;
        float clipH = 132.0f;
        m_scroll = ScrollLayer::create({ clipW, clipH });
        m_scroll->setPosition({ win.width * 0.5f, win.height * 0.5f + 4.0f });
        m_mainLayer->addChild(m_scroll, 5); auto track = cocos2d::extension::CCScale9Sprite::create("square02b_001.png"); track->setContentSize({ 16.0f, 392.0f }); track->setScale(0.5f); track->setColor({ 62, 31, 14 }); track->setPosition({ win.width * 0.5f + 196.0f, win.height * 0.5f - 10.0f }); m_mainLayer->addChild(track, 9); m_thumb = cocos2d::extension::CCScale9Sprite::create("square02b_001.png"); m_thumb->setContentSize({ 10.0f, 88.0f }); m_thumb->setScale(0.5f); m_thumb->setColor({ 130, 135, 145 }); m_thumb->setPosition({ win.width * 0.5f + 196.0f, win.height * 0.5f + 66.0f }); m_mainLayer->addChild(m_thumb, 10); this->scheduleUpdate();

        std::string txt = (idx == 0)
            ? "LEVEL: Stereo Madness (Level 1)\n\nHOW TO TRIGGER:\n1. Check Reverse Madness [V].\n2. Beat Stereo Madness up to 100%.\n3. Press the green circular << button\n   on the LEVEL COMPLETE! screen!\n\nWHAT HAPPENS:\nA white flash and a << hole wipe sweep\nleft, pulling the end wall and music\nbackwards so you play in reverse!"
            : (idx == 1
            ? "LEVEL: Back on Track (Level 2)\n\nHOW TO TRIGGER:\n1. Check Off-Track Ceiling [V].\n2. Around 35% (before the ship portal),\n   jump above the yellow jump pad!\n\nWHAT HAPPENS:\nGravity flips into a hidden golden\nceiling route above the level until 75%!"
            : "LEVEL: Cant Let Go (Level 6)\n\nHOW TO TRIGGER:\n1. Check Phantom Void [V].\n2. At 62% during the dark ship section,\n   fly above the floating pillar through\n   the fake ceiling spike!\n\nWHAT HAPPENS:\nEnter a hidden neon-violet void above\nthe ceiling from 62% to 70%!");

        auto lbl = CCLabelBMFont::create(txt.c_str(), "bigFont.fnt");
        lbl->setAnchorPoint({ 0.0f, 1.0f });
        lbl->setScale(0.31f);
        float textH = std::max(clipH, lbl->getContentSize().height * 0.31f + 16.0f);
        auto content = m_scroll->m_contentLayer;
        content->setContentSize({ clipW, textH });
        content->setAnchorPoint({ 0.0f, 0.0f });
        content->setPosition({ 0.0f, 0.0f });
        lbl->setPosition({ 8.0f, textH - 6.0f });
        content->addChild(lbl);
        m_scroll->moveToTop();

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu, 10);

        auto okSpr = ButtonSprite::create("OK", 54, true, "goldFont.fnt", "GJ_button_01.png", 28.0f, 0.55f);
        auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(MainSecretViewPopup::onClose));
        okBtn->setPosition({ win.width * 0.5f, win.height * 0.5f - 92.0f });
        m_buttonMenu->addChild(okBtn);
        return true;
    }

    void onClose(CCObject*) { auto cb = m_onBack; this->removeFromParentAndCleanup(true); if (cb) cb(); }
public:
    static MainSecretViewPopup* create(int idx, std::function<void()> onBack) {
        auto r = new MainSecretViewPopup();
        if (r && r->init(idx, onBack)) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r); return nullptr;
    }
};
class MainLevelsSecretsPopup : public FLAlertLayer {
protected:
    ScrollLayer* m_scroll = nullptr; float m_contentH = 0.0f; cocos2d::extension::CCScale9Sprite* m_thumb = nullptr;
    CCMenu* m_scrollMenu = nullptr;
    CCMenuItemSpriteExtra* m_chkRev = nullptr;
    CCMenuItemSpriteExtra* m_chkOff = nullptr;
    float m_yRev = 0.0f;
    float m_yOff = 0.0f; CCMenuItemSpriteExtra* m_chkPhant = nullptr; float m_yPhant = 0.0f; float m_contentH = 0.0f; cocos2d::extension::CCScale9Sprite* m_thumb = nullptr;

    bool init() {
        if (!FLAlertLayer::init(150)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 410.0f, 258.0f });
        bg->setPosition({ win.width * 0.5f, win.height * 0.5f });
        m_mainLayer->addChild(bg);

        auto title = CCLabelBMFont::create("Main Levels - Secrets", "goldFont.fnt");
        title->setScale(0.66f);
        title->setPosition({ win.width * 0.5f, win.height * 0.5f + 111.0f });
        m_mainLayer->addChild(title);

        auto frame = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        frame->setContentSize({ 382.0f, 204.0f });
        frame->setColor({ 16, 32, 64 });
        frame->setOpacity(210);
        frame->setPosition({ win.width * 0.5f, win.height * 0.5f - 10.0f });
        m_mainLayer->addChild(frame);

        float clipW = 374.0f;
        float clipH = 196.0f;
        m_scroll = ScrollLayer::create({ clipW, clipH });
        m_scroll->setPosition({ win.width * 0.5f, win.height * 0.5f - 10.0f });
        m_mainLayer->addChild(m_scroll, 5); auto track = cocos2d::extension::CCScale9Sprite::create("square02b_001.png"); track->setContentSize({ 16.0f, 392.0f }); track->setScale(0.5f); track->setColor({ 62, 31, 14 }); track->setPosition({ win.width * 0.5f + 196.0f, win.height * 0.5f - 10.0f }); m_mainLayer->addChild(track, 9); m_thumb = cocos2d::extension::CCScale9Sprite::create("square02b_001.png"); m_thumb->setContentSize({ 10.0f, 88.0f }); m_thumb->setScale(0.5f); m_thumb->setColor({ 130, 135, 145 }); m_thumb->setPosition({ win.width * 0.5f + 196.0f, win.height * 0.5f + 66.0f }); m_mainLayer->addChild(m_thumb, 10); this->scheduleUpdate();

        const char* levels[22] = {
            "1. Stereo Madness", "2. Back on Track", "3. Polargeist", "4. Dry Out",
            "5. Base After Base", "6. Cant Let Go", "7. Jumper", "8. Time Machine",
            "9. Cycles", "10. xStep", "11. Clutterfunk", "12. Theory of Everything",
            "13. Electroman Adventures", "14. Clubstep", "15. Electrodynamix", "16. Hexagon Force",
            "17. Blast Processing", "18. Theory of Everything 2", "19. Geometrical Dominator",
            "20. Deadlocked", "21. Fingerdash", "22. Dash"
        };

        float contentH = 3.0f * 58.0f + 19.0f * 36.0f + 16.0f; m_contentH = contentH;
        auto content = m_scroll->m_contentLayer;
        content->setContentSize({ clipW, contentH }); content->setAnchorPoint({ 0.0f, 0.0f }); content->setPosition({ 0.0f, 0.0f });

        m_scrollMenu = CCMenu::create();
        m_scrollMenu->setContentSize({ clipW, contentH }); m_scrollMenu->setPosition({ 0.0f, 0.0f });
        content->addChild(m_scrollMenu, 25);

        float cy = contentH - 12.0f;
        for (int i = 0; i < 22; ++i) {
            auto hdr = CCLabelBMFont::create(levels[i], "goldFont.fnt");
            hdr->setAnchorPoint({ 0.0f, 0.5f });
            hdr->setScale(0.42f);
            hdr->setPosition({ 10.0f, cy });
            content->addChild(hdr);

            if (i == 0 || i == 1 || i == 5) {
                float rowY = cy - 23.0f;
                if (i == 0) m_yRev = rowY; else if (i == 1) m_yOff = rowY; else m_yPhant = rowY;
                auto card = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
                card->setContentSize({ 420.0f, 36.0f }); card->setScale(0.85f);
                card->setColor({ 10, 18, 36 });
                card->setOpacity(215);
                card->setPosition({ clipW * 0.5f, rowY });
                content->addChild(card, -1);

                auto sName = CCLabelBMFont::create(i == 0 ? "Reverse Madness" : (i == 1 ? "Off-Track Ceiling" : "Phantom Void"), "bigFont.fnt");
                sName->setAnchorPoint({ 0.0f, 0.5f });
                sName->setScale(0.35f);
                sName->setPosition({ 18.0f, rowY });
                content->addChild(sName);

                auto vSpr = ButtonSprite::create("VIEW", 44, true, "bigFont.fnt", "GJ_button_04.png", 20.0f, 0.38f);
                auto vBtn = CCMenuItemSpriteExtra::create(vSpr, this, i == 0 ? menu_selector(MainLevelsSecretsPopup::onViewRev) : (i == 1 ? menu_selector(MainLevelsSecretsPopup::onViewOff) : menu_selector(MainLevelsSecretsPopup::onViewPhant)));
                vBtn->setPosition({ 326.0f, rowY });
                m_scrollMenu->addChild(vBtn);
                cy -= 58.0f;
            } else {
                auto none = CCLabelBMFont::create("Nothing yet...", "bigFont.fnt");
                none->setAnchorPoint({ 0.0f, 0.5f });
                none->setScale(0.28f);
                none->setColor({ 175, 185, 210 });
                none->setPosition({ 18.0f, cy - 15.0f });
                content->addChild(none);
                cy -= 36.0f;
            }
        }
        m_scroll->moveToTop();

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(m_buttonMenu, 15);
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.82f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(MainLevelsSecretsPopup::onClose));
        closeBtn->setPosition({ win.width * 0.5f - 202.0f, win.height * 0.5f + 126.0f });
        m_buttonMenu->addChild(closeBtn);

        refreshChecks();
        return true;
    }

    void refreshChecks() {
        if (m_chkRev) { m_chkRev->removeFromParent(); m_chkRev = nullptr; }
        if (m_chkOff) { m_chkOff->removeFromParent(); m_chkOff = nullptr; } if (m_chkPhant) { m_chkPhant->removeFromParent(); m_chkPhant = nullptr; }
        auto s1 = CCSprite::createWithSpriteFrameName(isRevMadnessOn() ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        s1->setScale(0.65f);
        m_chkRev = CCMenuItemSpriteExtra::create(s1, this, menu_selector(MainLevelsSecretsPopup::onTogRev));
        m_chkRev->setPosition({ 278.0f, m_yRev });
        m_scrollMenu->addChild(m_chkRev);

        auto s2 = CCSprite::createWithSpriteFrameName(isOffTrackOn() ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        s2->setScale(0.65f);
        m_chkOff = CCMenuItemSpriteExtra::create(s2, this, menu_selector(MainLevelsSecretsPopup::onTogOff));
        m_chkOff->setPosition({ 278.0f, m_yOff });
        m_scrollMenu->addChild(m_chkOff); auto s3 = CCSprite::createWithSpriteFrameName(isPhantomVoidOn() ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png"); s3->setScale(0.65f); m_chkPhant = CCMenuItemSpriteExtra::create(s3, this, menu_selector(MainLevelsSecretsPopup::onTogPhant)); m_chkPhant->setPosition({ 278.0f, m_yPhant }); m_scrollMenu->addChild(m_chkPhant);
    }

    void onTogRev(CCObject*) { toggleRevMadness(); refreshChecks(); }
    void onTogOff(CCObject*) { toggleOffTrack(); refreshChecks(); } void onTogPhant(CCObject*) { togglePhantomVoid(); refreshChecks(); }
    void onViewRev(CCObject*) { MainSecretViewPopup::create(0, [=]() { refreshChecks(); })->show(); }
    void onViewOff(CCObject*) { MainSecretViewPopup::create(1, [=]() { refreshChecks(); })->show(); } void onViewPhant(CCObject*) { MainSecretViewPopup::create(2, [=]() { refreshChecks(); })->show(); }
    void update(float dt) override { FLAlertLayer::update(dt); if (m_scroll && m_thumb && m_contentH > 196.0f) { float maxScroll = m_contentH - 196.0f; float cur = std::clamp(-m_scroll->m_contentLayer->getPositionY(), 0.0f, maxScroll); float t = 1.0f - (cur / maxScroll); auto win = CCDirector::sharedDirector()->getWinSize(); float topY = win.height * 0.5f + 66.0f; float botY = win.height * 0.5f - 86.0f; m_thumb->setPositionY(botY + t * (topY - botY)); } } void onClose(CCObject*) { this->keyBackClicked(); }
public:
    static MainLevelsSecretsPopup* create() {
        auto r = new MainLevelsSecretsPopup();
        if (r && r->init()) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r); return nullptr;
    }
};
class $modify(MainSecretsMenuHook, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.0f, 0.0f });
        this->addChild(menu, 25);
        std::string str = fmt::format("Secrets Found: {}/{}", countFoundMainSecrets(), countTotalCreatedSecrets());
        auto lbl = CCLabelBMFont::create(str.c_str(), "goldFont.fnt");
        lbl->setScale(0.46f);
        auto btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(MainSecretsMenuHook::onOpenSecrets));
        btn->setPosition({ win.width * 0.5f, win.height - 40.0f });
        menu->addChild(btn);
        return true;
    }
    void onOpenSecrets(CCObject*) { MainLevelsSecretsPopup::create()->show(); }
};

class $modify(RewindEndLevelHook, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        if (!m_playLayer || !m_playLayer->m_level) return;
        if (m_playLayer->m_level->m_levelID != 1 || !isRevMadnessOn()) return;
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.0f, 0.0f });
        m_mainLayer->addChild(menu, 50);
                        auto arrows = CCNode::create();
        arrows->setContentSize({ 44.0f, 32.0f });
        auto w1 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); w1->setColor({ 255, 255, 255 }); w1->setScale(0.76f); w1->setPosition({ 15.0f, 16.0f });
        auto w2 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); w2->setColor({ 255, 255, 255 }); w2->setScale(0.76f); w2->setPosition({ 29.0f, 16.0f });
        auto y1 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); y1->setColor({ 255, 220, 30 }); y1->setScale(0.64f); y1->setPosition({ 15.0f, 16.0f });
        auto y2 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); y2->setColor({ 255, 220, 30 }); y2->setScale(0.64f); y2->setPosition({ 29.0f, 16.0f });
        arrows->addChild(w2, 1); arrows->addChild(w1, 2); arrows->addChild(y2, 3); arrows->addChild(y1, 4);
        auto circleSpr = CircleButtonSprite::create(arrows, CircleBaseColor::Green, CircleBaseSize::Medium);
        auto revBtn = CCMenuItemSpriteExtra::create(circleSpr, this, menu_selector(RewindEndLevelHook::onPressRewind));
        revBtn->setPosition({ win.width * 0.5f + 132.0f, win.height * 0.5f - 28.0f });
        menu->addChild(revBtn);
    }
    void onPressRewind(CCObject*) { g_triggerEndRewind = true; this->removeFromParentAndCleanup(true); }
};
class $modify(MainSecretsPlayHook, PlayLayer) {
    struct Fields { int m_activeLevelId = 0; int m_state = 0; float m_timer = 0.0f; float m_realMaxX = 0.0f; float m_startRewindX = 0.0f; CCNode* m_hudRewindBadge = nullptr; bool m_offTrackTriggered = false; };
    std::string resPath(const char* name) { return (Mod::get()->getResourcesDir() / name).string(); }
    void keepAllObjectsVisible() { if (!m_objects) return; for (int i = 0; i < (int)m_objects->count(); ++i) { auto obj = static_cast<GameObject*>(m_objects->objectAtIndex(i)); if (obj) { obj->setVisible(true); obj->setOpacity(255); } } }
    void reverseLevelTriggers() { this->toggleGroup(1, true); this->toggleGroup(2, false); if (!m_objects) return; for (int i = 0; i < (int)m_objects->count(); ++i) { auto obj = static_cast<GameObject*>(m_objects->objectAtIndex(i)); if (!obj) continue; if (obj->m_objectID == 12 || obj->m_objectID == 13) obj->setFlipX(true); if (obj->m_objectID == 10 || obj->m_objectID == 11) obj->setFlipY(true); } }
    bool init(GJGameLevel* level, bool useReplay) { if (level && level->m_levelType == GJLevelType::Main && ((level->m_levelID == 1 && isRevMadnessOn()) || (level->m_levelID == 2 && isOffTrackOn()) || (level->m_levelID == 6 && isPhantomVoidOn()))) { auto gdlvl = resPath(level->m_levelID == 1 ? "ReverseMadness.gdlvl" : (level->m_levelID == 2 ? "OffTrackCeiling.gdlvl" : "PhantomVoid.gdlvl")); if (std::filesystem::exists(gdlvl)) { std::ifstream ifs(gdlvl); std::string raw((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>()); if (!raw.empty()) level->m_levelString = raw; } } if (!PlayLayer::init(level, useReplay)) return false; bool isOfficialSecret = (level && level->m_levelType == GJLevelType::Main && ((level->m_levelID == 1 && isRevMadnessOn()) || (level->m_levelID == 2 && isOffTrackOn()) || (level->m_levelID == 6 && isPhantomVoidOn()))); if (isOfficialSecret) { this->toggleGroup(1, false); this->toggleGroup(2, true); } m_fields->m_activeLevelId = (level && level->m_levelType == GJLevelType::Main) ? level->m_levelID : 0; m_fields->m_state = 0; m_fields->m_timer = 0.0f; m_fields->m_realMaxX = 0.0f; m_fields->m_offTrackTriggered = false; g_triggerEndRewind = false; if (m_objects) { for (int i = 0; i < (int)m_objects->count(); ++i) { auto obj = static_cast<GameObject*>(m_objects->objectAtIndex(i)); if (obj && obj->getPositionX() > m_fields->m_realMaxX) m_fields->m_realMaxX = obj->getPositionX(); } } return true; }
    void resetLevel() { bool wasRev = (m_fields->m_state == 5); m_fields->m_offTrackTriggered = false; g_triggerEndRewind = false; PlayLayer::resetLevel(); if (wasRev && m_player1) { m_fields->m_state = 5; float endX = m_fields->m_startRewindX > 100.0f ? m_fields->m_startRewindX : m_fields->m_realMaxX; m_player1->setPosition({ endX, 165.0f }); m_player1->m_position = CCPoint{ endX, 165.0f }; m_player1->m_isLocked = false; m_levelEndAnimationStarted = false; m_player1->m_isGoingLeft = true; m_player1->setFlipX(true); m_gameState.m_cameraPosition.x = std::max(0.0f, endX - 280.0f); auto fmod = FMODAudioEngine::sharedEngine(); if (fmod) { fmod->stopAllMusic(true); fmod->playMusic(resPath("01_StereoMadness_rev.mp3"), false, 0.0f, 0); } } }
    void startReverseWipe() {
        m_fields->m_state = 2; m_fields->m_timer = 0.0f;
        m_fields->m_startRewindX = m_player1 ? m_player1->getPositionX() : m_fields->m_realMaxX;
        Mod::get()->setSavedValue("found_rev_madness", true);
        FMODAudioEngine::sharedEngine()->playEffect(resPath("sfx_endStart_02_rev.ogg").c_str());
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto flash = CCLayerColor::create({ 255, 255, 255, 255 }, win.width, win.height);
        this->addChild(flash, 1010);
        flash->runAction(CCSequence::create(CCDelayTime::create(0.18f), CCFadeOut::create(0.45f), CCRemoveSelf::create(), nullptr));

        auto holeStencil = CCNode::create();
        auto h1 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); h1->setScale(4.6f); h1->setPosition({ -48.0f, 0.0f });
        auto h2 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); h2->setScale(4.6f); h2->setPosition({ 48.0f, 0.0f });
        holeStencil->addChild(h1); holeStencil->addChild(h2);
        holeStencil->setPosition({ win.width * 0.5f, win.height * 0.5f });
        auto clip = CCClippingNode::create(holeStencil);
        clip->setInverted(true); clip->setAlphaThreshold(0.05f);
        auto darkMask = CCLayerColor::create({ 10, 16, 32, 235 }, win.width, win.height);
        clip->addChild(darkMask);
        this->addChild(clip, 1005);
        holeStencil->runAction(CCSequence::create(CCDelayTime::create(0.25f), CCMoveBy::create(0.22f, { 34.0f, 0.0f }), CCMoveTo::create(0.65f, { -260.0f, win.height * 0.5f }), nullptr));
        clip->runAction(CCSequence::create(CCDelayTime::create(1.15f), CCRemoveSelf::create(), nullptr));

        auto hud = CCNode::create();
        auto b1 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); b1->setColor({ 115, 245, 40 }); b1->setScale(0.62f); b1->setPosition({ -10.0f, 0.0f });
        auto b2 = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png"); b2->setColor({ 115, 245, 40 }); b2->setScale(0.62f); b2->setPosition({ 10.0f, 0.0f });
        hud->addChild(b2); hud->addChild(b1);
        hud->setPosition({ win.width - 34.0f, 24.0f });
        this->addChild(hud, 999);
        hud->runAction(CCRepeatForever::create(CCSequence::create(CCScaleTo::create(0.32f, 1.15f), CCScaleTo::create(0.32f, 0.88f), nullptr)));
        m_fields->m_hudRewindBadge = hud;
    }
    void postUpdate(float dt) {
        if (g_triggerEndRewind && m_fields->m_state == 0) { g_triggerEndRewind = false; startReverseWipe(); return; }
        if (m_fields->m_state == 0) {
            PlayLayer::postUpdate(dt);
            if (m_fields->m_activeLevelId == 2 && isOffTrackOn() && m_player1) {
                float px = m_player1->getPositionX(); float py = m_player1->getPositionY();
                if (!m_fields->m_offTrackTriggered && px >= 3350.0f && px <= 3680.0f && py >= 145.0f) {
                    m_fields->m_offTrackTriggered = true; this->toggleGroup(1, true); this->toggleGroup(2, false); Mod::get()->setSavedValue("found_off_track", true);
                    FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg"); m_player1->flipGravity(true, true);
                    auto win = CCDirector::sharedDirector()->getWinSize();
                    auto banner = CCLabelBMFont::create("SECRET FOUND: OFF-TRACK CEILING!", "goldFont.fnt");
                    banner->setScale(0.55f); banner->setPosition({ win.width * 0.5f, win.height * 0.72f });
                    this->addChild(banner, 999); banner->runAction(CCSequence::create(CCDelayTime::create(1.8f), CCRemoveSelf::create(), nullptr));
                } else if (m_fields->m_offTrackTriggered && px < 7600.0f) {
                    if (m_player1->getPositionY() > 385.0f) m_player1->setPositionY(385.0f);
                } else if (m_fields->m_offTrackTriggered && px >= 7600.0f) {
                    m_fields->m_offTrackTriggered = false; m_player1->flipGravity(false, true); m_gameState.m_cameraPosition.y = 6.0f; FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
                }
            }
            return;
        }
        if (m_fields->m_state == 2) {
            m_fields->m_timer += dt;
            keepAllObjectsVisible();
            if (m_player1) {
                float pullX = std::max(0.0f, m_fields->m_startRewindX - m_fields->m_timer * 210.0f);
                m_player1->setPositionX(pullX); m_player1->m_position.x = pullX;
                m_player1->setFlipX(true); m_player1->m_isGoingLeft = true;
                m_gameState.m_cameraPosition.x = std::max(0.0f, pullX - 240.0f);
            }
            if (m_fields->m_timer >= 1.15f) {
                m_fields->m_state = 5; m_fields->m_timer = 0.0f;
                reverseLevelTriggers();
                auto fmod = FMODAudioEngine::sharedEngine();
                if (fmod) { fmod->stopAllMusic(true); fmod->playMusic(resPath("01_StereoMadness_rev.mp3"), false, 0.0f, 0); }
            }
            return;
        }
        if (m_fields->m_state == 5) {
            keepAllObjectsVisible();
            if (m_player1) { m_player1->m_isGoingLeft = true; m_player1->setFlipX(true); }
            PlayLayer::postUpdate(dt);
            if (m_player1) {
                m_player1->m_isGoingLeft = true; m_player1->setFlipX(true);
                float px = m_player1->getPositionX();
                if (m_percentageLabel && m_fields->m_realMaxX > 0.0f) {
                    float revPct = std::clamp((px / m_fields->m_realMaxX) * 100.0f, 0.0f, 100.0f);
                    m_percentageLabel->setString(fmt::format("{:.2f}%", revPct).c_str());
                }
                if (px <= 9650.0f && m_gameState.m_currentChannel != 99) { m_gameState.m_currentChannel = 99; if (m_background) m_background->setColor({ 241, 0, 38 }); if (m_groundLayer && m_groundLayer->m_ground1Sprite) m_groundLayer->m_ground1Sprite->setColor({ 140, 0, 30 }); } if (px <= 45.0f) {
                    m_fields->m_state = 6; m_fields->m_timer = 0.0f;
                    auto fmod = FMODAudioEngine::sharedEngine();
                    if (fmod) { fmod->stopAllMusic(true); fmod->playEffect(resPath("sfx_playSound_01_rev.ogg").c_str()); }
                }
            }
            return;
        }
        if (m_fields->m_state == 6) {
            m_fields->m_timer += dt;
            if (m_fields->m_timer >= 0.45f) { m_fields->m_state = 99; this->onQuit(); }
        }
    }
};