/** Color math, quantization and dithering regression tests. */

#include <hgl/math/Color.h>
#include <hgl/color/ColorQuantize.h>
#include <hgl/color/ColorDithering.h>
#include <hgl/log/Log.h>
#include <hgl/log/Logger.h>
#include <cmath>
#include <limits>

using namespace hgl;

namespace
{
    int checks = 0;
    int failed = 0;

    bool Check(bool ok, const char *what)
    {
        ++checks;
        if (!ok)
        {
            ++failed;
            GLogError(u8"[FAIL] %s", what);
        }
        return ok;
    }

    bool Near(float a, float b, float eps = 1e-4f)
    {
        return std::fabs(a - b) <= eps;
    }

    bool ArgsEqual(const Color3f &a, const Color3f &b, float eps = 1e-5f)
    {
        return Near(a.r, b.r, eps) && Near(a.g, b.g, eps) && Near(a.b, b.b, eps);
    }

    void TestColorMath()
    {
        Color3f mixed = math::ColorLerp(Color3f(1, 0, 0), Color3f(0, 0, 1), 0.5f);
        Check(ArgsEqual(mixed, Color3f(0.5f, 0.0f, 0.5f)), "TP-1 ColorLerp works with decreasing channels");
        Color4f mixed4 = math::ColorLerp(Color4f(1, 0, 0, 0), Color4f(0, 0, 1, 1), 0.5f);
        Check(Near(mixed4.r, 0.5f) && Near(mixed4.a, 0.5f), "TP-1 Color4f free lerp keeps alpha");

        HSVf hsv = math::RGBtoHSV(Color3f(0, 1, 0));
        Check(Near(hsv.h, 120.0f, 0.01f) && Near(hsv.s, 1.0f), "TP-1 RGBtoHSV wrapper exposes degree hue");
        HSLf hsl = math::RGBtoHSL(Color3f(0, 0, 1));
        Check(Near(hsl.h, 240.0f, 0.01f) && Near(hsl.l, 0.5f), "TP-1 RGBtoHSL wrapper exposes degree hue");
        Check(ArgsEqual(math::HSVtoRGB(hsv), Color3f(0, 1, 0), 1e-4f), "TP-1 HSVtoRGB roundtrip");
        const Color3f hue350 = math::HSVtoRGB(HSVf{350.0f, 1.0f, 1.0f});
        const Color3f hue10 = math::HSVtoRGB(HSVf{10.0f, 1.0f, 1.0f});
        Check(ArgsEqual(math::ColorLerpHSV(hue350, hue10, 0.5f), Color3f(1.0f, 0.0f, 0.0f), 1e-4f), "TP-1 ColorLerpHSV takes the shortest path across hue 0");
        Check(ArgsEqual(math::AdjustHue(Color3f(1, 0, 0), -30.0f), Color3f(1.0f, 0.0f, 0.5f), 1e-4f), "TP-1 negative AdjustHue wraps hue");

        Color3f contrast = math::AdjustContrast(Color3f(0.25f, 0.5f, 0.75f), 2.0f);
        Check(ArgsEqual(contrast, Color3f(0.0f, 0.5f, 1.0f), 1e-5f), "TP-1 AdjustContrast handles negative differences");
        Check(ArgsEqual(math::Desaturate(Color3f(1, 0, 0), 1.0f), Color3f(0.2126f, 0.2126f, 0.2126f), 1e-4f), "TP-1 Desaturate to Rec.709 gray");
        Check(ArgsEqual(math::ClampColor(Color3f(2, -1, 0.5f)), Color3f(1, 0, 0.5f)), "TP-1 ClampColor");

        LinearColor3f reinhard = math::ToneMapReinhard(LinearColor3f(0.5f));
        Check(Near(reinhard.r, 1.0f / 3.0f, 1e-5f), "TP-1 Reinhard references");
        LinearColor3f hdr = math::ToneMapReinhard(LinearColor3f(4.0f, 2.0f, 0.5f));
        Check(Near(hdr.r, 0.8f, 1e-5f) && Near(hdr.g, 2.0f / 3.0f, 1e-5f) && hdr.b < 1.0f, "TP-1 Reinhard accepts HDR > 1");
        LinearColor3f ext = math::ToneMapReinhardExtended(LinearColor3f(2.0f, 2.0f, 2.0f), 2.0f);
        Check(Near(ext.r, 1.0f, 1e-5f), "TP-1 Extended Reinhard maps white point");
        LinearColor3f bad_ext = math::ToneMapReinhardExtended(LinearColor3f(2.0f), 0.0f);
        Check(std::isfinite(bad_ext.r) && bad_ext.r == 0.0f, "TP-1 Extended Reinhard rejects invalid white point");
        LinearColor3f aces1 = math::ToneMapACES(LinearColor3f(1.0f));
        LinearColor3f aces4 = math::ToneMapACES(LinearColor3f(4.0f));
        Check(aces1.r > 0.0f && aces1.r < 1.0f && aces4.r > aces1.r && aces4.r <= 1.0f, "TP-1 ACES accepts HDR and is monotonic");
        LinearColor3f u2_1 = math::ToneMapUncharted2(LinearColor3f(1.0f));
        LinearColor3f u2_4 = math::ToneMapUncharted2(LinearColor3f(4.0f));
        Check(std::isfinite(u2_1.r) && u2_4.r > u2_1.r && u2_4.r <= 1.0f && u2_1.r >= 0.0f, "TP-1 Uncharted2 finite monotonic HDR");
        Check(math::ToneMapReinhard(LinearColor3f(std::numeric_limits<float>::infinity())).r == 1.0f, "TP-1 tone map handles infinity");
    }

