#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <vector>
#include <algorithm>
#include <cmath>
#include <chrono>

using namespace geode::prelude;

static std::vector<CCRect> g_playTrail;
static std::vector<CCRect> g_editorTrail;

static double getCurrentTimeSeconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

static ccColor4F hsvToRgb(float h, float s, float v, float a) {
    h = std::fmod(h, 1.0f);
    if (h < 0.0f) h += 1.0f;

    int i = static_cast<int>(h * 6.0f);
    float f = h * 6.0f - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - f * s);
    float t = v * (1.0f - (1.0f - f) * s);

    float r = 0.0f, g = 0.0f, b = 0.0f;
    switch (i % 6) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        case 5: r = v; g = p; b = q; break;
    }
    return ccc4f(r, g, b, a);
}

static ccColor4F getCategoryColor(std::string const& colorKey, std::string const& rainbowKey, float hueOffset = 0.0f) {
    ccColor4F baseCol = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>(colorKey));
    if (!Mod::get()->getSettingValue<bool>(rainbowKey)) {
        return baseCol;
    }

    double now = getCurrentTimeSeconds();
    float speed = static_cast<float>(Mod::get()->getSettingValue<double>("rainbow-speed"));
    float hue = static_cast<float>(std::fmod(now * speed + hueOffset, 1.0));

    return hsvToRgb(hue, 1.0f, 1.0f, baseCol.a);
}

static void drawTrailRects(CCDrawNode* drawNode, std::vector<CCRect> const& trail) {
    ccColor4F baseTrailCol = ccc4FFromccc4B(Mod::get()->getSettingValue<ccColor4B>("trail-color"));
    bool trailRainbow = Mod::get()->getSettingValue<bool>("trail-rainbow");
    double now = trailRainbow ? getCurrentTimeSeconds() : 0.0;
    float speed = trailRainbow ? static_cast<float>(Mod::get()->getSettingValue<double>("rainbow-speed")) : 0.0f;

    for (size_t i = 0; i < trail.size(); ++i) {
        auto const& rect = trail[i];
        ccColor4F col = baseTrailCol;

        if (trailRainbow) {
            float waveOffset = static_cast<float>(i) * 0.015f;
            float hue = static_cast<float>(std::fmod(now * speed - waveOffset, 1.0));
            col = hsvToRgb(hue, 1.0f, 1.0f, baseTrailCol.a);
        }

        CCPoint verts[4] = {
            ccp(rect.getMinX(), rect.getMinY()),
            ccp(rect.getMinX(), rect.getMaxY()),
            ccp(rect.getMaxX(), rect.getMaxY()),
            ccp(rect.getMaxX(), rect.getMinY())
        };
        drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.5f, col);
    }
}

