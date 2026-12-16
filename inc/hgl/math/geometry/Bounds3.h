#pragma once

#include<hgl/math/NumericValidity.h>
#include<glm/glm.hpp>

namespace hgl::math
{
    /// Lightweight finite axis-aligned bounds. Unlike AABB it stores no planes,
    /// centers or face caches, so it is suitable for compact spatial nodes.
    struct Bounds3f
    {
        glm::vec3 min{0.0f};
        glm::vec3 max{0.0f};
        bool valid = false;

        bool IsValid() const noexcept
        {
            return valid && IsFiniteValue(min) && IsFiniteValue(max)
                && min.x <= max.x && min.y <= max.y && min.z <= max.z;
        }

        bool ContainsPoint(const glm::vec3 &point) const noexcept
        {
            return IsValid() && IsFiniteValue(point)
                && point.x >= min.x && point.x <= max.x
                && point.y >= min.y && point.y <= max.y
                && point.z >= min.z && point.z <= max.z;
        }

        bool Contains(const Bounds3f &other) const noexcept
        {
            return IsValid() && other.IsValid()
                && other.min.x >= min.x && other.max.x <= max.x
                && other.min.y >= min.y && other.max.y <= max.y
                && other.min.z >= min.z && other.max.z <= max.z;
        }

        bool Intersects(const Bounds3f &other) const noexcept
        {
            return IsValid() && other.IsValid()
                && other.min.x <= max.x && other.max.x >= min.x
                && other.min.y <= max.y && other.max.y >= min.y
                && other.min.z <= max.z && other.max.z >= min.z;
        }
    };

    inline bool MakeBounds3f(const glm::vec3 &min, const glm::vec3 &max, Bounds3f &out) noexcept
    {
        out = Bounds3f{};
        if (!IsFiniteValue(min) || !IsFiniteValue(max)
         || !(min.x <= max.x) || !(min.y <= max.y) || !(min.z <= max.z))
            return false;

        out.min = min;
        out.max = max;
        out.valid = true;
        return true;
    }

    /// Conservative bounds of an affine transform of a local AABB. Any
    /// non-finite input or overflow yields invalid bounds, never partial output.
    inline bool TransformAabb(const glm::vec3 &local_min,
                              const glm::vec3 &local_max,
                              const glm::vec3 &origin,
                              const glm::mat3 &linear,
                              Bounds3f &out) noexcept
    {
        out = Bounds3f{};
        Bounds3f local;
        if (!MakeBounds3f(local_min, local_max, local)
         || !IsFiniteValue(origin) || !IsFiniteValue(linear))
            return false;

        const glm::vec3 local_center = local_min * 0.5f + local_max * 0.5f;
        const glm::vec3 local_half = local_max * 0.5f - local_min * 0.5f;
        glm::vec3 half(0.0f);
        for (glm::length_t col = 0; col < 3; ++col)
            half += glm::abs(linear[col]) * local_half[col];
        const glm::vec3 center = origin + linear * local_center;
        return MakeBounds3f(center - half, center + half, out);
    }
}//namespace hgl::math
