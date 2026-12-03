class $modify(CrystalisedCellarEditorHook, PlayLayer) {
    struct Fields {
        bool m_active = false;
        CCLabelBMFont* m_coordLbl = nullptr;
    };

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

            std::string objs = "1,1705,2,960,3,330,24,5,25,60,32,1.65;1,1706,2,940,3,324,24,5,25,60,32,1.30;1,1707,2,980,3,324,24,5,25,60,32,1.30;";
            static_cast<GJBaseGameLayer*>(this)->createObjectsFromSetup(objs);
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_fields->m_active || !m_player1 || !m_fields->m_coordLbl) return;
        m_fields->m_coordLbl->setString(fmt::format("X: {:.0f} | Y: {:.0f}", m_player1->getPositionX(), m_player1->getPositionY()).c_str());
    }
};