#include "Config.hpp"

using namespace geode::prelude;

namespace {
    float f(char const* key) {
        return static_cast<float>(Mod::get()->getSettingValue<double>(key));
    }
    bool b(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    struct Preset {
        float brightness, gamma, shadowLift, contrast, saturation, sharpen;
    };
}

VisionConfig& VisionConfig::get() {
    static VisionConfig cfg;
    return cfg;
}

void VisionConfig::refresh() {
    visionEnabled = b("vision-enabled");
    autoDark = b("auto-dark");
    autoStrength = f("auto-strength");

    auto preset = Mod::get()->getSettingValue<std::string>("preset");
    if (preset == "Niveles oscuros") {
        Preset p{1.20f, 1.55f, 0.35f, 1.00f, 1.10f, 0.30f};
        brightness = p.brightness; gamma = p.gamma; shadowLift = p.shadowLift;
        contrast = p.contrast; saturation = p.saturation; sharpen = p.sharpen;
    } else if (preset == "Vivido") {
        Preset p{1.08f, 1.10f, 0.08f, 1.15f, 1.40f, 0.20f};
        brightness = p.brightness; gamma = p.gamma; shadowLift = p.shadowLift;
        contrast = p.contrast; saturation = p.saturation; sharpen = p.sharpen;
    } else if (preset == "Nitido") {
        Preset p{1.05f, 1.10f, 0.10f, 1.10f, 1.05f, 0.65f};
        brightness = p.brightness; gamma = p.gamma; shadowLift = p.shadowLift;
        contrast = p.contrast; saturation = p.saturation; sharpen = p.sharpen;
    } else if (preset == "Suave") {
        Preset p{1.05f, 1.10f, 0.10f, 0.92f, 0.90f, 0.00f};
        brightness = p.brightness; gamma = p.gamma; shadowLift = p.shadowLift;
        contrast = p.contrast; saturation = p.saturation; sharpen = p.sharpen;
    } else {
        brightness = f("brightness");
        gamma = f("gamma");
        shadowLift = f("shadow-lift");
        contrast = f("contrast");
        saturation = f("saturation");
        sharpen = f("sharpen");
    }

    proMode = b("pro-mode");
    hideParticles = b("hide-particles");
    noShake = b("no-shake");
    pauseButton = b("pause-button");
}
