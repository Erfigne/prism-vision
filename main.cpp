#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <algorithm>

#include "Config.hpp"
#include "VisionFilter.hpp"

using namespace geode::prelude;

// ---------------------------- Mejora visual ----------------------------

// PlayLayer no redefine visit(): se dibuja con GJBaseGameLayer::visit, asi que
// enganchamos ahi y solo filtramos cuando la capa es el PlayLayer.
class $modify(PVVisionLayer, GJBaseGameLayer) {
    struct Fields {
        float autoDark = 0.f; // 0 = nivel claro, 1 = nivel muy oscuro (suavizado)
        bool autoDarkPrimed = false;
    };

    // Cuanto de oscuro es el fondo ahora mismo (color 1000 = BG)
    float currentDarkness() {
        if (!m_effectManager) return 0.f;
        auto bg = m_effectManager->activeColorForIndex(1000);
        float lum = (0.2126f * bg.r + 0.7152f * bg.g + 0.0722f * bg.b) / 255.f;
        // < 0.08 muy oscuro, > 0.35 claro
        return std::clamp((0.35f - lum) / 0.27f, 0.f, 1.f);
    }

    void updateAutoDark() {
        auto& cfg = VisionConfig::get();
        float target = cfg.autoDark ? currentDarkness() : 0.f;
        if (!m_fields->autoDarkPrimed) {
            m_fields->autoDark = target;
            m_fields->autoDarkPrimed = true;
            return;
        }
        float dt = CCDirector::get()->getDeltaTime();
        float k = std::clamp(dt * 2.5f, 0.f, 1.f); // transicion suave (~0.4 s)
        m_fields->autoDark += (target - m_fields->autoDark) * k;
    }

    void visit() override {
        if (!typeinfo_cast<PlayLayer*>(this)) {
            GJBaseGameLayer::visit();
            return;
        }

        auto& cfg = VisionConfig::get();
        cfg.refresh();

        if (!cfg.visionEnabled || !this->isVisible()) {
            GJBaseGameLayer::visit();
            return;
        }

        updateAutoDark();

        auto& filter = VisionFilter::get();
        if (!filter.begin()) {
            GJBaseGameLayer::visit();
            return;
        }
        GJBaseGameLayer::visit();
        filter.end(m_fields->autoDark);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (VisionConfig::get().shakeDisabled() && typeinfo_cast<PlayLayer*>(this)) {
            return;
        }
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(PVPlayLayer, PlayLayer) {
    void onQuit() {
        VisionFilter::get().reset();
        PlayLayer::onQuit();
    }
};

// ------------------------------ Modo Pro -------------------------------

class $modify(PVParticles, CCParticleSystemQuad) {
    void draw() override {
        if (VisionConfig::get().particlesHidden() && PlayLayer::get()) {
            return;
        }
        CCParticleSystemQuad::draw();
    }
};

// -------------------------- Boton en la pausa --------------------------

class $modify(PVPauseLayer, PauseLayer) {
    void customSetup() override {
        PauseLayer::customSetup();

        auto& cfg = VisionConfig::get();
        cfg.refresh();
        if (!cfg.pauseButton) return;

        CCNode* spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (spr) {
            spr->setScale(0.55f);
        } else {
            spr = ButtonSprite::create("PV");
        }

        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(PVPauseLayer::onPrismVision)
        );
        btn->setID("prism-vision-button"_spr);

        // Si el mod Node IDs esta cargado, lo metemos en el menu derecho;
        // si no, creamos nuestro propio menu abajo a la izquierda.
        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto ownMenu = CCMenu::create();
            ownMenu->setID("prism-vision-menu"_spr);
            ownMenu->setPosition({32.f, 32.f});
            ownMenu->addChild(btn);
            this->addChild(ownMenu, 10);
        }
    }

    void onPrismVision(CCObject*) {
        geode::openSettingsPopup(Mod::get(), false);
    }
};
