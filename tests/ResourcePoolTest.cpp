#include "stdafx.h"

#include "utils/ResourcePool.h"

using namespace Synesthesia3D;

// A handle is a value of 4 bytes, and does not turn into another type by accident
static_assert(sizeof(Handle<Texture>) == 4);
static_assert(std::is_trivially_copyable_v<Handle<Texture>>);
static_assert(std::is_convertible_v<NullHandleType, Handle<Texture>>);
static_assert(!std::is_convertible_v<Handle<Texture>, Handle<Model>>);
static_assert(!std::is_convertible_v<Handle<Texture>, unsigned int>);
static_assert(!std::is_convertible_v<unsigned int, Handle<Texture>>);

namespace
{
    struct Thing
    {
        int n;
    };

    unsigned int GetSlot(const Handle<Thing> handle) { return handle.nValue & 0xFFFF; }
}

TEST(ResourcePoolTest, FindsResourcesByHandle)
{
    Thing a { 1 }, b { 2 };
    ResourcePool<Thing> pool;
    const Handle<Thing> handleA = pool.Add(&a);
    const Handle<Thing> handleB = pool.Add(&b);

    EXPECT_NE(handleA, handleB);
    EXPECT_EQ(pool.Get(handleA), &a);
    EXPECT_EQ(pool.Get(handleB), &b);
    EXPECT_EQ(pool.GetCount(), 2u);
    EXPECT_EQ(pool.Find([](const Thing& thing) { return thing.n == 2; }), handleB);
    EXPECT_FALSE(pool.Find([](const Thing& thing) { return thing.n == 3; }));
}

TEST(ResourcePoolTest, EmptyHandleHasNoResource)
{
    ResourcePool<Thing> pool;
    EXPECT_EQ(pool.Get(NullHandle), nullptr);
    EXPECT_EQ(pool.Remove(NullHandle), nullptr);
}

TEST(ResourcePoolTest, OldHandleDoesNotFindNewResourceInSameSlot)
{
    Thing a { 1 }, b { 2 };
    ResourcePool<Thing> pool;
    const Handle<Thing> old = pool.Add(&a);
    EXPECT_EQ(pool.Remove(old), &a);
    const Handle<Thing> current = pool.Add(&b);

    EXPECT_EQ(GetSlot(current), GetSlot(old));
    EXPECT_NE(current, old);
    EXPECT_EQ(pool.Get(old), nullptr);
    EXPECT_EQ(pool.Remove(old), nullptr);
    EXPECT_EQ(pool.Get(current), &b);
}

TEST(ResourcePoolTest, RemoveAllMakesHandlesStale)
{
    Thing a { 1 }, b { 2 };
    ResourcePool<Thing> pool;
    const Handle<Thing> handleA = pool.Add(&a);
    const Handle<Thing> handleB = pool.Add(&b);

    EXPECT_EQ(pool.RemoveAll(), (std::vector<Thing*> { &a, &b }));
    EXPECT_EQ(pool.GetCount(), 0u);
    pool.Add(&a);
    pool.Add(&b);
    EXPECT_EQ(pool.Get(handleA), nullptr);
    EXPECT_EQ(pool.Get(handleB), nullptr);
}

TEST(ResourcePoolTest, SlotIsRetiredBeforeHandlesRepeat)
{
    Thing a { 1 };
    ResourcePool<Thing> pool;
    std::vector<bool> used(1 << 16);
    for (unsigned int i = 0; i < 0xFFFF; i++)
    {
        const Handle<Thing> handle = pool.Add(&a);
        ASSERT_TRUE(handle);
        ASSERT_EQ(GetSlot(handle), 0u);
        ASSERT_FALSE(used[handle.nValue >> 16]);
        used[handle.nValue >> 16] = true;
        pool.Remove(handle);
    }

    EXPECT_EQ(GetSlot(pool.Add(&a)), 1u);
}

TEST(ResourcePoolTest, HasRoomFor65536Resources)
{
    Thing a { 1 };
    ResourcePool<Thing> pool;
    for (unsigned int i = 0; i < 0x10000; i++)
        ASSERT_TRUE(pool.Add(&a));
    EXPECT_DEBUG_DEATH(EXPECT_FALSE(pool.Add(&a)), "slot < MaxSlots");
}
