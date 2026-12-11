#pragma once

#include <Geode/Geode.hpp>

// Post-procesado de pantalla completa: el nivel se dibuja en una textura y
// luego se pinta con un shader que corrige brillo, gamma, sombras, contraste,
// saturacion y nitidez.
class VisionFilter {
public:
    static VisionFilter& get();

    // Empieza a capturar el frame. Devuelve false si no se puede (y entonces
    // hay que dibujar sin filtro).
    bool begin();
    // Termina la captura y pinta el resultado filtrado.
    void end(float autoDarkAmount);

    // Libera la textura (al salir del nivel o si cambia la resolucion).
    void reset();

private:
    bool ensureProgram();
    bool ensureTarget();

    geode::Ref<cocos2d::CCGLProgram> m_program;
    geode::Ref<cocos2d::CCRenderTexture> m_target;
    geode::Ref<cocos2d::CCSprite> m_output;
    cocos2d::CCSize m_targetSize = {0, 0};
    bool m_programFailed = false;
    bool m_capturing = false;

    GLint m_uBrightness = -1;
    GLint m_uGamma = -1;
    GLint m_uLift = -1;
    GLint m_uContrast = -1;
    GLint m_uSaturation = -1;
    GLint m_uSharpen = -1;
    GLint m_uTexel = -1;
};
