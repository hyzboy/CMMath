#include<hgl/color/ColorQuantize.h>
#include<hgl/color/ColorUtils.h>
#include<algorithm>
#include<cmath>

namespace hgl
{
    namespace
    {
        inline int ClampQuantBits(const int bits)
        {
            if(bits<1) return 1;
            if(bits>8) return 8;
            return bits;
        }

        inline uint8 QuantizeByte(const uint8 value,const int levels)
        {
            const float scaled=float(value) * float(levels) / 255.0f;
            const int q=static_cast<int>(std::floor(scaled+0.5f));
            return ColorRoundByte(float(q) * 255.0f / float(levels));
        }
    }

    //==================================================================================================
    // Bit-based Quantization
    //==================================================================================================

    Color3f QuantizeColor3f(const Color3f &color, int bits)
    {
        bits = ClampQuantBits(bits);
        const int levels = (1 << bits) - 1;
        const float inv_levels = 1.0f / float(levels);

        return Color3f(
            std::round(ColorClamp01(color.r) * float(levels)) * inv_levels,
            std::round(ColorClamp01(color.g) * float(levels)) * inv_levels,
            std::round(ColorClamp01(color.b) * float(levels)) * inv_levels
        );
    }

    Color3ub QuantizeColor3ub(const Color3ub &color, int bits)
    {
        bits = ClampQuantBits(bits);
        const int levels = (1 << bits) - 1;

        return Color3ub(
            QuantizeByte(color.r, levels),
            QuantizeByte(color.g, levels),
            QuantizeByte(color.b, levels)
        );
    }

    Color4f QuantizeColor4f(const Color4f &color, int bits)
    {
        bits = ClampQuantBits(bits);
        const int levels = (1 << bits) - 1;
        const float inv_levels = 1.0f / float(levels);

        return Color4f(
            std::round(ColorClamp01(color.r) * float(levels)) * inv_levels,
            std::round(ColorClamp01(color.g) * float(levels)) * inv_levels,
            std::round(ColorClamp01(color.b) * float(levels)) * inv_levels,
            std::round(ColorClamp01(color.a) * float(levels)) * inv_levels
        );
    }

    Color4ub QuantizeColor4ub(const Color4ub &color, int bits)
    {
        bits = ClampQuantBits(bits);
        const int levels = (1 << bits) - 1;

        return Color4ub(
            QuantizeByte(color.r, levels),
            QuantizeByte(color.g, levels),
            QuantizeByte(color.b, levels),
            QuantizeByte(color.a, levels)
        );
    }

    //==================================================================================================
    // Uniform Quantization
    //==================================================================================================

    Color3f UniformQuantize3f(const Color3f &color, int levels)
    {
        if(levels < 2) levels = 2;
        if(levels > 256) levels = 256;

        float step = 1.0f / (levels - 1);
        float inv_step = 1.0f / step;

        return Color3f(
            std::round(color.r * inv_step) * step,
            std::round(color.g * inv_step) * step,
            std::round(color.b * inv_step) * step
        );
    }

    //==================================================================================================
    // Error Calculation
    //==================================================================================================

    float QuantizationError3f(const Color3f &original, const Color3f &quantized)
    {
        float dr = original.r - quantized.r;
        float dg = original.g - quantized.g;
        float db = original.b - quantized.b;

        return dr*dr + dg*dg + db*db;
    }

    float QuantizationError3ub(const Color3ub &original, const Color3ub &quantized)
    {
        float dr = (original.r - quantized.r) / 255.0f;
        float dg = (original.g - quantized.g) / 255.0f;
        float db = (original.b - quantized.b) / 255.0f;

        return dr*dr + dg*dg + db*db;
    }

    //==================================================================================================
    // Palette-based Quantization
    //==================================================================================================

    int FindNearestPaletteColor(const Color3f &color, const ValueArray<Color3f> &palette)
    {
        if(palette.IsEmpty()) return -1;

        int best_idx = 0;
        float best_dist = QuantizationError3f(color, palette[0]);

        for(int i = 1; i < palette.GetCount(); ++i)
        {
            float dist = QuantizationError3f(color, palette[i]);
            if(dist < best_dist)
            {
                best_dist = dist;
                best_idx = i;
            }
        }

        return best_idx;
    }

    int FindNearestPaletteColor(const Color3ub &color, const ValueArray<Color3ub> &palette)
    {
        if(palette.IsEmpty()) return -1;

        int best_idx = 0;
        float best_dist = QuantizationError3ub(color, palette[0]);

        for(int i = 1; i < palette.GetCount(); ++i)
        {
            float dist = QuantizationError3ub(color, palette[i]);
            if(dist < best_dist)
            {
                best_dist = dist;
                best_idx = i;
            }
        }

        return best_idx;
    }

    float GetPaletteColorDistance(const Color3f &color, const Color3f &palette_color)
    {
        return std::sqrt(QuantizationError3f(color, palette_color));
    }

} // namespace hgl
