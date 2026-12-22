#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

static void drawObjectHitbox(CCDrawNode* drawNode, GameObject* obj, ccColor4F const& color) {
    if (!obj || !drawNode) return;

    // 1. Objetos circulares (serras, orbs, rodas)
    if (obj->m_objectRadius > 0.0f) {
        float scale = std::max(std::abs(obj->getScaleX()), std::abs(obj->getScaleY()));
        float radius = obj->m_objectRadius * scale;
        drawNode->drawCircle(obj->getPosition(), radius, ccc4f(0, 0, 0, 0), 0.75f, color, 32);
        return;
    }

    CCRect rect = obj->getObjectRect();
    if (rect.size.width <= 0.1f || rect.size.height <= 0.1f) return;

    // 2. Rampas (Slopes) com wallLeft invertido
    if (obj->m_objectType == GameObjectType::Slope) {
        CCPoint bl = ccp(rect.getMinX(), rect.getMinY());
        CCPoint tl = ccp(rect.getMinX(), rect.getMaxY());
        CCPoint tr = ccp(rect.getMaxX(), rect.getMaxY());
        CCPoint br = ccp(rect.getMaxX(), rect.getMinY());

        bool floorTop = obj->slopeFloorTop();
        bool wallLeft = !obj->slopeWallLeft();

        CCPoint verts[3];
        if (!floorTop && wallLeft) { // Chão, sobe para direita (/)
            verts[0] = bl; verts[1] = tr; verts[2] = br;
        } else if (!floorTop && !wallLeft) { // Chão, sobe para esquerda (\)
            verts[0] = bl; verts[1] = tl; verts[2] = br;
        } else if (floorTop && wallLeft) { // Teto, desce para esquerda (\)
            verts[0] = tl; verts[1] = tr; verts[2] = br;
        } else { // Teto, sobe para direita (/)
            verts[0] = bl; verts[1] = tl; verts[2] = tr;
        }
        drawNode->drawPolygon(verts, 3, ccc4f(0, 0, 0, 0), 0.75f, color);
        return;
    }

    // 3. Objetos rotacionados (OBB)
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

    // 4. Retângulo padrão
    CCPoint verts[4] = {
        ccp(rect.getMinX(), rect.getMinY()),
        ccp(rect.getMinX(), rect.getMaxY()),
        ccp(rect.getMaxX(), rect.getMaxY()),
        ccp(rect.getMaxX(), rect.getMinY())
    };
    drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.75f, color);
}

static bool isInteractableObject(GameObjectType type) {
    switch (type) {
        case GameObjectType::YellowJumpPad:
        case GameObjectType::PinkJumpPad:
        case GameObjectType::RedJumpPad:
        case GameObjectType::GravityPad:
        case GameObjectType::YellowJumpRing:
        case GameObjectType::PinkJumpRing:
        case GameObjectType::RedJumpRing:
        case GameObjectType::GravityRing:
        case GameObjectType::GreenRing:
        case GameObjectType::DashRing:
        case GameObjectType::GravityDashRing:
        case GameObjectType::DropRing:
        case GameObjectType::CustomRing:
        case GameObjectType::SpiderOrb:
        case GameObjectType::SpiderPad:
        case GameObjectType::TeleportPortal:
        case GameObjectType::CubePortal:
        case GameObjectType::ShipPortal:
        case GameObjectType::BallPortal:
        case GameObjectType::UfoPortal:
        case GameObjectType::WavePortal:
        case GameObjectType::RobotPortal:
        case GameObjectType::SpiderPortal:
        case GameObjectType::SwingPortal:
        case GameObjectType::InverseGravityPortal:
        case GameObjectType::NormalGravityPortal:
        case GameObjectType::InverseMirrorPortal:
        case GameObjectType::NormalMirrorPortal:
        case GameObjectType::RegularSizePortal:
        case GameObjectType::MiniSizePortal:
        case GameObjectType::DualPortal:
        case GameObjectType::SoloPortal:
            return true;
        default:
            return false;
    }
}

