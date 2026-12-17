/**
 * Color.h - Color math operations built on CMCoreType color primitives.
 */

#pragma once

#include <hgl/color/Color3f.h>
#include <hgl/color/Color4f.h>
#include <hgl/color/LinearColor3f.h>
#include <hgl/color/ColorLerp.h>
#include <hgl/color/HSL.h>
#include <hgl/color/HSV.h>
#include <hgl/color/ColorUtils.h>
#include <hgl/math/VectorTypes.h>
#include <hgl/math/VectorOperations.h>
#include <hgl/math/VectorLerp.h>

namespace hgl::math
{
    // ==================== 预定义颜色常量 ====================
    namespace Colors
    {
        const Color3f Red       (1.0f, 0.0f, 0.0f);
        const Color3f Green     (0.0f, 1.0f, 0.0f);
        const Color3f Blue      (0.0f, 0.0f, 1.0f);
        const Color3f White     (1.0f, 1.0f, 1.0f);
        const Color3f Black     (0.0f, 0.0f, 0.0f);
        const Color3f Yellow    (1.0f, 1.0f, 0.0f);
        const Color3f Cyan      (0.0f, 1.0f, 1.0f);
        const Color3f Magenta   (1.0f, 0.0f, 1.0f);
        const Color3f Gray      (0.5f, 0.5f, 0.5f);
        const Color3f DarkGray  (0.25f, 0.25f, 0.25f);
        const Color3f LightGray (0.75f, 0.75f, 0.75f);
        const Color3f Orange    (1.0f, 0.5f, 0.0f);
        const Color3f Purple    (0.5f, 0.0f, 0.5f);
        const Color3f Brown     (0.6f, 0.4f, 0.2f);
        const Color3f Pink      (1.0f, 0.75f, 0.8f);
        const Color4f Transparent(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // ==================== 颜色空间转换 ====================
    /// H is in degrees [0,360), S/V are normalized.
    HSVf RGBtoHSV(const Color3f &rgb);
    Color3f HSVtoRGB(const HSVf &hsv);

    /// H is in degrees [0,360), S/L are normalized.
    HSLf RGBtoHSL(const Color3f &rgb);
    Color3f HSLtoRGB(const HSLf &hsl);

    // ==================== 颜色插值 ====================
    inline Color3f ColorLerp(const Color3f &c1, const Color3f &c2, float t)
    {
        return hgl::ColorLerp(c1, c2, t);
    }

    inline Color4f ColorLerp(const Color4f &c1, const Color4f &c2, float t)
    {
        return hgl::ColorLerp(c1, c2, t);
    }

    /// Circular HSV hue interpolation.
    Color3f ColorLerpHSV(const Color3f &c1, const Color3f &c2, float t);

    // ==================== 颜色调整（LDR sRGB 语义） ====================
    Color3f Desaturate(const Color3f &color, float amount);

    inline Color3f AdjustBrightness(const Color3f &color, float factor)
    {
        return Color3f(ColorClamp01(color.r * factor),
                       ColorClamp01(color.g * factor),
                       ColorClamp01(color.b * factor));
    }

    Color3f AdjustContrast(const Color3f &color, float factor);
    Color3f AdjustHue(const Color3f &color, float shift);
    Color3f AdjustSaturation(const Color3f &color, float factor);

    // ==================== Tone Mapping（线性 HDR -> 线性 LDR） ====================
    /// All tone mappers take linear HDR colors and return linear LDR colors in [0,1].
    /// Call LinearColor3f::toSRGB() when a display-encoded result is needed.
    LinearColor3f ToneMapReinhard(const LinearColor3f &hdr);
    LinearColor3f ToneMapReinhardExtended(const LinearColor3f &hdr, float white_point);
    LinearColor3f ToneMapACES(const LinearColor3f &hdr);
    LinearColor3f ToneMapUncharted2(const LinearColor3f &hdr);

    // ==================== 辅助函数 ====================
    inline float GetLuminance(const Color3f &color)
    {
        return RGB2LumBT709(color.r, color.g, color.b);
    }

    inline Color3f ClampColor(const Color3f &color)
    {
        return Color3f(ColorClamp01(color.r), ColorClamp01(color.g), ColorClamp01(color.b));
    }

    inline Color4f ClampColor(const Color4f &color)
    {
        return Color4f(ColorClamp01(color.r), ColorClamp01(color.g), ColorClamp01(color.b), ColorClamp01(color.a));
    }

    inline Color3f ColorFromBytes(uint8_t r, uint8_t g, uint8_t b)
    {
        return Color3f(ColorFromUNorm8(r), ColorFromUNorm8(g), ColorFromUNorm8(b));
    }

    inline Color4f ColorFromBytes(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
    {
        return Color4f(ColorFromUNorm8(r), ColorFromUNorm8(g), ColorFromUNorm8(b), ColorFromUNorm8(a));
    }

    // ==================== uint8 颜色插值 ====================
    inline Vector3u8 ColorLerpU8(const Vector3u8 &c1, const Vector3u8 &c2, float t)
    {
        return Lerp(c1, c2, t);
    }

    inline Vector4u8 ColorLerpU8(const Vector4u8 &c1, const Vector4u8 &c2, float t)
    {
        return Lerp(c1, c2, t);
    }
}//namespace hgl::math
