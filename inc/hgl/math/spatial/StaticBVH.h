#pragma once

#include<hgl/math/geometry/Bounds3.h>
#include<hgl/type/ValueArray.h>
#include<climits>
#include<cstdint>

namespace hgl::math::spatial
{
    /// Immutable CPU hierarchy over caller-supplied bounds. It owns a compact
    /// copy of bounds and source IDs, never the source objects or their rows.
    /// Balanced median splits plus deterministic heap sorts bound recursion and
    /// comparison behaviour even when every centroid is identical.
    class StaticBVH
    {
    public:
        static constexpr uint32_t InvalidIndex = UINT32_MAX;

        struct Node
        {
            Bounds3f bounds;
            uint32_t left = InvalidIndex;
            uint32_t right = InvalidIndex;
            uint32_t first = 0;
            uint32_t count = 0;
            uint32_t subtree_count = 0;
            bool leaf = true;
        };

    private:
        ValueArray<Node> nodes_;
        ValueArray<uint32_t> indices_;
        ValueArray<Bounds3f> item_bounds_;
        uint32_t leaf_capacity_ = 4u;
        uint32_t tree_depth_ = 0u;
        bool built_ = false;

        static double Centroid(const Bounds3f &bounds, const int axis) noexcept
        {
            return static_cast<double>(bounds.min[axis])
                 + static_cast<double>(bounds.max[axis]);
        }

        static bool Precedes(const ValueArray<uint32_t> &indices,
                             const Bounds3f *bounds,
                             const uint32_t lhs_id,
                             const uint32_t rhs_id,
                             const int axis) noexcept
        {
            if (lhs_id == rhs_id)
                return false;

            const double lhs = Centroid(bounds[lhs_id], axis);
            const double rhs = Centroid(bounds[rhs_id], axis);
            if (lhs != rhs)
                return lhs < rhs;

            return lhs_id < rhs_id;
        }

        static void SiftDown(ValueArray<uint32_t> &indices,
                             const Bounds3f *bounds,
                             const int lo,
                             const int count,
                             int root,
                             const int axis) noexcept
        {
            for (;;)
            {
                const int left = root * 2 + 1;
                if (left >= count)
                    return;

                int best = left;
                const int right = left + 1;
                if (right < count
                 && Precedes(indices, bounds, indices[lo + right], indices[lo + left], axis))
                    best = right;

                if (!Precedes(indices, bounds, indices[lo + best], indices[lo + root], axis))
                    return;

                const uint32_t tmp = indices[lo + root];
                indices[lo + root] = indices[lo + best];
                indices[lo + best] = tmp;
                root = best;
            }
        }

        static void SortRange(ValueArray<uint32_t> &indices,
                              const Bounds3f *bounds,
                              const int lo,
                              const int hi,
                              const int axis) noexcept
        {
            const int count = hi - lo;
            if (count < 2)
                return;

            for (int root = count / 2 - 1; root >= 0; --root)
                SiftDown(indices, bounds, lo, count, root, axis);

            for (int end = count - 1; end > 0; --end)
            {
                const uint32_t tmp = indices[lo];
                indices[lo] = indices[lo + end];
                indices[lo + end] = tmp;
                SiftDown(indices, bounds, lo, end, 0, axis);
            }
        }

        uint32_t BuildNode(const int lo, const int hi, const int depth) noexcept
        {
            const int node_index = nodes_.Add(Node{});
            if (node_index < 0)
                return InvalidIndex;
            if (static_cast<uint32_t>(depth) > tree_depth_)
                tree_depth_ = static_cast<uint32_t>(depth);

            const uint32_t count = static_cast<uint32_t>(hi - lo);
            Bounds3f aggregate = item_bounds_[indices_[lo]];
            for (int i = lo + 1; i < hi; ++i)
            {
                const Bounds3f &bounds = item_bounds_[indices_[i]];
                if (bounds.min.x < aggregate.min.x) aggregate.min.x = bounds.min.x;
                if (bounds.min.y < aggregate.min.y) aggregate.min.y = bounds.min.y;
                if (bounds.min.z < aggregate.min.z) aggregate.min.z = bounds.min.z;
                if (bounds.max.x > aggregate.max.x) aggregate.max.x = bounds.max.x;
                if (bounds.max.y > aggregate.max.y) aggregate.max.y = bounds.max.y;
                if (bounds.max.z > aggregate.max.z) aggregate.max.z = bounds.max.z;
            }

            Node node;
            node.bounds = aggregate;
            node.leaf = true;
            node.first = static_cast<uint32_t>(lo);
            node.count = count;
            node.subtree_count = count;

            if (count <= leaf_capacity_)
            {
                nodes_[node_index] = node;
                return static_cast<uint32_t>(node_index);
            }

            double centroid_min[3];
            double centroid_max[3];
            for (int axis = 0; axis < 3; ++axis)
                centroid_min[axis] = centroid_max[axis] = Centroid(item_bounds_[indices_[lo]], axis);

            for (int i = lo + 1; i < hi; ++i)
            {
                const Bounds3f &bounds = item_bounds_[indices_[i]];
                for (int axis = 0; axis < 3; ++axis)
                {
                    const double value = Centroid(bounds, axis);
                    if (value < centroid_min[axis]) centroid_min[axis] = value;
                    if (value > centroid_max[axis]) centroid_max[axis] = value;
                }
            }

            const double spread_x = centroid_max[0] - centroid_min[0];
            const double spread_y = centroid_max[1] - centroid_min[1];
            const double spread_z = centroid_max[2] - centroid_min[2];
            const int axis = (spread_x >= spread_y && spread_x >= spread_z)
                           ? 0 : (spread_y >= spread_z ? 1 : 2);

            SortRange(indices_, item_bounds_.GetData(), lo, hi, axis);

            const int mid = lo + (hi - lo) / 2;
            const uint32_t left = BuildNode(lo, mid, depth + 1);
            if (left == InvalidIndex)
                return InvalidIndex;

            const uint32_t right = BuildNode(mid, hi, depth + 1);
            if (right == InvalidIndex)
                return InvalidIndex;

            node.leaf = false;
            node.left = left;
            node.right = right;
            node.first = 0;
            node.count = 0;
            nodes_[node_index] = node;
            return static_cast<uint32_t>(node_index);
        }