static void drawAllLevelObjects(CCDrawNode* drawNode, CCArray* objects, bool isEditor) {
    if (!drawNode || !objects) return;

    bool showSolids = Mod::get()->getSettingValue<bool>("show-solids");
    bool showInteractables = Mod::get()->getSettingValue<bool>("show-interactables");
    bool showTriggers = isEditor && Mod::get()->getSettingValue<bool>("show-triggers");

    ccColor4F hColF = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("hazard-color"));
    ccColor4F sColF = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("solid-color"));
    ccColor4F iColF = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("interactable-color"));
    ccColor4F tColF = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("trigger-color"));

    for (auto* obj : CCArrayExt<GameObject*>(objects)) {
        if (!obj || !obj->isVisible()) continue;

        auto type = obj->m_objectType;
        if (type == GameObjectType::Hazard || type == GameObjectType::AnimatedHazard) {
            drawObjectHitbox(drawNode, obj, hColF);
        } else if (showSolids && (type == GameObjectType::Solid || type == GameObjectType::Slope)) {
            drawObjectHitbox(drawNode, obj, sColF);
        } else if (showInteractables && isInteractableObject(type)) {
            drawObjectHitbox(drawNode, obj, iColF);
        } else if (showTriggers && type == GameObjectType::Modifier) {
            drawObjectHitbox(drawNode, obj, tColF);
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
                    std::abs(m_fields->m_trail.back().origin.x - r1.origin.x) > 0.05f ||
                    std::abs(m_fields->m_trail.back().origin.y - r1.origin.y) > 0.05f) {
                    m_fields->m_trail.push_back(r1);
                    if (m_fields->m_trail.size() > 600) {
                        m_fields->m_trail.erase(m_fields->m_trail.begin());
                    }
                }
            }
            if (m_player2 && m_gameState.m_isDualMode) {
                CCRect r2 = m_player2->getObjectRect();
                if (m_fields->m_trail.empty() || 
                    std::abs(m_fields->m_trail.back().origin.x - r2.origin.x) > 0.05f ||
                    std::abs(m_fields->m_trail.back().origin.y - r2.origin.y) > 0.05f) {
                    m_fields->m_trail.push_back(r2);
                    if (m_fields->m_trail.size() > 600) {
                        m_fields->m_trail.erase(m_fields->m_trail.begin());
                    }
                }
            }
        }

        bool showOnDeath = Mod::get()->getSettingValue<bool>("show-on-death") && isDead;
        bool showInPractice = Mod::get()->getSettingValue<bool>("show-in-practice") && m_isPracticeMode;

        if (!showOnDeath && !showInPractice) return;

        ccColor4F pColF = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("player-color"));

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

        drawAllLevelObjects(drawNode, m_objects, false);
    }
};

class $modify(CustomHitboxEditorLayer, LevelEditorLayer) {
    struct Fields {
        CCDrawNode* m_editorDraw = nullptr;
        std::vector<CCRect> m_editorTrail;
        bool m_wasTesting = false;
    };

    $override
    void onStopPlaytest() {
        LevelEditorLayer::onStopPlaytest();
        if (!Mod::get()->getSettingValue<bool>("keep-editor-on-stop")) {
            m_fields->m_editorTrail.clear();
        }
    }

    $override
    void updateVisibility(float dt) {
        LevelEditorLayer::updateVisibility(dt);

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

        bool showEditorTrail = Mod::get()->getSettingValue<bool>("show-editor-trail");
        bool keepOnStop = Mod::get()->getSettingValue<bool>("keep-editor-on-stop");
        bool isTesting = (m_playbackMode != PlaybackMode::Not);

        if (isTesting && !m_fields->m_wasTesting) {
            m_fields->m_editorTrail.clear();
        }
        m_fields->m_wasTesting = isTesting;

        if (isTesting && showEditorTrail) {
            if (m_player1) {
                CCRect r1 = m_player1->getObjectRect();
                if (r1.origin.x > 1.0f && (m_fields->m_editorTrail.empty() || 
                    std::abs(m_fields->m_editorTrail.back().origin.x - r1.origin.x) > 0.05f ||
                    std::abs(m_fields->m_editorTrail.back().origin.y - r1.origin.y) > 0.05f)) {
                    m_fields->m_editorTrail.push_back(r1);
                    if (m_fields->m_editorTrail.size() > 600) {
                        m_fields->m_editorTrail.erase(m_fields->m_editorTrail.begin());
                    }
                }
            }
            if (m_player2 && m_gameState.m_isDualMode) {
                CCRect r2 = m_player2->getObjectRect();
                if (r2.origin.x > 1.0f && (m_fields->m_editorTrail.empty() || 
                    std::abs(m_fields->m_editorTrail.back().origin.x - r2.origin.x) > 0.05f ||
                    std::abs(m_fields->m_editorTrail.back().origin.y - r2.origin.y) > 0.05f)) {
                    m_fields->m_editorTrail.push_back(r2);
                    if (m_fields->m_editorTrail.size() > 600) {
                        m_fields->m_editorTrail.erase(m_fields->m_editorTrail.begin());
                    }
                }
            }
        } else if (!isTesting && !keepOnStop) {
            m_fields->m_editorTrail.clear();
        }

        ccColor4F pColF = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("player-color"));

        if (showEditorTrail && (isTesting || keepOnStop)) {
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

        if (isTesting || keepOnStop) {
            if (m_player1) {
                drawObjectHitbox(drawNode, m_player1, pColF);
            }
            if (m_player2 && m_gameState.m_isDualMode) {
                drawObjectHitbox(drawNode, m_player2, pColF);
            }
        }

        drawAllLevelObjects(drawNode, m_objects, true);
    }
};
