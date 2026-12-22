#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(CustomHitboxPlayLayer, PlayLayer) {
    void updateVisibility(float dt) {
        PlayLayer::updateVisibility(dt);

        if (!m_debugDrawNode || !m_debugDrawNode->isVisible()) return;

        auto playerColor = Mod::get()->getSettingValue<ccColor4B>("player-color");
        auto hazardColor = Mod::get()->getSettingValue<ccColor4B>("hazard-color");

        ccColor4F pColF = ccc4FFromccc4B(playerColor);
        ccColor4F hColF = ccc4FFromccc4B(hazardColor);

        auto drawRect = [&](CCRect const& rect, ccColor4F const& color) {
            CCPoint verts[4] = {
                ccp(rect.getMinX(), rect.getMinY()),
                ccp(rect.getMinX(), rect.getMaxY()),
                ccp(rect.getMaxX(), rect.getMaxY()),
                ccp(rect.getMaxX(), rect.getMinY())
            };
            m_debugDrawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.5f, color);
        };

        if (m_player1) {
            drawRect(m_player1->getObjectRect(), pColF);
        }
        if (m_player2 && m_gameState.m_isDualMode) {
            drawRect(m_player2->getObjectRect(), pColF);
        }

        if (m_objects) {
            for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                if (!obj || !obj->isVisible()) continue;
                if (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard) {
                    drawRect(obj->getObjectRect(), hColF);
                }
            }
        }
    }
};
