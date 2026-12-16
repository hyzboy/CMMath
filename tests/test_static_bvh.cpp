#include<hgl/math/spatial/StaticBVH.h>
#include<hgl/log/Log.h>
#include<limits>

using namespace hgl;
using namespace hgl::math;
using namespace hgl::math::spatial;

static int g_failed = 0;

#define CHECK(BVH_COND) \
    do { if (!(BVH_COND)) { ++g_failed; GLogError(u8"static bvh test failed: %s (line %d)", #BVH_COND, __LINE__); } } while (0)

static Bounds3f Box(float x, float y, float z, float r, float duplicate_shift = 0.0f)
{
    Bounds3f b;
    MakeBounds3f(glm::vec3(duplicate_shift + x - r, y - r, z - r),
                 glm::vec3(duplicate_shift + x + r, y + r, z + r), b);
    return b;
}

static bool CheckTree(const StaticBVH &tree, const uint32_t expected_count, const uint32_t leaf_capacity)
{
    const auto &nodes = tree.GetNodes();
    const auto &indices = tree.GetIndices();
    const auto &bounds = tree.GetItemBounds();

    if (nodes.GetCount() == 0 || nodes.GetCount() > static_cast<int>(expected_count * 2u - 1u))
        return false;
    if (indices.GetCount() != static_cast<int>(expected_count) || bounds.GetCount() != static_cast<int>(expected_count))
        return false;

    ValueArray<uint8_t> seen;
    for (uint32_t i = 0u; i < expected_count; ++i)
        seen.Add(0u);

    for (int i = 0; i < indices.GetCount(); ++i)
    {
        const uint32_t id = indices[i];
        if (id >= expected_count || seen[id] != 0u)
            return false;
        seen[id] = 1u;
    }

    if (nodes[0].subtree_count != expected_count || !nodes[0].bounds.IsValid())
        return false;

    for (int i = 0; i < nodes.GetCount(); ++i)
    {
        const StaticBVH::Node &node = nodes[i];
        if (!node.bounds.IsValid() || node.subtree_count == 0u)
            return false;

        if (node.leaf)
        {
            if (node.count == 0u || node.count > leaf_capacity
             || node.first + node.count > static_cast<uint32_t>(indices.GetCount())
             || node.count != node.subtree_count)
                return false;

            for (uint32_t k = 0u; k < node.count; ++k)
            {
                const uint32_t id = indices[node.first + k];
                if (id >= expected_count || !node.bounds.Contains(bounds[id]))
                    return false;
            }
            continue;
        }

        if (node.left == node.right || node.left == StaticBVH::InvalidIndex
         || node.right == StaticBVH::InvalidIndex
         || node.left >= static_cast<uint32_t>(nodes.GetCount())
         || node.right >= static_cast<uint32_t>(nodes.GetCount())
         || static_cast<int>(node.left) <= i || static_cast<int>(node.right) <= i)
            return false;

        const StaticBVH::Node &left = nodes[node.left];
        const StaticBVH::Node &right = nodes[node.right];
        if (!node.bounds.Contains(left.bounds) || !node.bounds.Contains(right.bounds)
         || left.subtree_count + right.subtree_count != node.subtree_count)
            return false;
    }

    return tree.GetTreeDepth() <= 32u;
}

static void CheckQuery(const StaticBVH &tree, const Bounds3f &region)
{
    ValueArray<uint32_t> actual;
    uint32_t visited = 0u;
    CHECK(tree.QueryIntersects(region, actual, &visited));
    CHECK(visited >= 1u);

    const auto &bounds = tree.GetItemBounds();
    ValueArray<uint8_t> expected;
    for (int i = 0; i < bounds.GetCount(); ++i)
        expected.Add(bounds[i].Intersects(region) ? 1u : 0u);
    ValueArray<uint8_t> found;
    for (int i = 0; i < expected.GetCount(); ++i)
        found.Add(0u);

    for (int i = 0; i < actual.GetCount(); ++i)
    {
        const uint32_t id = actual[i];
        CHECK(id < static_cast<uint32_t>(expected.GetCount()));
        if (id >= static_cast<uint32_t>(expected.GetCount()) || found[id] != 0u)
            return;
        found[id] = 1u;
        CHECK(expected[id] == 1u);
    }

    for (int i = 0; i < expected.GetCount(); ++i)
        CHECK(found[i] == expected[i]);
}

int main()
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    StaticBVH tree;
    Bounds3f valid = Box(0.0f, 0.0f, 0.0f, 1.0f);

    CHECK(!tree.IsBuilt());
    CHECK(!tree.Build(nullptr, 1u));
    CHECK(!tree.Build(&valid, 0u));
    CHECK(!tree.Build(&valid, 1u, 0u));
    Bounds3f invalid = valid;
    invalid.min.x = 2.0f;
    invalid.max.x = 1.0f;
    CHECK(!tree.Build(&invalid, 1u) && !tree.IsBuilt() && tree.GetNodes().GetCount() == 0);
    invalid = valid;
    invalid.max.z = nan;
    CHECK(!tree.Build(&invalid, 1u) && !tree.IsBuilt());

    ValueArray<Bounds3f> items;
    for (uint32_t i = 0u; i < 1024u; ++i)
        items.Add(Box(static_cast<float>(i) * 0.75f,
                      static_cast<float>((i * 37u) % 101u) - 50.0f,
                      static_cast<float>((i * 13u) % 71u) - 35.0f,
                      0.25f + static_cast<float>(i % 5u) * 0.1f));
    CHECK(tree.Build(items.GetData(), static_cast<uint32_t>(items.GetCount()), 4u));
    CHECK(tree.IsBuilt() && tree.GetItemCount() == 1024u && CheckTree(tree, 1024u, 4u));
    Bounds3f region = Box(2.0f, -3.0f, 1.0f, 6.0f);
    CheckQuery(tree, region);
    CheckQuery(tree, Box(100000.0f, 100000.0f, 100000.0f, 1.0f));
    ValueArray<uint32_t> rejected;
    CHECK(!tree.QueryIntersects(invalid, rejected) && rejected.GetCount() == 0);

    ValueArray<uint32_t> first_indices = tree.GetIndices();
    Bounds3f first_root = tree.GetNodes()[0].bounds;
    CHECK(tree.Build(items.GetData(), static_cast<uint32_t>(items.GetCount()), 4u));
    CHECK(tree.GetIndices().GetCount() == first_indices.GetCount());
    for (int i = 0; i < first_indices.GetCount(); ++i)
        CHECK(tree.GetIndices()[i] == first_indices[i]);
    CHECK(tree.GetNodes()[0].bounds.min == first_root.min && tree.GetNodes()[0].bounds.max == first_root.max);

    // Degenerate bound where fallback after a previous build must leave no stale tree.
    CHECK(!tree.Build(&invalid, 1u) && !tree.IsBuilt() && tree.GetNodes().GetCount() == 0
          && tree.GetIndices().GetCount() == 0 && tree.GetItemBounds().GetCount() == 0);

    ValueArray<Bounds3f> identical;
    for (uint32_t i = 0u; i < 100000u; ++i)
        identical.Add(Box(42.0f, -17.0f, 9.0f, 1.5f));
    CHECK(tree.Build(identical.GetData(), static_cast<uint32_t>(identical.GetCount()), 4u));
    CHECK(tree.GetTreeDepth() <= 17u);
    CHECK(tree.GetNodes().GetCount() == 65535);
    CHECK(CheckTree(tree, 100000u, 4u));
    CheckQuery(tree, Box(42.0f, -17.0f, 9.0f, 0.1f));

    ValueArray<Bounds3f> sorted;
    for (uint32_t i = 0u; i < 4096u; ++i)
        sorted.Add(Box(static_cast<float>(i), 0.0f, 0.0f, 0.5f));
    CHECK(tree.Build(sorted.GetData(), static_cast<uint32_t>(sorted.GetCount()), 1u));
    CHECK(CheckTree(tree, 4096u, 1u));
    CheckQuery(tree, Box(2000.0f, 0.0f, 0.0f, 12.0f));

    ValueArray<Bounds3f> zero_extent;
    for (uint32_t i = 0u; i < 513u; ++i)
        zero_extent.Add(Box(static_cast<float>(i) * 3.0f, 1.0f, -2.0f, 0.0f));
    CHECK(tree.Build(zero_extent.GetData(), static_cast<uint32_t>(zero_extent.GetCount()), 3u));
    CHECK(CheckTree(tree, 513u, 3u));
    CheckQuery(tree, Box(300.0f, 1.0f, -2.0f, 0.0f));

    tree.Clear();
    CHECK(!tree.IsBuilt() && tree.GetNodes().GetCount() == 0 && tree.GetIndices().GetCount() == 0
          && tree.GetItemBounds().GetCount() == 0 && tree.GetItemCount() == 0);

    GLogInfo(u8"test_static_bvh: %s", g_failed == 0 ? u8"passed" : u8"failed");
    return g_failed == 0 ? 0 : 1;
}
