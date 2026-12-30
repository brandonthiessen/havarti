#include <havarti/ring_buffer.h>

#include <gtest/gtest.h>

namespace havarti {

constexpr size_t capacity = 4;
constexpr size_t usable_capacity = capacity - 1;

TEST(RingBufferTest, StartsEmpty)
{
    SpscRingBuffer<int, capacity> buffer;

    EXPECT_EQ(buffer.try_peek(), nullptr);
}

TEST(RingBufferTest, ClaimsAndPublishesItem)
{
    SpscRingBuffer<int, capacity> buffer;

    int* slot = buffer.try_claim();
    ASSERT_NE(slot, nullptr);

    *slot = 42;
    buffer.commit();

    const int* item = buffer.try_peek();
    ASSERT_NE(item, nullptr);
    EXPECT_EQ(*item, 42);
}

TEST(RingBufferTest, MaintainsFifoOrder)
{
    SpscRingBuffer<int, capacity> buffer;

    for (int i = 0; i < usable_capacity; ++i) {
        int* slot = buffer.try_claim();
        ASSERT_NE(slot, nullptr);

        *slot = i;
        buffer.commit();
    }

    for (int i = 0; i < usable_capacity; ++i) {
        const int* item = buffer.try_peek();
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(*item, i);

        buffer.pop();
    }

    EXPECT_EQ(buffer.try_peek(), nullptr);
}

TEST(RingBufferTest, ReportsFullWhenCapacityReached)
{
    SpscRingBuffer<int, capacity> buffer;

    for (int i = 0; i < usable_capacity; ++i) {
        int* slot = buffer.try_claim();
        ASSERT_NE(slot, nullptr);

        *slot = i;
        buffer.commit();
    }

    EXPECT_EQ(buffer.try_claim(), nullptr);
}

TEST(RingBufferTest, PopMakesCapacityAvailable)
{
    SpscRingBuffer<int, capacity> buffer;

    for (int i = 0; i < usable_capacity; ++i) {
        int* slot = buffer.try_claim();
        ASSERT_NE(slot, nullptr);

        *slot = i;
        buffer.commit();
    }

    ASSERT_EQ(buffer.try_claim(), nullptr);

    buffer.pop();

    int* slot = buffer.try_claim();
    ASSERT_NE(slot, nullptr);

    *slot = 42;
    buffer.commit();

    // Remaining elements must retain FIFO order.
    for (int i = 1; i < usable_capacity; ++i) {
        const int* item = buffer.try_peek();
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(*item, i);
        buffer.pop();
    }

    const int* item = buffer.try_peek();
    ASSERT_NE(item, nullptr);
    EXPECT_EQ(*item, 42);
}

TEST(RingBufferTest, PeekDoesNotConsumeItem)
{
    SpscRingBuffer<int, capacity> buffer;

    int* slot = buffer.try_claim();
    ASSERT_NE(slot, nullptr);

    *slot = 42;
    buffer.commit();

    for (int i = 0; i < 3; ++i) {
        const int* item = buffer.try_peek();
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(*item, 42);
    }

    buffer.pop();

    EXPECT_EQ(buffer.try_peek(), nullptr);
}

TEST(RingBufferTest, HandlesWraparound)
{
    SpscRingBuffer<int, capacity> buffer;

    for (int i = 0; i < 100; ++i) {
        int* slot = buffer.try_claim();
        ASSERT_NE(slot, nullptr);

        *slot = i;
        buffer.commit();

        const int* item = buffer.try_peek();
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(*item, i);

        buffer.pop();
    }

    EXPECT_EQ(buffer.try_peek(), nullptr);
}

TEST(RingBufferTest, CapacityOneCannotStoreElements)
{
    SpscRingBuffer<int, 1> buffer;

    EXPECT_EQ(buffer.try_peek(), nullptr);
    EXPECT_EQ(buffer.try_claim(), nullptr);
}

}  // namespace havarti