    public:
        void Clear() noexcept
        {
            nodes_.Clear();
            indices_.Clear();
            item_bounds_.Clear();
            leaf_capacity_ = 4u;
            tree_depth_ = 0u;
            built_ = false;
        }

        bool Build(const Bounds3f *bounds, const uint32_t count, const uint32_t leaf_capacity = 4u)
        {
            Clear();
            if (!bounds || count == 0u || leaf_capacity == 0u
             || count > (static_cast<uint32_t>(INT_MAX) + 1u) / 2u)
                return false;

            for (uint32_t i = 0u; i < count; ++i)
                if (!bounds[i].IsValid())
                    return false;

            leaf_capacity_ = leaf_capacity;
            for (uint32_t i = 0u; i < count; ++i)
            {
                if (item_bounds_.Add(bounds[i]) < 0 || indices_.Add(i) < 0)
                {
                    Clear();
                    return false;
                }
            }

            if (BuildNode(0, static_cast<int>(count), 0) != 0u)
            {
                Clear();
                return false;
            }

            built_ = true;
            return true;
        }

        bool IsBuilt() const noexcept { return built_; }
        uint32_t GetItemCount() const noexcept { return static_cast<uint32_t>(indices_.GetCount()); }
        uint32_t GetTreeDepth() const noexcept { return tree_depth_; }
        const ValueArray<Node> &GetNodes() const noexcept { return nodes_; }
        const ValueArray<uint32_t> &GetIndices() const noexcept { return indices_; }
        const ValueArray<Bounds3f> &GetItemBounds() const noexcept { return item_bounds_; }

        /// Broad-phase AABB overlap query. Returns false only on an invalid
        /// region/scratch failure; a valid empty result returns true.
        bool QueryIntersects(const Bounds3f &region,
                             ValueArray<uint32_t> &out_ids,
                             uint32_t *out_visited_nodes = nullptr) const noexcept
        {
            out_ids.Clear();
            if (out_visited_nodes)
                *out_visited_nodes = 0u;
            if (!built_ || !region.IsValid())
                return false;

            ValueArray<uint32_t> stack;
            if (stack.Add(0u) < 0)
                return false;

            for (;;)
            {
                const int last = stack.GetCount() - 1;
                if (last < 0)
                    break;

                const uint32_t node_index = stack[last];
                stack.Delete(last);
                if (node_index >= static_cast<uint32_t>(nodes_.GetCount()))
                {
                    out_ids.Clear();
                    return false;
                }

                if (out_visited_nodes)
                    ++*out_visited_nodes;

                const Node &node = nodes_[node_index];
                if (!node.bounds.Intersects(region))
                    continue;

                if (node.leaf)
                {
                    for (uint32_t i = 0u; i < node.count; ++i)
                    {
                        const uint32_t source_id = indices_[node.first + i];
                        if (item_bounds_[source_id].Intersects(region) && out_ids.Add(source_id) < 0)
                        {
                            out_ids.Clear();
                            return false;
                        }
                    }
                    continue;
                }

                if (!node.right || node.left >= static_cast<uint32_t>(nodes_.GetCount())
                 || node.right >= static_cast<uint32_t>(nodes_.GetCount())
                 || stack.Add(node.left) < 0 || stack.Add(node.right) < 0)
                {
                    out_ids.Clear();
                    return false;
                }
            }

            return true;
        }
    };
}//namespace hgl::math::spatial
