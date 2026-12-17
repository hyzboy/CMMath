/** Color conversion demo using HGL color primitives. */
#include <hgl/color/Color.h>
#include <hgl/color/Color3ub.h>
#include <hgl/color/HSL.h>
#include <hgl/color/HSV.h>
#include <hgl/color/CMYKf.h>
#include <hgl/color/LinearColor3f.h>
#include <hgl/log/Log.h>
#include <hgl/log/Logger.h>

int main()
{
    hgl::logger::InitLogger(OS_TEXT("ColorConversionTest"));
    using namespace hgl;
    const Color3f original(0.8f, 0.4f, 0.2f);
    const Color3ub bytes = original.toColor3ub();
    const HSLf hsl = RGB2HSL(original);
    const HSVf hsv = RGB2HSV(original);
    const Color3f from_hsl = HSL2RGB(hsl);
    const Color3f from_hsv = HSV2RGB(hsv);
    const LinearColor3f linear(original);
    const Color3f encoded = linear.toSRGB();
    const CMYKf cmyk(original);
    GLogInfo(u8"RGB=(%.3f,%.3f,%.3f) bytes=(%u,%u,%u)", original.r, original.g, original.b, unsigned(bytes.r), unsigned(bytes.g), unsigned(bytes.b));
    GLogInfo(u8"H=%.2f S=%.3f L=%.3f / V=%.3f", hsl.h, hsl.s, hsl.l, hsv.v);
    GLogInfo(u8"HSL->RGB=(%.3f,%.3f,%.3f) HSV->RGB=(%.3f,%.3f,%.3f)", from_hsl.r, from_hsl.g, from_hsl.b, from_hsv.r, from_hsv.g, from_hsv.b);
    GLogInfo(u8"Linear=(%.4f,%.4f,%.4f) sRGB=(%.3f,%.3f,%.3f)", linear.r, linear.g, linear.b, encoded.r, encoded.g, encoded.b);
    const Color3f cmyk_rgb = cmyk.toRGB();
    GLogInfo(u8"CMYK=(%.3f,%.3f,%.3f,%.3f) -> RGB=(%.3f,%.3f,%.3f)", cmyk.x, cmyk.y, cmyk.z, cmyk.w, cmyk_rgb.r, cmyk_rgb.g, cmyk_rgb.b);
    return 0;
}