static void drawObjectHitbox(CCDrawNode* drawNode, GameObject* obj, ccColor4F const& color) {
    if (!obj || !drawNode) return;

    CCPoint pos = obj->getPosition();

    if (obj->m_objectRadius > 0.0f) {
        float scale = std::max(std::abs(obj->getScaleX()), std::abs(obj->getScaleY()));
        float radius = obj->m_objectRadius * scale;
        drawNode->drawCircle(pos, radius, ccc4f(0, 0, 0, 0), 0.75f, color, 32);
        return;
    }

    if (obj->m_objectType == GameObjectType::Slope) {
        CCRect rect = obj->getObjectRect();
        if (rect.size.width <= 0.1f || rect.size.height <= 0.1f) return;

        CCPoint bl = ccp(rect.getMinX(), rect.getMinY());
        CCPoint tl = ccp(rect.getMinX(), rect.getMaxY());
        CCPoint tr = ccp(rect.getMaxX(), rect.getMaxY());
        CCPoint br = ccp(rect.getMaxX(), rect.getMinY());

        bool floorTop = obj->slopeFloorTop();
        bool wallLeft = !obj->slopeWallLeft();

        CCPoint verts[3];
        if (!floorTop && wallLeft) {
            verts[0] = bl; verts[1] = tr; verts[2] = br;
        } else if (!floorTop && !wallLeft) {
            verts[0] = bl; verts[1] = tl; verts[2] = br;
        } else if (floorTop && wallLeft) {
            verts[0] = tl; verts[1] = tr; verts[2] = br;
        } else {
            verts[0] = bl; verts[1] = tl; verts[2] = tr;
        }
        drawNode->drawPolygon(verts, 3, ccc4f(0, 0, 0, 0), 0.75f, color);
        return;
    }

    float rot = obj->getRotation();
    float w = 0.0f;
    float h = 0.0f;
    CCPoint center = pos;

    if (std::abs(rot) > 0.01f) {
        obj->setRotation(0.0f);
        obj->m_isObjectRectDirty = true;
        CCRect unrotatedRect = obj->getObjectRect();
        obj->setRotation(rot);
        obj->m_isObjectRectDirty = true;

        w = unrotatedRect.size.width;
        h = unrotatedRect.size.height;
        center = ccp(unrotatedRect.getMidX(), unrotatedRect.getMidY());
    } else {
        obj->m_isObjectRectDirty = true;
        CCRect rect = obj->getObjectRect();
        w = rect.size.width;
        h = rect.size.height;
        center = ccp(rect.getMidX(), rect.getMidY());
    }

    if (w <= 0.1f || h <= 0.1f) return;

    float hw = w * 0.5f;
    float hh = h * 0.5f;

    // Cocos2d gira no sentido horario para angulos positivos, entao usamos -rot em radianos
    float rad = -rot * (3.14159265358979323846f / 180.0f);
    float c = std::cos(rad);
    float s = std::sin(rad);

    auto rotateOffset = [&](float dx, float dy) -> CCPoint {
        return ccp(
            center.x + (dx * c - dy * s),
            center.y + (dx * s + dy * c)
        );
    };

    CCPoint verts[4] = {
        rotateOffset(-hw, -hh),
        rotateOffset(-hw,  hh),
        rotateOffset( hw,  hh),
        rotateOffset( hw, -hh)
    };
    drawNode->drawPolygon(verts, 4, ccc4f(0, 0, 0, 0), 0.75f, color);
}

static bool isOrbObject(GameObjectType type) {
    if (static_cast<int>(type) == 36) return true; // Toggle Orb (ID 1594 / Type 36)

    switch (type) {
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
        case GameObjectType::TeleportOrb:
            return true;
        default:
            return false;
    }
}

static bool isPadObject(GameObjectType type) {
    if (static_cast<int>(type) == 40) return true; // Pads especiais da 2.2

    switch (type) {
        case GameObjectType::YellowJumpPad:
        case GameObjectType::PinkJumpPad:
        case GameObjectType::RedJumpPad:
        case GameObjectType::GravityPad:
        case GameObjectType::SpiderPad:
            return true;
        default:
            return false;
    }
}

