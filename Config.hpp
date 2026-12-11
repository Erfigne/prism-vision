#pragma once

#include <Geode/Geode.hpp>

// Valores leidos de los ajustes del mod. Se refrescan una vez por frame.
struct VisionConfig {
    bool visionEnabled = true;
    float brightness = 1.10f;
    float gamma = 1.15f;
    float shadowLift = 0.15f;
    float contrast = 1.05f;
    float saturation = 1.10f;
    float sharpen = 0.25f;
    bool autoDark = true;
    float autoStrength = 0.6f;

    bool proMode = true;
    bool hideParticles = true;
    bool noShake = true;

    bool pauseButton = true;

    void refresh();

    // Atajos para el Modo Pro (respetan el interruptor general)
    bool particlesHidden() const { return proMode && hideParticles; }
    bool shakeDisabled() const { return proMode && noShake; }

    static VisionConfig& get();
};
