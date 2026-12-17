/** Color quantization demo using HGL color primitives and ValueArray. */
#include <hgl/color/ColorQuantize.h>
#include <hgl/log/Log.h>
#include <hgl/log/Logger.h>

int main()
{
    hgl::logger::InitLogger(OS_TEXT("ColorQuantizeTest"));
    using namespace hgl;
    const Color3f color(0.8f, 0.4f, 0.2f);
    const Color3f q8 = QuantizeColor3f(color, 8);
    const Color3f q4 = QuantizeColor3f(color, 4);
    const Color3f q2 = QuantizeColor3f(color, 2);
    GLogInfo(u8"Color3f bits 8/4/2: (%.4f,%.4f,%.4f) (%.4f,%.4f,%.4f) (%.4f,%.4f,%.4f)", q8.r, q8.g, q8.b, q4.r, q4.g, q4.b, q2.r, q2.g, q2.b);

    const Color3ub byte_color(204, 102, 51);
    const Color3ub b8 = QuantizeColor3ub(byte_color, 8);
    const Color3ub b1 = QuantizeColor3ub(byte_color, 1);
    GLogInfo(u8"Color3ub bits 8/1: (%u,%u,%u) (%u,%u,%u)", unsigned(b8.r), unsigned(b8.g), unsigned(b8.b), unsigned(b1.r), unsigned(b1.g), unsigned(b1.b));

    ValueArray<Color3f> palette;
    palette.Add(Color3f(1, 0, 0));
    palette.Add(Color3f(0, 1, 0));
    palette.Add(Color3f(0, 0, 1));
    const int nearest = FindNearestPaletteColor(Color3f(0.9f, 0.1f, 0.05f), palette);
    GLogInfo(u8"Nearest palette index=%d distance=%.4f", nearest, GetPaletteColorDistance(Color3f(0.9f, 0.1f, 0.05f), palette[nearest]));

    const Color4f q4f = QuantizeColor4f(Color4f(0.8f, 0.4f, 0.2f, 0.6f), 4);
    GLogInfo(u8"Color4f 4-bit RGBA=(%.4f,%.4f,%.4f,%.4f)", q4f.r, q4f.g, q4f.b, q4f.a);
    return 0;
}
