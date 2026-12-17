/** Advanced color processing demo using HGL containers and logging only. */
#include <hgl/color/ColorDithering.h>
#include <hgl/type/ValueArray.h>
#include <hgl/log/Log.h>
#include <hgl/log/Logger.h>

int main()
{
    hgl::logger::InitLogger(OS_TEXT("ColorAdvancedTest"));
    using namespace hgl;
    constexpr int width = 16, height = 8;
    ValueArray<Color3f> image, quantized, dithered;
    image.Reserve(width * height);
    quantized.Resize(width * height);
    dithered.Resize(width * height);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            const float value = float(x) / float(width - 1);
            image.Add(Color3f(value, value, value));
            const int index = y * width + x;
            quantized[index] = QuantizeColor3f(image[index], 3);
            dithered[index] = BayerDitherer::Dither(image[index], x, y, 4);
        }

    float error_no_dither = 0.0f, error_with_dither = 0.0f;
    for (int i = 0; i < image.GetCount(); ++i)
    {
        error_no_dither += QuantizationError3f(image[i], quantized[i]);
        error_with_dither += QuantizationError3f(image[i], dithered[i]);
    }
    GLogInfo(u8"Gradient %dx%d squared error: quantized=%.4f dithered=%.4f", width, height, error_no_dither, error_with_dither);

    RandomDitherer random(2024);
    const Color3f noisy = random.Dither(Color3f(0.5f, 0.25f, 0.75f), 0.05f, 5);
    GLogInfo(u8"Random dithered=(%.4f,%.4f,%.4f)", noisy.r, noisy.g, noisy.b);

    ValueArray<Color3f> palette;
    palette.Add(Color3f(0, 0, 0));
    palette.Add(Color3f(0.5f, 0.5f, 0.5f));
    palette.Add(Color3f(1, 1, 1));
    const int nearest = FindNearestPaletteColor(Color3f(0.6f, 0.6f, 0.6f), palette);
    GLogInfo(u8"Advanced palette nearest=%d", nearest);
    return 0;
}
