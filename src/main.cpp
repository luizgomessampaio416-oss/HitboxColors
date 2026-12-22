#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

// Função auxiliar para desenhar a hitbox real de qualquer objeto (incluindo espinhos triangulares e rotação)
static void drawObjectHitbox(CCDrawNode* drawNode, GameObject* obj, ccColor4F const& color) {
    if (!obj || !drawNode) return;

    // Se o objeto tiver hitbox orientada (OBB - como espinhos e player rotacionado)
    if (obj->m_orientedBox) {
        auto obb = obj->m_orientedBox;
        CCPoint verts[4] = {
            obb->m_corners[0],
            obb->m_corners[1],
            obb->m_corners[2],
            obb->m_corners[3]
        };
        drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.75f, color);
        return;
    }

    CCRect rect = obj->getObjectRect();
    if (rect.size.width <= 0.1f || rect.size.height <= 0.1f) return;

    CCPoint verts[4] = {
        ccp(rect.getMinX(), rect.getMinY()),
        ccp(rect.getMinX(), rect.getMaxY()),
        ccp(rect.getMaxX(), rect.getMaxY()),
        ccp(rect.getMaxX(), rect.getMinY())
    };
    drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.75f, color);
}

class $modify(CustomHitboxPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* m_customDraw = nullptr;
    };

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

        // Só mostra quando morrer OU quando estiver no modo Prática (nunca durante o gameplay normal vivo)
        bool isDead = (m_player1 && m_player1->m_isDead) || (m_player2 && m_player2->m_isDead);
        if (!isDead && !m_isPracticeMode) return;

        auto playerColor = Mod::get()->getSettingValue<ccColor4B>("player-color");
        auto hazardColor = Mod::get()->getSettingValue<ccColor4B>("hazard-color");

        ccColor4F pColF = ccc4FFromccc4B(playerColor);
        ccColor4F hColF = ccc4FFromccc4B(hazardColor);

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
