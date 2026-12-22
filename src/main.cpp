class $modify(CustomHitboxEditorLayer, LevelEditorLayer) {
    struct Fields {
        CCDrawNode* m_editorDraw = nullptr;
        std::vector<CCRect> m_editorTrail;
        bool m_wasTesting = false;
    };

    $override
    void postUpdate(float dt) {
        LevelEditorLayer::postUpdate(dt);

        if (!m_fields->m_editorDraw) {
            m_fields->m_editorDraw = CCDrawNode::create();
            if (m_debugDrawNode && m_debugDrawNode->getParent()) {
                m_debugDrawNode->getParent()->addChild(m_fields->m_editorDraw, 999999);
            } else {
                this->addChild(m_fields->m_editorDraw, 999999);
            }
        }

        auto drawNode = m_fields->m_editorDraw;
        drawNode->clear();

        if (!Mod::get()->getSettingValue<bool>("enabled")) return;
        if (!Mod::get()->getSettingValue<bool>("show-in-editor")) {
            m_fields->m_editorTrail.clear();
            return;
        }

        // Apaga o vermelho do QOLMod no Editor para não misturar com o seu ciano
        if (m_debugDrawNode) {
            m_debugDrawNode->setVisible(false);
            hideOtherHitboxNodes(m_debugDrawNode->getParent(), drawNode);
        }
        hideOtherHitboxNodes(this, drawNode);

        bool showEditorTrail = Mod::get()->getSettingValue<bool>("show-editor-trail");
        bool isTesting = (m_playbackMode != PlaybackMode::Not);

        // Limpa o rastro antigo apenas quando você inicia um playtest novo
        if (isTesting && !m_fields->m_wasTesting) {
            m_fields->m_editorTrail.clear();
        }
        m_fields->m_wasTesting = isTesting;

        if (isTesting && showEditorTrail) {
            if (m_player1) {
                CCRect r1 = m_player1->getObjectRect();
                if (r1.origin.x > 1.0f && (m_fields->m_editorTrail.empty() || 
                    std::abs(m_fields->m_editorTrail.back().origin.x - r1.origin.x) > 1.5f ||
                    std::abs(m_fields->m_editorTrail.back().origin.y - r1.origin.y) > 1.5f)) {
                    m_fields->m_editorTrail.push_back(r1);
                    if (m_fields->m_editorTrail.size() > 300) {
                        m_fields->m_editorTrail.erase(m_fields->m_editorTrail.begin());
                    }
                }
            }
            if (m_player2 && m_gameState.m_isDualMode) {
                CCRect r2 = m_player2->getObjectRect();
                if (r2.origin.x > 1.0f) {
                    m_fields->m_editorTrail.push_back(r2);
                }
            }
        }

        auto playerColor = Mod::get()->getSettingValue<ccColor4B>("player-color");
        auto hazardColor = Mod::get()->getSettingValue<ccColor4B>("hazard-color");

        ccColor4F pColF = ccc4FFromccc4B(playerColor);
        ccColor4F hColF = ccc4FFromccc4B(hazardColor);

        if (showEditorTrail) {
            ccColor4F trailColF = pColF;
            trailColF.a *= 0.6f;
            for (auto const& rect : m_fields->m_editorTrail) {
                CCPoint verts[4] = {
                    ccp(rect.getMinX(), rect.getMinY()),
                    ccp(rect.getMinX(), rect.getMaxY()),
                    ccp(rect.getMaxX(), rect.getMaxY()),
                    ccp(rect.getMaxX(), rect.getMinY())
                };
                drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.5f, trailColF);
            }
        }

        if (m_player1) {
            drawObjectHitbox(drawNode, m_player1, pColF);
        }
        if (m_player2 && m_gameState.m_isDualMode) {
            drawObjectHitbox(drawNode, m_player2, pColF);
        }

        if (m_objects) {
            for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                if (!obj || !obj->isVisible()) continue;
                if (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard) {
                    drawObjectHitbox(drawNode, obj, hColF);
                }
            }
        }
    }
};