    void TestQuantize()
    {
        Color3f qf = QuantizeColor3f(Color3f(1.0f, 0.5f, 0.25f), 1);
        Check(ArgsEqual(qf, Color3f(1, 1, 0)), "TP-2 float bits=1 uses levels=1");
        Color3ub q = QuantizeColor3ub(Color3ub(255, 128, 64), 1);
        Check(q == Color3ub(255, 255, 0), "TP-2 uint8 bits=1 matches float levels");
        Check(QuantizeColor3ub(Color3ub(17, 99, 201), 8) == Color3ub(17, 99, 201), "TP-2 uint8 bits=8 is identity");
        Check(QuantizeColor3ub(Color3ub(17, 99, 201), 0) == QuantizeColor3ub(Color3ub(17, 99, 201), 1), "TP-2 bits below range clamp to 1");
        Check(Near(QuantizeColor3f(Color3f(0.25f, 0.5f, 0.75f), 99).r, 64.0f / 255.0f), "TP-2 bits above range clamp to 8");

        const uint8 samples[5] = {0, 64, 128, 192, 255};
        bool matched = true;
        for (int bits = 1; bits <= 8; ++bits)
        {
            for (int i = 0; i < 5; ++i)
            {
                const Color3ub c(samples[i], samples[4 - i], samples[(i + 2) % 5]);
                const Color3ub qb = QuantizeColor3ub(c, bits);
                const Color3f qflo = QuantizeColor3f(c.toColor3f(), bits);
                matched = matched
                    && qb.r == ColorUNorm8(qflo.r)
                    && qb.g == ColorUNorm8(qflo.g)
                    && qb.b == ColorUNorm8(qflo.b);
            }
        }
        Check(matched, "TP-2 float/uint8 quantization agree at all bit depths");

        Color4f q4f = QuantizeColor4f(Color4f(1.0f, 0.5f, 0.25f, 0.5f), 1);
        Check(Near(q4f.r, 1.0f) && Near(q4f.g, 1.0f) && Near(q4f.b, 0.0f) && Near(q4f.a, 1.0f), "TP-2 Color4f quantizes alpha consistently");
        Color4ub q4b = QuantizeColor4ub(Color4ub(255, 128, 64, 128), 1);
        Check(q4b == Color4ub(255, 255, 0, 255), "TP-2 Color4ub quantizes alpha consistently");

        ValueArray<Color3f> palette;
        palette.Add(Color3f(1, 0, 0));
        palette.Add(Color3f(0, 0, 1));
        Check(FindNearestPaletteColor(Color3f(0.1f, 0, 0.9f), palette) == 1, "TP-2 HGL palette nearest color");
        ValueArray<Color3f> empty;
        Check(FindNearestPaletteColor(Color3f(0, 0, 0), empty) == -1, "TP-2 empty palette returns -1");
        Check(Near(GetPaletteColorDistance(Color3f(0, 0, 0), Color3f(1, 0, 0)), 1.0f), "TP-2 palette Euclidean distance");
    }

