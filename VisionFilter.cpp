#include "VisionFilter.hpp"
#include "Config.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace {
    // cocos2d anade delante los uniforms CC_MVPMatrix, etc.
    constexpr char const* kVertexShader = R"(
attribute vec4 a_position;
attribute vec2 a_texCoord;
attribute vec4 a_color;

#ifdef GL_ES
varying lowp vec4 v_fragmentColor;
varying mediump vec2 v_texCoord;
#else
varying vec4 v_fragmentColor;
varying vec2 v_texCoord;
#endif

void main() {
    gl_Position = CC_MVPMatrix * a_position;
    v_fragmentColor = a_color;
    v_texCoord = a_texCoord;
}
)";

    constexpr char const* kFragmentShader = R"(
#ifdef GL_ES
precision mediump float;
#endif

varying vec4 v_fragmentColor;
varying vec2 v_texCoord;

uniform sampler2D CC_Texture0;
uniform float u_brightness;
uniform float u_gamma;
uniform float u_lift;
uniform float u_contrast;
uniform float u_saturation;
uniform float u_sharpen;
uniform vec2 u_texel;

const vec3 LUMA = vec3(0.2126, 0.7152, 0.0722);

void main() {
    vec3 c = texture2D(CC_Texture0, v_texCoord).rgb;

    // Nitidez (unsharp mask con 4 vecinos)
    if (u_sharpen > 0.001) {
        vec3 n = texture2D(CC_Texture0, v_texCoord + vec2(u_texel.x, 0.0)).rgb
               + texture2D(CC_Texture0, v_texCoord - vec2(u_texel.x, 0.0)).rgb
               + texture2D(CC_Texture0, v_texCoord + vec2(0.0, u_texel.y)).rgb
               + texture2D(CC_Texture0, v_texCoord - vec2(0.0, u_texel.y)).rgb;
        c = c + (c - n * 0.25) * (u_sharpen * 1.5);
        c = clamp(c, 0.0, 1.0);
    }

    // Levantar sombras: aclara mucho lo oscuro y casi nada lo claro
    float l = dot(c, LUMA);
    float shadowMask = 1.0 - smoothstep(0.0, 0.6, l);
    c = mix(c, sqrt(c), u_lift * shadowMask);

    // Brillo y gamma
    c *= u_brightness;
    c = pow(max(c, vec3(0.0)), vec3(1.0 / u_gamma));

    // Contraste alrededor del gris medio
    c = (c - 0.5) * u_contrast + 0.5;

    // Saturacion
    l = dot(c, LUMA);
    c = mix(vec3(l), c, u_saturation);

    gl_FragColor = vec4(clamp(c, 0.0, 1.0), 1.0);
}
)";
}

VisionFilter& VisionFilter::get() {
    static VisionFilter inst;
    return inst;
}

bool VisionFilter::ensureProgram() {
    if (m_program) return true;
    if (m_programFailed) return false;

    auto program = new CCGLProgram();
    if (!program->initWithVertexShaderByteArray(kVertexShader, kFragmentShader)) {
        log::error("Prism Vision: no se pudo compilar el shader");
        program->release();
        m_programFailed = true;
        return false;
    }
    program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
    program->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
    program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
    if (!program->link()) {
        log::error("Prism Vision: no se pudo enlazar el shader");
        program->release();
        m_programFailed = true;
        return false;
    }
    program->updateUniforms();

    m_uBrightness = program->getUniformLocationForName("u_brightness");
    m_uGamma = program->getUniformLocationForName("u_gamma");
    m_uLift = program->getUniformLocationForName("u_lift");
    m_uContrast = program->getUniformLocationForName("u_contrast");
    m_uSaturation = program->getUniformLocationForName("u_saturation");
    m_uSharpen = program->getUniformLocationForName("u_sharpen");
    m_uTexel = program->getUniformLocationForName("u_texel");

    m_program = program;
    program->release(); // Ref<> mantiene su propia referencia
    return true;
}

bool VisionFilter::ensureTarget() {
    auto winSize = CCDirector::get()->getWinSize();
    if (m_target && m_targetSize.equals(winSize)) return true;

    m_target = nullptr;
    m_output = nullptr;

    auto target = CCRenderTexture::create(
        static_cast<int>(winSize.width), static_cast<int>(winSize.height),
        kCCTexture2DPixelFormat_RGBA8888
    );
    if (!target) return false;

    auto texture = target->getSprite()->getTexture();
    texture->setAntiAliasTexParameters();

    auto output = CCSprite::createWithTexture(texture);
    if (!output) return false;
    output->setFlipY(true); // las render textures salen invertidas
    output->setAnchorPoint({0.5f, 0.5f});
    output->setPosition(ccp(winSize.width / 2, winSize.height / 2));
    output->setScaleX(winSize.width / output->getContentSize().width);
    output->setScaleY(winSize.height / output->getContentSize().height);
    output->setBlendFunc({GL_ONE, GL_ZERO}); // sustituye, no mezcla
    output->setShaderProgram(m_program);

    m_target = target;
    m_output = output;
    m_targetSize = winSize;
    return true;
}

bool VisionFilter::begin() {
    if (m_capturing) return false;
    if (!ensureProgram() || !ensureTarget()) return false;

    m_target->beginWithClear(0.f, 0.f, 0.f, 1.f);
    m_capturing = true;
    return true;
}

void VisionFilter::end(float autoDarkAmount) {
    if (!m_capturing) return;
    m_capturing = false;
    m_target->end();

    auto& cfg = VisionConfig::get();
    float a = std::clamp(autoDarkAmount, 0.f, 1.f) * cfg.autoStrength;

    float brightness = cfg.brightness + a * 0.15f;
    float gamma = std::max(0.1f, cfg.gamma + a * 0.55f);
    float lift = std::clamp(cfg.shadowLift + a * 0.30f, 0.f, 1.f);

    auto texture = m_output->getTexture();
    float texelX = 1.f / std::max(1u, texture->getPixelsWide());
    float texelY = 1.f / std::max(1u, texture->getPixelsHigh());

    m_program->use();
    m_program->setUniformLocationWith1f(m_uBrightness, brightness);
    m_program->setUniformLocationWith1f(m_uGamma, gamma);
    m_program->setUniformLocationWith1f(m_uLift, lift);
    m_program->setUniformLocationWith1f(m_uContrast, cfg.contrast);
    m_program->setUniformLocationWith1f(m_uSaturation, cfg.saturation);
    m_program->setUniformLocationWith1f(m_uSharpen, cfg.sharpen);
    m_program->setUniformLocationWith2f(m_uTexel, texelX, texelY);

    m_output->visit();
}

void VisionFilter::reset() {
    if (m_capturing && m_target) {
        m_target->end();
        m_capturing = false;
    }
    m_target = nullptr;
    m_output = nullptr;
    m_targetSize = CCSizeMake(0.f, 0.f);
}
