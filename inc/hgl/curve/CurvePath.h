#pragma once

#include <hgl/curve/CurveTypes.h>

namespace hgl::curve
{
    struct CurveBakeOptions
    {
        float tolerance = 0.01f;
        uint32_t max_segments = 4096u;
        uint32_t max_depth = 20u;
    };

    struct CurveBakedSample
    {
        float parameter = 0.0f;
        float distance = 0.0f;
        math::Vector3f position{0.0f, 0.0f, 0.0f};
        math::Vector3f tangent{0.0f, 0.0f, 0.0f};
        bool has_tangent = false;
        bool break_before = false;
    };

    struct CurvePath
    {
        CurveArray<CurveBakedSample> samples;
        float total_length = 0.0f;
        bool closed = false;
        bool has_breaks = false;
    };

    CurveStatus BakeCurvePath(const CurveData &curve,
                              const CurveBakeOptions &options,
                              CurvePath &out);

    struct CurvePathQuery
    {
        float distance = 0.0f;
        float parameter = 0.0f;
        math::Vector3f position{0.0f, 0.0f, 0.0f};
        math::Vector3f tangent{0.0f, 0.0f, 0.0f};
        bool has_tangent = false;
    };

    /// 按弧长距离查询；wrap_closed=true 时闭合曲线按总长回绕。
    CurveStatus EvaluateCurveAtDistance(const CurveData &curve,
                                        const CurvePath &path,
                                        const float distance,
                                        const bool wrap_closed,
                                        CurvePathQuery &out);

    struct CurveNearestResult
    {
        float distance = 0.0f;
        float parameter = 0.0f;
        float path_distance = 0.0f;
        math::Vector3f position{0.0f, 0.0f, 0.0f};
    };

    CurveStatus FindNearestOnCurve(const CurveData &curve,
                                   const CurvePath &path,
                                   const math::Vector3f &point,
                                   CurveNearestResult &out);

    struct CurveFrame
    {
        float distance = 0.0f;
        float parameter = 0.0f;
        math::Vector3f position{0.0f, 0.0f, 0.0f};
        math::Vector3f tangent{0.0f, 0.0f, 1.0f};
        math::Vector3f normal{1.0f, 0.0f, 0.0f};
        math::Vector3f binormal{0.0f, 1.0f, 0.0f};
        float roll_rad = 0.0f;
        math::Vector3f scale{1.0f, 1.0f, 1.0f};
        float width = 1.0f;
    };

    struct CurveFrameOptions
    {
        math::Vector3f initial_up{0.0f, 0.0f, 1.0f};
        bool correct_closed_twist = true;
    };

    CurveStatus SampleCurveFrames(const CurveData &curve,
                                  const CurvePath &path,
                                  const uint32_t sample_count,
                                  const bool include_end,
                                  const CurveFrameOptions &options,
                                  CurveArray<CurveFrame> &out);

    CurveStatus SampleCurveFramesBySpacing(const CurveData &curve,
                                           const CurvePath &path,
                                           const float spacing,
                                           const CurveFrameOptions &options,
                                           CurveArray<CurveFrame> &out);

    struct CurveMotionKey
    {
        float time = 0.0f;
        float normalized_distance = 0.0f;
    };

    /// 按调用方的 时间->归一化弧长 分段线性映射采样轨迹。
    CurveStatus SampleCurveTrajectory(const CurveData &curve,
                                      const CurvePath &path,
                                      const CurveMotionKey *keys,
                                      const uint32_t key_count,
                                      const float time,
                                      const bool wrap_closed,
                                      CurvePathQuery &out);

    struct SplineMeshSection
    {
        float start_distance = 0.0f;
        float end_distance = 0.0f;
        math::Vector3f start_position{0.0f, 0.0f, 0.0f};
        math::Vector3f end_position{0.0f, 0.0f, 0.0f};
        math::Vector3f start_tangent{0.0f, 0.0f, 1.0f};
        math::Vector3f end_tangent{0.0f, 0.0f, 1.0f};
        math::Vector3f start_normal{1.0f, 0.0f, 0.0f};
        math::Vector3f start_binormal{0.0f, 1.0f, 0.0f};
        math::Vector3f end_normal{1.0f, 0.0f, 0.0f};
        math::Vector3f end_binormal{0.0f, 1.0f, 0.0f};
        math::Vector3f start_scale{1.0f, 1.0f, 1.0f};
        math::Vector3f end_scale{1.0f, 1.0f, 1.0f};
        float start_roll_rad = 0.0f;
        float end_roll_rad = 0.0f;
        /// 横向宽度缩放：默认 1.0；道路 Ribbon2D 绑定 CurveNodeAttributes.width。
        float start_width = 1.0f;
        float end_width = 1.0f;
    };