    void TestDithering()
    {
        double sum = 0.0;
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                sum += BayerDitherer::GetThreshold(x, y);
        Check(Near(static_cast<float>(sum / 16.0), 0.5f, 1e-5f), "TP-3 Bayer thresholds are centered and unbiased");
        int ones = 0;
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                if (BayerDitherer::Dither(Color3f(0.5f), x, y, 2).r > 0.5f)
                    ++ones;
        Check(ones == 8, "TP-3 Bayer mid-gray balances two levels");
        Check(BayerDitherer::Dither(Color3f(1.0f), 0, 0, 2).r == 1.0f && BayerDitherer::Dither(Color3f(0.0f), 0, 0, 2).r == 0.0f, "TP-3 Bayer preserves endpoints");

        RandomDitherer a(12345), b(12345);
        const Color3f c(0.4f, 0.5f, 0.6f);
        Check(ArgsEqual(a.Dither(c, 0.05f, 5), b.Dither(c, 0.05f, 5)), "TP-3 explicit seed is reproducible");
        RandomDitherer copy_a = a;
        Check(ArgsEqual(a.Dither(c, 0.05f, 5), copy_a.Dither(c, 0.05f, 5)), "TP-3 RandomDitherer copy has independent RNG state");
        Check(ArgsEqual(a.Dither(c, 0.0f, 4), QuantizeColor3f(c, 4)), "TP-3 zero noise equals quantizer");
        a.SetSeed(99);
        b.SetSeed(99);
        Check(ArgsEqual(a.Dither(c, 0.05f, 5), b.Dither(c, 0.05f, 5)), "TP-3 SetSeed reproduces sequence");

        constexpr int width = 16, height = 8;
        ValueArray<Color3f> src;
        ValueArray<Color3f> dst;
        src.Reserve(width * height);
        for (int i = 0; i < width * height; ++i)
            src.Add(Color3f(0.4f, 0.4f, 0.4f));
        dst.Resize(width * height);
        Check(FloydSteinbergDitherer::Dither(src.GetData(), dst.GetData(), width, height, 1), "TP-3 Floyd-Steinberg accepts image buffer");
        int fs_ones = 0;
        bool fs_levels = true;
        for (int i = 0; i < dst.GetCount(); ++i)
        {
            fs_levels = fs_levels && (dst[i].r == 0.0f || dst[i].r == 1.0f) && dst[i].g == dst[i].r && dst[i].b == dst[i].r;
            if (dst[i].r > 0.5f)
                ++fs_ones;
        }
        Check(fs_levels, "TP-3 Floyd-Steinberg output uses quantized levels");
        Check(fs_ones > 20 && fs_ones < 80, "TP-3 Floyd-Steinberg preserves approximate gray average");
        Check(FloydSteinbergDitherer::Dither(src.GetData(), src.GetData(), width, height, 2), "TP-3 Floyd-Steinberg supports in-place image");
        Check(!FloydSteinbergDitherer::Dither(nullptr, dst.GetData(), width, height, 1), "TP-3 Floyd-Steinberg rejects null source");
        Check(!FloydSteinbergDitherer::Dither(src.GetData(), dst.GetData(), 0, height, 1), "TP-3 Floyd-Steinberg rejects empty image");

        ValueArray<Color3f> bw;
        bw.Add(Color3f(0, 0, 0));
        bw.Add(Color3f(1, 1, 1));
        ValueArray<Color3f> no_palette;
        Check(PaletteDither(Color3f(0.52f, 0.52f, 0.52f), no_palette, 0, 0, 0.1f) == -1, "TP-3 palette dither rejects empty palette");
        Check(PaletteDither(Color3f(0.1f, 0.9f, 0.2f), bw, 1, 2, 0.0f) == FindNearestPaletteColor(Color3f(0.1f, 0.9f, 0.2f), bw), "TP-3 palette dither amplitude zero equals nearest");
        bool saw_black = false, saw_white = false;
        for (uint32 y = 0; y < 4; ++y)
        {
            for (uint32 x = 0; x < 4; ++x)
            {
                const int idx = PaletteDither(Color3f(0.52f, 0.52f, 0.52f), bw, x, y, 0.1f);
                saw_black = saw_black || idx == 0;
                saw_white = saw_white || idx == 1;
            }
        }
        Check(saw_black && saw_white, "TP-3 palette ordered dither produces varying choices");
    }
}

int main()
{
    hgl::logger::InitLogger(OS_TEXT("TestColorProcessing"));
    TestColorMath();
    TestQuantize();
    TestDithering();
    if (failed)
    {
        GLogError(u8"[TestColorProcessing] FAIL %d/%d", failed, checks);
        return 1;
    }
    GLogInfo(u8"[TestColorProcessing] PASS %d checks", checks);
    return 0;
}
