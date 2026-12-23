#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

struct FrameSnapshot {
    bool valid = false;
    CCPoint pos{};
    double yVelocity = 0.0;
    float rotation = 0.0f;
    bool isUpsideDown = false;
    bool isOnGround = false;
};

static bool g_flipInput = false;
static bool g_hasPrevFrame = false;
static FrameSnapshot g_prevFrame{};
static FrameSnapshot g_currFrame{};
static int g_cooldown = 0;
static constexpr int COOLDOWN_FRAMES = 25;

static bool isFlipOnDeathEnabled() {
    return Mod::get()->getSavedValue<bool>("flip_on_death", true);
}

static bool isPreventDeathEnabled() {
    return Mod::get()->getSavedValue<bool>("prevent_death", true);
}

static bool isWaveOrUFO(PlayerObject* player) {
    if (!player) return false;
    // Wave = m_isDart, UFO = m_isBird
    return player->m_isDart || player->m_isBird;
}

class FlipDeathPopup : public Popup {
protected:
    bool setup() override {
        this->setTitle("Wave / UFO Options");

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto size = m_mainLayer->getContentSize();

        // Toggle 1: Flip On Death
        auto flipSprOff = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto flipSprOn  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto flipToggle = CCMenuItemToggler::create(
            flipSprOff, flipSprOn, this, menu_selector(FlipDeathPopup::onToggleFlip)
        );
        flipToggle->toggle(isFlipOnDeathEnabled());
        flipToggle->setPosition({size.width * 0.22f, size.height * 0.62f});
        menu->addChild(flipToggle);

        auto flipLabel = CCLabelBMFont::create("Flip On Death", "bigFont.fnt");
        flipLabel->setScale(0.45f);
        flipLabel->setAnchorPoint({0.f, 0.5f});
        flipLabel->setPosition({size.width * 0.32f, size.height * 0.62f});
        m_mainLayer->addChild(flipLabel);

        // Toggle 2: Prevent Death
        auto prevSprOff = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto prevSprOn  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto prevToggle = CCMenuItemToggler::create(
            prevSprOff, prevSprOn, this, menu_selector(FlipDeathPopup::onTogglePrevent)
        );
        prevToggle->toggle(isPreventDeathEnabled());
        prevToggle->setPosition({size.width * 0.22f, size.height * 0.38f});
        menu->addChild(prevToggle);

        auto prevLabel = CCLabelBMFont::create("Prevent Death", "bigFont.fnt");
        prevLabel->setScale(0.45f);
        prevLabel->setAnchorPoint({0.f, 0.5f});
        prevLabel->setPosition({size.width * 0.32f, size.height * 0.38f});
        m_mainLayer->addChild(prevLabel);

        auto note = CCLabelBMFont::create("Chi ap dung cho Wave & UFO", "chatFont.fnt");
        note->setScale(0.65f);
        note->setColor({200, 200, 200});
        note->setPosition({size.width * 0.5f, size.height * 0.16f});
        m_mainLayer->addChild(note);

        return true;
    }

    void onToggleFlip(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        bool next = !toggle->isToggled();
        Mod::get()->setSavedValue<bool>("flip_on_death", next);
        if (!next) {
            g_flipInput = false;
        }
    }

    void onTogglePrevent(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        bool next = !toggle->isToggled();
        Mod::get()->setSavedValue<bool>("prevent_death", next);
    }

public:
    static FlipDeathPopup* create() {
        auto ret = new FlipDeathPopup();
        if (ret->initAnchored(300.f, 190.f, "GJ_square01.png")) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(ModPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = this->getChildByID("right-button-menu");
        if (!menu) {
            menu = CCMenu::create();
            menu->setID("right-button-menu");
            menu->setPosition({ CCDirector::sharedDirector()->getWinSize().width - 45.f, 160.f });
            this->addChild(menu);
        }

        auto iconSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!iconSpr) {
            iconSpr = CCSprite::createWithSpriteFrameName("geode.loader/settings.png");
        }
        iconSpr->setScale(0.8f);

        auto btn = CCMenuItemSpriteExtra::create(
            iconSpr, this, menu_selector(ModPauseLayer::onOpenFlipMenu)
        );
        btn->setID("flip-death-menu-btn"_spr);
        menu->addChild(btn);
        menu->updateLayout();
    }

    void onOpenFlipMenu(CCObject*) {
        if (auto popup = FlipDeathPopup::create()) {
            popup->show();
        }
    }
};

class $modify(FlipDeath1FramePlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        g_flipInput = false;
        g_hasPrevFrame = false;
        g_prevFrame = {};
        g_currFrame = {};
        g_cooldown = 0;
        return true;
    }

    void resetLevel() {
        g_flipInput = false;
        g_hasPrevFrame = false;
        g_prevFrame = {};
        g_currFrame = {};
        g_cooldown = 0;
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (g_cooldown > 0) g_cooldown--;

        if (m_player1) {
            if (g_currFrame.valid) {
                g_prevFrame = g_currFrame;
                g_hasPrevFrame = true;
            }

            g_currFrame = FrameSnapshot{
                true,
                m_player1->getPosition(),
                m_player1->m_yVelocity,
                m_player1->getRotation(),
                m_player1->m_isUpsideDown,
                m_player1->m_isOnGround
            };
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        bool validTarget = (player == m_player1) && isWaveOrUFO(player);
        bool wantPrevent = isPreventDeathEnabled();
        bool wantFlip    = isFlipOnDeathEnabled();

        if (!validTarget || (!wantPrevent && !wantFlip) || g_cooldown > 0 || !g_hasPrevFrame || !g_prevFrame.valid) {
            PlayLayer::destroyPlayer(player, obj);
            return;
        }

        if (wantFlip) {
            g_flipInput = !g_flipInput;
        }

        if (wantPrevent) {
            // Backstep đúng 1 frame và chặn chết
            player->setPosition(g_prevFrame.pos);
            player->setRotation(g_prevFrame.rotation);
            player->m_yVelocity = g_prevFrame.yVelocity;
            player->m_isOnGround = g_prevFrame.isOnGround;

            if (player->m_isUpsideDown != g_prevFrame.isUpsideDown) {
                player->flipGravity(g_prevFrame.isUpsideDown, true);
            }

            g_cooldown = COOLDOWN_FRAMES;
            g_currFrame = g_prevFrame;
            return;
        }

        // Nếu chỉ bật Flip On Death mà tắt Prevent Death: vẫn cho chết bình thường
        PlayLayer::destroyPlayer(player, obj);
    }
};

class $modify(FlipInput1FrameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (g_flipInput && isPlayer1 && isWaveOrUFO(m_player1)) {
            if (m_isPlatformer) {
                if (button == 2) button = 3;
                else if (button == 3) button = 2;
            } else {
                down = !down;
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};
