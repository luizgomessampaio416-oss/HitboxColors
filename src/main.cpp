#include <Geode/Geode.hpp>
#include <Geode/modify/CCDrawNode.hpp>

using namespace geode::prelude;

class $modify(CustomHitboxDrawNode, CCDrawNode) {
    $override
    bool drawPolygon(CCPoint* verts, unsigned int count, const ccColor4F& fillColor, float borderWidth, const ccColor4F& borderColor) {
        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            return CCDrawNode::drawPolygon(verts, count, fillColor, borderWidth, borderColor);
        }

        // Verifica se estamos dentro de uma fase (PlayLayer)
        if (auto pl = PlayLayer::get()) {
            // Verifica se o desenho atual é uma linha de hitbox (borda vermelha ou amarela sem preenchimento sólido)
            bool isRedOrYellow = (borderColor.r > 0.8f && borderColor.b < 0.2f);

            if (isRedOrYellow && verts && count >= 3) {
                // Calcula o centro do polígono sendo desenhado
                float minX = verts[0].x, maxX = verts[0].x;
                float minY = verts[0].y, maxY = verts[0].y;
                for (unsigned int i = 1; i < count; ++i) {
                    minX = std::min(minX, verts[i].x);
                    maxX = std::max(maxX, verts[i].x);
                    minY = std::min(minY, verts[i].y);
                    maxY = std::max(maxY, verts[i].y);
                }
                CCPoint center = ccp((minX + maxX) * 0.5f, (minY + maxY) * 0.5f);

                // Checa se pertence ao Player 1 ou Player 2
                bool isPlayer = false;
                if (pl->m_player1 && pl->m_player1->getPosition().getDistance(center) < 5.0f) {
                    isPlayer = true;
                } else if (pl->m_player2 && pl->m_gameState.m_isDualMode && pl->m_player2->getPosition().getDistance(center) < 5.0f) {
                    isPlayer = true;
                }

                if (isPlayer) {
                    auto pCol = Mod::get()->getSettingValue<ccColor4B>("player-color");
                    return CCDrawNode::drawPolygon(verts, count, fillColor, borderWidth, ccc4FFromccc4B(pCol));
                } else if (borderColor.r > 0.8f && borderColor.g < 0.2f && borderColor.b < 0.2f) {
                    // Se era vermelho puro e não é o player, é um espinho/hazard
                    auto hCol = Mod::get()->getSettingValue<ccColor4B>("hazard-color");
                    return CCDrawNode::drawPolygon(verts, count, fillColor, borderWidth, ccc4FFromccc4B(hCol));
                }
            }
        }

        return CCDrawNode::drawPolygon(verts, count, fillColor, borderWidth, borderColor);
    }
};
