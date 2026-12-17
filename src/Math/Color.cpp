/**
 * Color.cpp - Color conversions and LDR/HDR operations.
 * Color-space conversion formulas live in CMCoreType; this file holds only math-facing wrappers and HDR tone mapping.
 */

#include <hgl/math/Color.h>
#include <cmath>

namespace hgl::math
{
    HSVf RGBtoHSV(const Color3f &rgb)
    {
        return hgl::RGB2HSV(rgb);
    }

    Color3f HSVtoRGB(const HSVf &hsv)
    {
        return hgl::HSV2RGB(hsv);
    }

    HSLf RGBtoHSL(const Color3f &rgb)
    {
        return hgl::RGB2HSL(rgb);
    }

    Color3f HSLtoRGB(const HSLf &hsl)
    {
        return hgl::HSL2RGB(hsl);
    }

    Color3f ColorLerpHSV(const Color3f &c1, const Color3f &c2, float t)
    {
        HSVf hsv1 = RGBtoHSV(c1);
        HSVf hsv2 = RGBtoHSV(c2);

        float h1 = hsv1.h;
        float h2 = hsv2.h;
        const float hue_diff = h2 - h1;
        if (hue_diff > 180.0f)
            h1 += 360.0f;
        else if (hue_diff < -180.0f)
            h2 += 360.0f;

        HSVf mixed;
        mixed.h = h1 + (h2 - h1) * t;
        mixed.s = ColorClamp01(hsv1.s + (hsv2.s - hsv1.s) * t);
        mixed.v = ColorClamp01(hsv1.v + (hsv2.v - hsv1.v) * t);
        return HSVtoRGB(mixed);
    }

    Color3f Desaturate(const Color3f &color, float amount)
    {
        const float a = ColorClamp01(amount);
        const float luminance = GetLuminance(color);
        const Color3f gray(luminance, luminance, luminance);
        return hgl::ColorLerp(color, gray, a);
    }

    Color3f AdjustContrast(const Color3f &color, float factor)
    {
        if (!std::isfinite(factor))
            return color;

        const float r = 0.5f + (color.r - 0.5f) * factor;
        const float g = 0.5f + (color.g - 0.5f) * factor;
        const float b = 0.5f + (color.b - 0.5f) * factor;
        return Color3f(ColorClamp01(r), ColorClamp01(g), ColorClamp01(b));
    }

    Color3f AdjustHue(const Color3f &color, float shift)
    {
        if (!std::isfinite(shift))
            return color;

        HSVf hsv = RGBtoHSV(color);
        hsv.h += shift;
        return HSVtoRGB(hsv);
    }

    Color3f AdjustSaturation(const Color3f &color, float factor)
    {
        if (!std::isfinite(factor))
            return color;

        HSVf hsv = RGBtoHSV(color);
        hsv.s = ColorClamp01(hsv.s * factor);
        return HSVtoRGB(hsv);
    }

    static float PositiveHDR(const float value)
    {
        if (!(value > 0.0f))
            return 0.0f;
        return std::isfinite(value) ? value : 0.0f;
    }

    static float ToneMapReinhardChannel(const float value)
    {
        if (!(value > 0.0f))
            return 0.0f;
        if (std::isinf(value))
            return 1.0f;
        if (!std::isfinite(value))
            return 0.0f;
        return value / (1.0f + value);
    }

    LinearColor3f ToneMapReinhard(const LinearColor3f &hdr)
    {
        return LinearColor3f(ToneMapReinhardChannel(hdr.r),
                             ToneMapReinhardChannel(hdr.g),
                             ToneMapReinhardChannel(hdr.b));
    }

    static float ToneMapReinhardExtendedChannel(const float value, const float white_sq)
    {
        if (!(value > 0.0f))
            return 0.0f;
        if (std::isinf(value))
            return 1.0f;
        if (!std::isfinite(value))
            return 0.0f;
        return ColorClamp01(value * (1.0f + value / white_sq) / (1.0f + value));
    }

    LinearColor3f ToneMapReinhardExtended(const LinearColor3f &hdr, float white_point)
    {
        if (!(white_point > 0.0f) || !std::isfinite(white_point))
            return LinearColor3f(0.0f, 0.0f, 0.0f);

        const float white_sq = white_point * white_point;
        return LinearColor3f(ToneMapReinhardExtendedChannel(hdr.r, white_sq),
                             ToneMapReinhardExtendedChannel(hdr.g, white_sq),
                             ToneMapReinhardExtendedChannel(hdr.b, white_sq));
    }

    static float ToneMapACESChannel(const float input)
    {
        const float x = PositiveHDR(input);
        if (!std::isfinite(x))
            return 1.0f;
        const float a = 2.51f;
        const float b = 0.03f;
        const float c = 2.43f;
        const float d = 0.59f;
        const float e = 0.14f;
        return ColorClamp01((x * (a * x + b)) / (x * (c * x + d) + e));
    }

    LinearColor3f ToneMapACES(const LinearColor3f &hdr)
    {
        return LinearColor3f(ToneMapACESChannel(hdr.r),
                             ToneMapACESChannel(hdr.g),
                             ToneMapACESChannel(hdr.b));
    }

    static float Uncharted2ToneMapFunc(const float x)
    {
        const float A = 0.15f;
        const float B = 0.50f;
        const float C = 0.10f;
        const float D = 0.20f;
        const float E = 0.02f;
        const float F = 0.30f;
        return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
    }

    static float ToneMapUncharted2Channel(const float input, const float white_scale)
    {
        const float x = PositiveHDR(input);
        if (!std::isfinite(x))
            return 1.0f;
        return ColorClamp01(Uncharted2ToneMapFunc(x * 2.0f) * white_scale);
    }

    LinearColor3f ToneMapUncharted2(const LinearColor3f &hdr)
    {
        const float white_scale = 1.0f / Uncharted2ToneMapFunc(11.2f);
        return LinearColor3f(ToneMapUncharted2Channel(hdr.r, white_scale),
                             ToneMapUncharted2Channel(hdr.g, white_scale),
                             ToneMapUncharted2Channel(hdr.b, white_scale));
    }
}//namespace hgl::math
