#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(CustomHitboxPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* m_customDraw = nullptr;
    };

    $override
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        m_fields->m_customDraw = CCDrawNode::create();
        if (m_objectLayer) {
            m_objectLayer->addChild(m_fields->m_customDraw, 999999);
        } else {
            this->addChild(m_fields->m_customDraw, 999999);
        }

        return true;
    }

    $override
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto drawNode = m_fields->m_customDraw;
        if (!drawNode) return;

        drawNode->clear();

        // Verifica se as hitboxes estão visíveis no jogo ou ativadas no QOLMod
        bool debugVisible = (m_debugDrawNode && m_debugDrawNode->isVisible());
        if (auto qol = Loader::get()->getLoadedMod("thesillydoggo.qolmod")) {
            if (qol->getSavedValue<bool>("show-hitboxes")) {
                debugVisible = true;
            }
        }

        if (!debugVisible) return;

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
            drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 1.0f, color);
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
