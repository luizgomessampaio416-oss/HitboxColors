#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <vector>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

static void drawObjectHitbox(CCDrawNode* drawNode, GameObject* obj, ccColor4F const& color) {
    if (!obj || !drawNode) return;

    // 1. Objetos circulares (serras, rodas, etc.)
    if (obj->m_objectRadius > 0.0f) {
        float scale = std::max(std::abs(obj->getScaleX()), std::abs(obj->getScaleY()));
        float radius = obj->m_objectRadius * scale;
        drawNode->drawCircle(obj->getPosition(), radius, ccc4f(0, 0, 0, 0), 0.75f, color, 32);
        return;
    }

    CCRect rect = obj->getObjectRect();
    if (rect.size.width <= 0.1f || rect.size.height <= 0.1f) return;

    // 2. Objetos rotacionados ou inclinados (OBB)
    if (obj->m_orientedBox) {
        auto obb = obj->m_orientedBox;
        if (obb->m_corners[0].x != 0.0f || obb->m_corners[0].y != 0.0f) {
            CCPoint verts[4] = {
                obb->m_corners[0],
                obb->m_corners[1],
                obb->m_corners[2],
                obb->m_corners[3]
            };
            drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.75f, color);
            return;
        }
    }

    // 3. Retângulo padrão
    CCPoint verts[4] = {
        ccp(rect.getMinX(), rect.getMinY()),
        ccp(rect.getMinX(), rect.getMaxY()),
        ccp(rect.getMaxX(), rect.getMaxY()),
        ccp(rect.getMaxX(), rect.getMinY())
    };
    drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.75f, color);
}

static void hideOtherHitboxNodes(CCNode* container, CCNode* ourNode) {
    if (!container || !container->getChildren()) return;
    for (auto* child : CCArrayExt<CCNode*>(container->getChildren())) {
        if (!child || child == ourNode) continue;
        std::string id = child->getID();
        std::transform(id.begin(), id.end(), id.begin(), ::tolower);
        if (id.find("hitbox") != std::string::npos || id.find("qolmod") != std::string::npos) {
            child->setVisible(false);
        }
    }
}

class $modify(CustomHitboxPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* m_customDraw = nullptr;
        std::vector<CCRect> m_trail;
    };

    $override
    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->m_trail.clear();
    }

    $override
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_fields->m_customDraw) {
            m_fields->m_customDraw = CCDrawNode::create();
            if (m_debugDrawNode && m_debugDrawNode->getParent()) {
                m_debugDrawNode->getParent()->addChild(m_fields->m_customDraw, 999999);
            } else {
                this->addChild(m_fields->m_customDraw, 999999);
            }
        }

        auto drawNode = m_fields->m_customDraw;
        drawNode->clear();

        if (!Mod::get()->getSettingValue<bool>("enabled")) return;

        bool isDead = (m_player1 && m_player1->m_isDead) || (m_player2 && m_player2->m_isDead);
        bool showTrail = Mod::get()->getSettingValue<bool>("show-trail");

        if (!isDead && showTrail) {
            if (m_player1) {
                CCRect r1 = m_player1->getObjectRect();
                if (m_fields->m_trail.empty() || 
                    std::abs(m_fields->m_trail.back().origin.x - r1.origin.x) > 1.5f ||
                    std::abs(m_fields->m_trail.back().origin.y - r1.origin.y) > 1.5f) {
                    m_fields->m_trail.push_back(r1);
                    if (m_fields->m_trail.size() > 300) {
                        m_fields->m_trail.erase(m_fields->m_trail.begin());
                    }
                }
            }
            if (m_player2 && m_gameState.m_isDualMode) {
                m_fields->m_trail.push_back(m_player2->getObjectRect());
            }
        }

        bool showOnDeath = Mod::get()->getSettingValue<bool>("show-on-death") && isDead;
        bool showInPractice = Mod::get()->getSettingValue<bool>("show-in-practice") && m_isPracticeMode;

        if (!showOnDeath && !showInPractice) return;

        auto playerColor = Mod::get()->getSettingValue<ccColor4B>("player-color");
        auto hazardColor = Mod::get()->getSettingValue<ccColor4B>("hazard-color");

        ccColor4F pColF = ccc4FFromccc4B(playerColor);
        ccColor4F hColF = ccc4FFromccc4B(hazardColor);

        if (showTrail) {
            ccColor4F trailColF = pColF;
            trailColF.a *= 0.6f;
            for (auto const& rect : m_fields->m_trail) {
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

        if (m_debugDrawNode) {
            m_debugDrawNode->setVisible(false);
            hideOtherHitboxNodes(m_debugDrawNode->getParent(), drawNode);
        }
        hideOtherHitboxNodes(this, drawNode);

        bool showEditorTrail = Mod::get()->getSettingValue<bool>("show-editor-trail");
        bool isTesting = (m_playbackMode != PlaybackMode::Not);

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