    CurveStatus BuildSplineMeshSections(const CurveData &curve,
                                        const CurvePath &path,
                                        const uint32_t section_count,
                                        const CurveFrameOptions &options,
                                        CurveArray<SplineMeshSection> &out);

    /**
     * 将 XY 平面 2D 曲线烘焙为道路带状网格使用的分段帧。
     *
     * 约定：局部 +Y 沿中心线前进，+X 为横向（曲线 normal），+Z 为朝上（曲线 binormal）。
     * 帧朝向由起始切线与 up 决定；节点 width 属性写入 section 的 start_width/end_width。
     */
    CurveStatus BuildSplineRibbon2DSections(const CurveData &curve,
                                            const CurvePath &path,
                                            const uint32_t section_count,
                                            const math::Vector3f &up,
                                            CurveArray<SplineMeshSection> &out);

    /// 源网格局部空间中沿曲线拉伸的主轴。
    enum class SplineForwardAxis : uint8_t
    {
        X = 0,
        Y,
        Z
    };

    /// 实时 SplineMesh 变形参数：源网格主轴坐标映射到曲线弧长区间 [range_start, range_end]。
    struct SplineDeformParams
    {
        SplineForwardAxis forward_axis = SplineForwardAxis::Y;
        float local_axis_min = -0.5f;
        float local_axis_max = 0.5f;
        float range_start = 0.0f;
        float range_end = 1.0f;
    };

    struct SplineLinearFrame
    {
        math::Vector3f position{0.0f, 0.0f, 0.0f};
        math::Vector3f tangent{0.0f, 0.0f, 1.0f};
        math::Vector3f normal{1.0f, 0.0f, 0.0f};
        math::Vector3f binormal{0.0f, 1.0f, 0.0f};
        math::Vector3f scale{1.0f, 1.0f, 1.0f};
        float width = 1.0f;
    };

    struct SplineDeformedVertex
    {
        math::Vector3f position{0.0f, 0.0f, 0.0f};
        math::Vector3f tangent{0.0f, 0.0f, 1.0f};
        math::Vector3f normal{1.0f, 0.0f, 0.0f};
        math::Vector3f binormal{0.0f, 1.0f, 0.0f};
        math::Vector3f scale{1.0f, 1.0f, 1.0f};
    };

    /// 按局部主轴坐标在分段帧表中线性插值并正交归一化框架；供 GPU 变形与物理代理共用参考。
    CurveStatus SampleSplineMeshFrame(const CurveArray<SplineMeshSection> &sections,
                                      const SplineDeformParams &params,
                                      float local_axis,
                                      SplineLinearFrame &out);

    CurveStatus EvaluateSplineMeshVertex(const CurveArray<SplineMeshSection> &sections,
                                         const SplineDeformParams &params,
                                         const math::Vector3f &local_position,
                                         const math::Vector3f &local_normal,
                                         SplineDeformedVertex &out);

    CurveStatus TransformSplineMeshPoint(const CurveArray<SplineMeshSection> &sections,
                                         const SplineDeformParams &params,
                                         const math::Vector3f &local_position,
                                         math::Vector3f &out_position);

    CurveStatus TransformSplineMeshNormal(const CurveArray<SplineMeshSection> &sections,
                                          const SplineDeformParams &params,
                                          const math::Vector3f &local_position,
                                          const math::Vector3f &local_normal,
                                          math::Vector3f &out_normal);

    /// 世界空间查询封装：对曲线局部结果应用世界矩阵并重新归一化切线/框架轴向。
    struct CurveWorldSample
    {
        math::Vector3f position{0.0f, 0.0f, 0.0f};
        math::Vector3f tangent{0.0f, 0.0f, 1.0f};
        math::Vector3f normal{1.0f, 0.0f, 0.0f};
        math::Vector3f binormal{0.0f, 1.0f, 0.0f};
        float roll_rad = 0.0f;
        math::Vector3f scale{1.0f, 1.0f, 1.0f};
    };

    CurveStatus TransformCurveFrameToWorld(const math::Matrix4f &world,
                                           const CurveFrame &local,
                                           CurveWorldSample &out);

    CurveStatus TransformCurvePositionToWorld(const math::Matrix4f &world,
                                              const math::Vector3f &local_position,
                                              math::Vector3f &out_position);
    CurveStatus TransformCurvePointToWorld(const math::Matrix4f &world,
                                           const math::Vector3f &local_position,
                                           math::Vector3f &out_position);
    CurveStatus TransformCurveDirectionToWorld(const math::Matrix4f &world,
                                               const math::Vector3f &local_direction,
                                               math::Vector3f &out_direction);
}//namespace hgl::curve
