class $modify(EarlyBombCellarHook, PlayLayer) {
    struct Fields {
        bool m_active = false;
        bool m_bombTriggered = false;
        CCLabelBMFont* m_coordLbl = nullptr;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (!m_level || !isCellarSecretActive()) return;
        std::string name = m_level->m_levelName;
        if (m_level->m_levelID == 5003 || name == "The Cellar" || name == "Cellar Early Bomb") {
            m_fields->m_active = true;
            auto win = CCDirector::sharedDirector()->getWinSize();
            m_fields->m_coordLbl = CCLabelBMFont::create("X: 0 | Y: 0", "bigFont.fnt");
            m_fields->m_coordLbl->setScale(0.32f);
            m_fields->m_coordLbl->setOpacity(170);
            m_fields->m_coordLbl->setPosition({ 88.0f, win.height - 18.0f });
            m_fields->m_coordLbl->setZOrder(999);
            this->addChild(m_fields->m_coordLbl);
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

        if (!m_fields->m_bombTriggered && px > 3600.0f) {
            m_fields->m_bombTriggered = true;
            this->toggleGroup(108, true);
            this->toggleGroup(112, true);
            this->toggleGroup(114, true);
            this->spawnGroup(99, false, 0.0, {}, -1, -1);
            this->spawnGroup(108, false, 0.0, {}, -1, -1);
        }
    }
};