static bool isPortalObject(GameObjectType type) {
    if (static_cast<int>(type) == 42) return true; // Gravity Toggle Portal (ID 2926 / Type 42)

    switch (type) {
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
    bool showOrbs = Mod::get()->getSettingValue<bool>("show-orbs");
    bool showPads = Mod::get()->getSettingValue<bool>("show-pads");
    bool showPortals = Mod::get()->getSettingValue<bool>("show-portals");
    bool showTriggers = isEditor && Mod::get()->getSettingValue<bool>("show-triggers");

    ccColor4F hColF = getCategoryColor("hazard-color", "hazard-rainbow", 0.0f);
    ccColor4F sColF = getCategoryColor("solid-color", "solid-rainbow", 0.16f);
    ccColor4F oColF = getCategoryColor("orb-color", "orb-rainbow", 0.33f);
    ccColor4F padColF = getCategoryColor("pad-color", "pad-rainbow", 0.50f);
    ccColor4F porColF = getCategoryColor("portal-color", "portal-rainbow", 0.66f);
    ccColor4F tColF = getCategoryColor("trigger-color", "trigger-rainbow", 0.83f);

    for (auto* obj : CCArrayExt<GameObject*>(objects)) {
        if (!obj || !obj->isVisible()) continue;

        auto type = obj->m_objectType;
        int rawType = static_cast<int>(type);

        if (type == GameObjectType::Hazard || type == GameObjectType::AnimatedHazard) {
            drawObjectHitbox(drawNode, obj, hColF);
        } else if (showSolids && (type == GameObjectType::Solid || type == GameObjectType::Slope)) {
            drawObjectHitbox(drawNode, obj, sColF);
        } else if (showOrbs && isOrbObject(type)) {
            drawObjectHitbox(drawNode, obj, oColF);
        } else if (showPads && isPadObject(type)) {
            drawObjectHitbox(drawNode, obj, padColF);
        } else if (showPortals && isPortalObject(type)) {
            drawObjectHitbox(drawNode, obj, porColF);
        } else if (showTriggers && (type == GameObjectType::Modifier || rawType == 45)) {
            drawObjectHitbox(drawNode, obj, tColF);
        }
    }
}

class $modify(CustomHitboxPlayerObject, PlayerObject) {
    $override
    void update(float dt) {
        PlayerObject::update(dt);

        if (!Mod::get()->getSettingValue<bool>("enabled")) return;
        if (m_isDead) return;

        CCRect r = this->getObjectRect();
        if (r.origin.x <= 1.0f || r.size.width <= 0.1f) return;

        if (auto pl = PlayLayer::get()) {
            if (!Mod::get()->getSettingValue<bool>("show-trail")) return;
            if (this != pl->m_player1 && (!pl->m_gameState.m_isDualMode || this != pl->m_player2)) return;

            if (g_playTrail.empty() ||
                std::abs(g_playTrail.back().origin.x - r.origin.x) > 0.01f ||
                std::abs(g_playTrail.back().origin.y - r.origin.y) > 0.01f) {
                g_playTrail.push_back(r);
                if (g_playTrail.size() > 1200) {
                    g_playTrail.erase(g_playTrail.begin());
                }
            }
        } else if (auto lel = LevelEditorLayer::get()) {
            if (!Mod::get()->getSettingValue<bool>("show-in-editor")) return;
            if (!Mod::get()->getSettingValue<bool>("show-editor-trail")) return;
            if (lel->m_playbackMode == PlaybackMode::Not) return;
            if (this != lel->m_player1 && (!lel->m_gameState.m_isDualMode || this != lel->m_player2)) return;

            if (g_editorTrail.empty() ||
                std::abs(g_editorTrail.back().origin.x - r.origin.x) > 0.01f ||
                std::abs(g_editorTrail.back().origin.y - r.origin.y) > 0.01f) {
                g_editorTrail.push_back(r);
                if (g_editorTrail.size() > 1200) {
                    g_editorTrail.erase(g_editorTrail.begin());
                }
            }
        }
    }
};

class $modify(CustomHitboxPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* m_customDraw = nullptr;
    };

    $override
    void resetLevel() {
        PlayLayer::resetLevel();
        g_playTrail.clear();
    }

    $override
    void onQuit() {
        g_playTrail.clear();
        PlayLayer::onQuit();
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
        bool showOnDeath = Mod::get()->getSettingValue<bool>("show-on-death") && isDead;
        bool showInPractice = Mod::get()->getSettingValue<bool>("show-in-practice") && m_isPracticeMode;

        if (!showOnDeath && !showInPractice) return;

        ccColor4F pColF = getCategoryColor("player-color", "player-rainbow", 0.9f);

        if (Mod::get()->getSettingValue<bool>("show-trail")) {
            drawTrailRects(drawNode, g_playTrail);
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
        bool m_wasTesting = false;
    };

    $override
    void onStopPlaytest() {
        LevelEditorLayer::onStopPlaytest();
        if (!Mod::get()->getSettingValue<bool>("keep-editor-on-stop")) {
            g_editorTrail.clear();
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
            g_editorTrail.clear();
            return;
        }

        bool showEditorTrail = Mod::get()->getSettingValue<bool>("show-editor-trail");
        bool keepOnStop = Mod::get()->getSettingValue<bool>("keep-editor-on-stop");
        bool isTesting = (m_playbackMode != PlaybackMode::Not);

        if (isTesting && !m_fields->m_wasTesting) {
            g_editorTrail.clear();
        }
        m_fields->m_wasTesting = isTesting;

        if (!isTesting && !keepOnStop) {
            g_editorTrail.clear();
        }

        ccColor4F pColF = getCategoryColor("player-color", "player-rainbow", 0.9f);

        if (showEditorTrail && (isTesting || keepOnStop)) {
            drawTrailRects(drawNode, g_editorTrail);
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
