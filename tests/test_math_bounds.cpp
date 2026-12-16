#include<hgl/math/NumericValidity.h>
#include<hgl/math/geometry/Bounds3.h>
#include<hgl/log/Log.h>
#include<glm/gtc/quaternion.hpp>
#include<limits>

using namespace hgl::math;

static int g_failed = 0;

#define CHECK(BOUNDS_COND) \
    do { if (!(BOUNDS_COND)) { ++g_failed; GLogError(u8"bounds test failed: %s (line %d)", #BOUNDS_COND, __LINE__); } } while (0)

static bool Near(float a, float b, float eps = 1e-4f)
{
    return (a > b ? a - b : b - a) <= eps;
}

int main()
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    const float huge = std::numeric_limits<float>::max();

    CHECK(IsFiniteValue(0.0f) && IsFiniteValue(-huge) && IsFiniteValue(huge));
    CHECK(!IsFiniteValue(nan) && !IsFiniteValue(inf) && !IsFiniteValue(-inf));
    CHECK(IsFiniteValue(glm::vec3(1.0f, -2.0f, 3.0f)) && !IsFiniteValue(glm::vec3(1.0f, nan, 3.0f)));
    CHECK(IsFiniteValue(glm::vec4(1.0f, 2.0f, 3.0f, 4.0f)) && !IsFiniteValue(glm::vec4(1.0f, 2.0f, 3.0f, inf)));
    CHECK(IsFiniteValue(glm::quat(1.0f, 0.0f, 0.0f, 0.0f)) && !IsFiniteValue(glm::quat(1.0f, 0.0f, nan, 0.0f)));
    CHECK(IsFiniteValue(glm::mat3(1.0f)) && !IsFiniteValue(glm::mat3(nan)));
    CHECK(IsFiniteValue(glm::mat4(1.0f)) && !IsFiniteValue(glm::mat4(nan)));
    const float values[6] = { 0.0f, -1.0f, 2.0f, 3.0f, 4.0f, 5.0f };
    CHECK(IsFiniteArray(values) && AreFinite(values, 6) && AreFinite(nullptr, 0) && !AreFinite(nullptr, 1));
    float bad_values[6] = {};
    bad_values[4] = inf;
    CHECK(!IsFiniteArray(bad_values));

    Bounds3f bounds;
    CHECK(!MakeBounds3f(glm::vec3(2.0f, 0.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), bounds));
    CHECK(!bounds.IsValid() && !bounds.valid);
    CHECK(!MakeBounds3f(glm::vec3(nan), glm::vec3(1.0f), bounds) && !bounds.IsValid());
    CHECK(MakeBounds3f(glm::vec3(-1.0f, -2.0f, -3.0f), glm::vec3(4.0f, 5.0f, 6.0f), bounds));
    CHECK(bounds.IsValid() && bounds.ContainsPoint(glm::vec3(0.0f)) && !bounds.ContainsPoint(glm::vec3(5.0f, 0.0f, 0.0f)));
    CHECK(bounds.Contains(bounds) && bounds.Intersects(bounds));
    Bounds3f point;
    CHECK(MakeBounds3f(glm::vec3(0.0f), glm::vec3(0.0f), point) && point.IsValid() && bounds.Contains(point));

    const glm::mat3 rotate_y(0.0f, 0.0f, 1.0f,
                             0.0f, 1.0f, 0.0f,
                            -1.0f, 0.0f, 0.0f);
    const glm::vec3 local_min(-1.5f, -0.25f, -3.0f);
    const glm::vec3 local_max(2.0f, 1.75f, 0.5f);
    const glm::vec3 origin(10.0f, -4.0f, 7.0f);
    for (int sign = 0; sign < 2; ++sign)
    {
        glm::mat3 linear = rotate_y;
        linear[0] *= (sign ? -2.0f : 2.0f);
        linear[1] *= 3.0f;
        linear[2] *= 0.5f;
        Bounds3f world;
        CHECK(TransformAabb(local_min, local_max, origin, linear, world) && world.IsValid());
        CHECK(world.ContainsPoint(origin + linear * glm::vec3(local_min.x, local_min.y, local_min.z)));
        CHECK(world.ContainsPoint(origin + linear * glm::vec3(local_max.x, local_max.y, local_max.z)));
        const glm::vec3 c = local_min * 0.5f + local_max * 0.5f;
        const glm::vec3 h = local_max * 0.5f - local_min * 0.5f;
        const glm::vec3 wc = origin + linear * c;
        glm::vec3 wh(0.0f);
        for (glm::length_t col = 0; col < 3; ++col)
            wh += glm::abs(linear[col]) * h[col];
        CHECK(Near(world.min.x, wc.x - wh.x) && Near(world.max.x, wc.x + wh.x));
        CHECK(Near(world.min.y, wc.y - wh.y) && Near(world.max.y, wc.y + wh.y));
        CHECK(Near(world.min.z, wc.z - wh.z) && Near(world.max.z, wc.z + wh.z));
    }

    Bounds3f invalid;
    CHECK(!TransformAabb(local_min, local_max, glm::vec3(nan), rotate_y, invalid) && !invalid.IsValid());
    CHECK(!TransformAabb(local_min, local_max, origin, glm::mat3(nan), invalid) && !invalid.IsValid());
    CHECK(!TransformAabb(glm::vec3(-huge), glm::vec3(huge), glm::vec3(0.0f), glm::mat3(2.0f), invalid) && !invalid.IsValid());
    CHECK(!TransformAabb(glm::vec3(-huge), glm::vec3(-huge), glm::vec3(-huge), glm::mat3(2.0f), invalid) && !invalid.IsValid());

    GLogInfo(u8"test_math_bounds: %s", g_failed == 0 ? u8"passed" : u8"failed");
    return g_failed == 0 ? 0 : 1;
}
