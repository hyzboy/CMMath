/** Dithering demo: ordered Bayer, deterministic random, Floyd-Steinberg image and palette dithering. */
#include <hgl/color/ColorDithering.h>
#include <hgl/type/ValueArray.h>
#include <hgl/log/Log.h>
#include <hgl/log/Logger.h>

int main()
{
    hgl::logger::InitLogger(OS_TEXT("ColorDitheringTest"));
    using namespace hgl;
    const Color3f gray(0.5f, 0.5f, 0.5f);
    const Color3f ordered = BayerDitherer::Dither(gray, 1, 2, 2);
    GLogInfo(u8"Bayer output=(%.3f,%.3f,%.3f) threshold=%.4f", ordered.r, ordered.g, ordered.b, BayerDitherer::GetThreshold(1, 2));

    RandomDitherer random_a(12345), random_b(12345);
    const Color3f r1 = random_a.Dither(gray, 0.05f, 4);
    const Color3f r2 = random_b.Dither(gray, 0.05f, 4);
    GLogInfo(u8"Seeded random reproducible=%d output=(%.4f,%.4f,%.4f)", r1.r == r2.r && r1.g == r2.g && r1.b == r2.b, r1.r, r1.g, r1.b);

    constexpr int width = 8, height = 4;
    ValueArray<Color3f> source, target;
    source.Reserve(width * height);
    for (int i = 0; i < width * height; ++i)
        source.Add(Color3f(0.4f, 0.4f, 0.4f));
    target.Resize(width * height);
    const bool ok = FloydSteinbergDitherer::Dither(source.GetData(), target.GetData(), width, height, 1);
    GLogInfo(u8"Floyd-Steinberg image %dx%d ok=%d first=(%.2f,%.2f,%.2f)", width, height, ok ? 1 : 0, target[0].r, target[0].g, target[0].b);

    ValueArray<Color3f> palette;
    palette.Add(Color3f(0, 0, 0));
    palette.Add(Color3f(1, 1, 1));
    int black = 0, white = 0;
    for (uint32 y = 0; y < 4; ++y)
        for (uint32 x = 0; x < 4; ++x)
        {
            const int index = PaletteDither(Color3f(0.52f, 0.52f, 0.52f), palette, x, y, 0.1f);
            if (index == 0) ++black; else if (index == 1) ++white;
        }
    GLogInfo(u8"Palette dither black=%d white=%d", black, white);
    return 0;
}
