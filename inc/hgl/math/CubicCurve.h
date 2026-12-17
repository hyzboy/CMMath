#pragma once

#include <hgl/math/VectorTypes.h>

namespace hgl::math
{
    /// Cubic Bezier position for four control points.
    Vector3f CubicBezier(const Vector3f &p0, const Vector3f &p1,
                         const Vector3f &p2, const Vector3f &p3, float t);
    /// Derivatives are with respect to the segment parameter t, without normalization.
    Vector3f CubicBezierDerivative(const Vector3f &p0, const Vector3f &p1,
                                   const Vector3f &p2, const Vector3f &p3, float t);
    Vector3f CubicHermite(const Vector3f &p0, const Vector3f &p1,
                          const Vector3f &t0, const Vector3f &t1, float t);
    Vector3f CubicHermiteDerivative(const Vector3f &p0, const Vector3f &p1,
                                    const Vector3f &t0, const Vector3f &t1, float t);
}
