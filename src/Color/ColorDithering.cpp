#include<hgl/color/ColorDithering.h>
#include<hgl/color/ColorUtils.h>
#include<algorithm>
#include<cmath>

namespace hgl
{
    namespace
    {
        constexpr float BAYER_4x4[4][4] = {
            {  0.0f,  8.0f,  2.0f, 10.0f },
            { 12.0f,  4.0f, 14.0f,  6.0f },
            {  3.0f, 11.0f,  1.0f,  9.0f },
            { 15.0f,  7.0f, 13.0f,  5.0f }
        };

        inline int ClampDitherBits(const int bits)
        {
            if(bits<1) return 1;
            if(bits>8) return 8;
            return bits;
        }
    }

    bool FloydSteinbergDitherer::Dither(const Color3f *source, Color3f *target, int width, int height, int bits)
    {
        if(!source || !target || width<=0 || height<=0)
            return false;

        bits = ClampDitherBits(bits);
        const int levels = (1 << bits) - 1;
        const int stride = (width + 2) * 3;

        ValueArray<float> err_cur;
        ValueArray<float> err_next;
        err_cur.Resize(stride);
        err_next.Resize(stride);
        for(int i=0;i<stride;++i)
        {
            err_cur[i]=0.0f;
            err_next[i]=0.0f;
        }

        for(int y=0;y<height;++y)
        {
            for(int x=0;x<width;++x)
            {
                const Color3f &src=source[y * width + x];
                const int eidx=(x + 1) * 3;
                const float ar=ColorClamp01(src.r + err_cur[eidx]);
                const float ag=ColorClamp01(src.g + err_cur[eidx + 1]);
                const float ab=ColorClamp01(src.b + err_cur[eidx + 2]);
                const Color3f q=QuantizeColor3f(Color3f(ar, ag, ab), bits);

                const float er=ar - q.r;
                const float eg=ag - q.g;
                const float eb=ab - q.b;

                const int right=(x + 2) * 3;
                const int down_left=x * 3;
                const int down=(x + 1) * 3;
                const int down_right=(x + 2) * 3;

                err_cur[right    ] += er * (7.0f / 16.0f);
                err_cur[right + 1] += eg * (7.0f / 16.0f);
                err_cur[right + 2] += eb * (7.0f / 16.0f);

                err_next[down_left    ] += er * (3.0f / 16.0f);
                err_next[down_left + 1] += eg * (3.0f / 16.0f);
                err_next[down_left + 2] += eb * (3.0f / 16.0f);

                err_next[down    ] += er * (5.0f / 16.0f);
                err_next[down + 1] += eg * (5.0f / 16.0f);
                err_next[down + 2] += eb * (5.0f / 16.0f);

                err_next[down_right    ] += er * (1.0f / 16.0f);
                err_next[down_right + 1] += eg * (1.0f / 16.0f);
                err_next[down_right + 2] += eb * (1.0f / 16.0f);

                target[y * width + x]=q;
            }

            err_cur = err_next;
            for(int i=0;i<stride;++i)
                err_next[i]=0.0f;
        }

        return true;
    }

    Color3f BayerDitherer::Dither(const Color3f &original, int x, int y, int levels)
    {
        if(levels < 2) levels = 2;
        if(levels > 256) levels = 256;

        const float threshold = GetThreshold(x, y);
        const float r = ColorClamp01(original.r) * float(levels - 1);
        const float g = ColorClamp01(original.g) * float(levels - 1);
        const float b = ColorClamp01(original.b) * float(levels - 1);

        const float r_floor = std::floor(r);
        const float g_floor = std::floor(g);
        const float b_floor = std::floor(b);

        const float r_q = ((r - r_floor) > threshold ? r_floor + 1.0f : r_floor) / float(levels - 1);
        const float g_q = ((g - g_floor) > threshold ? g_floor + 1.0f : g_floor) / float(levels - 1);
        const float b_q = ((b - b_floor) > threshold ? b_floor + 1.0f : b_floor) / float(levels - 1);

        return Color3f(ColorClamp01(r_q), ColorClamp01(g_q), ColorClamp01(b_q));
    }

    Color3ub BayerDitherer::Dither(const Color3ub &original, int x, int y, int levels)
    {
        const Color3f original_f(ColorFromUNorm8(original.r), ColorFromUNorm8(original.g), ColorFromUNorm8(original.b));
        const Color3f dithered_f = Dither(original_f, x, y, levels);
        return Color3ub(ColorUNorm8(dithered_f.r), ColorUNorm8(dithered_f.g), ColorUNorm8(dithered_f.b));
    }

    float BayerDitherer::GetThreshold(int x, int y)
    {
        return (BAYER_4x4[y & 3][x & 3] + 0.5f) / 16.0f;
    }

    RandomDitherer::RandomDitherer(uint32_t seed)
        : generator(seed)
    {
    }

    Color3f RandomDitherer::Dither(const Color3f &original, float noise_amount, int bits)
    {
        const float amount=ColorClamp01(noise_amount);
        const float noise_r = (generator.NextFloat() - 0.5f) * 2.0f * amount;
        const float noise_g = (generator.NextFloat() - 0.5f) * 2.0f * amount;
        const float noise_b = (generator.NextFloat() - 0.5f) * 2.0f * amount;

        const Color3f dithered(
            ColorClamp01(original.r + noise_r),
            ColorClamp01(original.g + noise_g),
            ColorClamp01(original.b + noise_b)
        );

        return QuantizeColor3f(dithered, bits);
    }

    Color3ub RandomDitherer::Dither(const Color3ub &original, float noise_amount, int bits)
    {
        const Color3f original_f(ColorFromUNorm8(original.r), ColorFromUNorm8(original.g), ColorFromUNorm8(original.b));
        const Color3f dithered_f = Dither(original_f, noise_amount, bits);
        return Color3ub(ColorUNorm8(dithered_f.r), ColorUNorm8(dithered_f.g), ColorUNorm8(dithered_f.b));
    }

    void RandomDitherer::SetSeed(uint32_t seed)
    {
        generator.Seed(seed);
    }

    int PaletteDither(const Color3f &original, const ValueArray<Color3f> &palette,
                     uint32_t x, uint32_t y, float amplitude)
    {
        if(palette.IsEmpty())
            return -1;

        const float amp=ColorClamp01(amplitude);
        const int ix=static_cast<int>(x & 3u);
        const int iy=static_cast<int>(y & 3u);
        const float pr=(BayerDitherer::GetThreshold(ix, iy) * 2.0f - 1.0f) * amp;
        const float pg=(BayerDitherer::GetThreshold(ix + 1, iy + 2) * 2.0f - 1.0f) * amp;
        const float pb=(BayerDitherer::GetThreshold(ix + 2, iy + 1) * 2.0f - 1.0f) * amp;

        const Color3f dithered(
            ColorClamp01(original.r + pr),
            ColorClamp01(original.g + pg),
            ColorClamp01(original.b + pb)
        );
        return FindNearestPaletteColor(dithered, palette);
    }
} // namespace hgl
