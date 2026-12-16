#pragma once

#include<glm/glm.hpp>
#include<glm/gtc/quaternion.hpp>
#include<cmath>
#include<cstddef>

namespace hgl::math
{
    inline bool IsFiniteValue(const float value) noexcept
    {
        return std::isfinite(value);
    }

    inline bool IsFiniteValue(const glm::vec2 &value) noexcept
    {
        return IsFiniteValue(value.x) && IsFiniteValue(value.y);
    }

    inline bool IsFiniteValue(const glm::vec3 &value) noexcept
    {
        return IsFiniteValue(value.x) && IsFiniteValue(value.y) && IsFiniteValue(value.z);
    }

    inline bool IsFiniteValue(const glm::vec4 &value) noexcept
    {
        return IsFiniteValue(value.x) && IsFiniteValue(value.y)
            && IsFiniteValue(value.z) && IsFiniteValue(value.w);
    }

    inline bool IsFiniteValue(const glm::quat &value) noexcept
    {
        return IsFiniteValue(value.w) && IsFiniteValue(value.x)
            && IsFiniteValue(value.y) && IsFiniteValue(value.z);
    }

    inline bool IsFiniteValue(const glm::mat3 &value) noexcept
    {
        for (glm::length_t col = 0; col < 3; ++col)
            if (!IsFiniteValue(value[col]))
                return false;

        return true;
    }

    inline bool IsFiniteValue(const glm::mat4 &value) noexcept
    {
        for (glm::length_t col = 0; col < 4; ++col)
            if (!IsFiniteValue(value[col]))
                return false;

        return true;
    }

    inline bool AreFinite(const float *values, const size_t count) noexcept
    {
        if (!values)
            return count == 0;

        for (size_t i = 0; i < count; ++i)
            if (!IsFiniteValue(values[i]))
                return false;

        return true;
    }

    template<size_t N>
    inline bool IsFiniteArray(const float (&values)[N]) noexcept
    {
        return AreFinite(values, N);
    }
}//namespace hgl::math
