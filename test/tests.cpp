#include <gtest/gtest.h>
#include <memory_resource>
#include "../include/Stack.h"
#include "../include/Square.h"
#include "../include/MemoryResource.h"

// ---------- Helper for counting allocations ----------
class CountingCustomMemoryResource : public CustomMemoryResource {
public:
    size_t allocCount = 0;
    size_t deallocCount = 0;

    void* do_allocate(size_t bytes, size_t alignment) override {
        ++allocCount;
        return CustomMemoryResource::do_allocate(bytes, alignment);
    }

    void do_deallocate(void* ptr, size_t bytes, size_t alignment) override {
        ++deallocCount;
        CustomMemoryResource::do_deallocate(ptr, bytes, alignment);
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};

// ---------- TESTS ----------

// Stack<int> basic operations
TEST(StackIntTest, PushPopTop) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);

    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.getSize(), 0u);

    s.push(42);
    s.push(100);
    EXPECT_FALSE(s.empty());
    EXPECT_EQ(s.getSize(), 2u);
    EXPECT_EQ(s.top(), 100);
    
    s.pop();
    EXPECT_EQ(s.top(), 42);
    s.pop();
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.getSize(), 0u);
}

// Stack<Square<int>> basic operations
TEST(StackSquareTest, PushPopTop) {
    CountingCustomMemoryResource mem;
    Stack<Square<int>> s(&mem);

    Square<int> sq1({0,0},{1,0},{1,1},{0,1});
    Square<int> sq2({10,10},{11,10},{11,11},{10,11});

    s.push(sq1);
    s.push(sq2);

    EXPECT_EQ(s.getSize(), 2u);
    EXPECT_EQ(s.top().a.first, 10);
    EXPECT_EQ(s.top().b.second, 10);

    s.pop();
    EXPECT_EQ(s.top().a.first, 0);
    s.pop();
    EXPECT_TRUE(s.empty());
}

// Stack iterator test
TEST(StackIteratorTest, ForwardIteration) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);

    for (int i = 1; i <= 5; ++i)
        s.push(i);

    int expected = 5;
    for (int v : s) {
        EXPECT_EQ(v, expected--);
    }
}

// CustomMemoryResource allocation/deallocation counting
TEST(StackMemoryTest, AllocationDeallocation) {
    CountingCustomMemoryResource mem;
    {
        Stack<int> s(&mem);
        for (int i = 0; i < 10; ++i)
            s.push(i);
        EXPECT_EQ(mem.allocCount, 10u);
        EXPECT_EQ(mem.deallocCount, 0u);
    }
    // After destructor, all nodes should be deallocated
    EXPECT_EQ(mem.deallocCount, 10u);
}

// Stack clear function
TEST(StackIntTest, ClearFunction) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);
    for (int i = 0; i < 3; ++i)
        s.push(i);
    EXPECT_EQ(s.getSize(), 3u);

    s.clear();
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.getSize(), 0u);
    EXPECT_EQ(mem.deallocCount, 3u);
}

// Pop on empty stack should do nothing
TEST(StackIntTest, PopOnEmptyDoesNothing) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.getSize(), 0u);

    EXPECT_NO_THROW(s.pop());
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.getSize(), 0u);
}

// Top after multiple push/pop
TEST(StackIntTest, TopAfterOperations) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);
    s.push(1);
    s.push(2);
    s.push(3);

    EXPECT_EQ(s.top(), 3);
    s.pop();
    EXPECT_EQ(s.top(), 2);
    s.pop();
    EXPECT_EQ(s.top(), 1);
}

// Iterator on empty stack should be equal to end()
TEST(StackIteratorTest, EmptyStackIteration) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);

    auto it = s.begin();
    auto end = s.end();
    EXPECT_EQ(it, end);
}

// Memory reuse test
TEST(StackMemoryTest, ReuseBlocks) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);

    s.push(10);
    s.push(20);
    s.push(30);
    EXPECT_EQ(mem.allocCount, 3u);

    s.clear();
    EXPECT_EQ(mem.deallocCount, 3u);

    // Re-push: should reuse previously freed blocks
    s.push(40);
    s.push(50);
    EXPECT_EQ(mem.allocCount, 5u);  // 2 new allocations after reuse
    EXPECT_EQ(mem.deallocCount, 3u);
}

// Iterator works with Stack<Square<int>>
TEST(StackSquareTest, IteratorWorks) {
    CountingCustomMemoryResource mem;
    Stack<Square<int>> s(&mem);

    Square<int> sq1({0,0},{1,0},{1,1},{0,1});
    Square<int> sq2({10,10},{11,10},{11,11},{10,11});
    Square<int> sq3({20,20},{21,20},{21,21},{20,21});

    s.push(sq1);
    s.push(sq2);
    s.push(sq3);

    std::vector<int> expected_a = {20, 10, 0};
    size_t idx = 0;
    for (const auto& sq : s) {
        EXPECT_EQ(sq.a.first, expected_a[idx++]);
    }
}

// Mixed push/pop and size checks
TEST(StackIntTest, MixedOperationsSize) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);

    s.push(1);
    s.push(2);
    EXPECT_EQ(s.getSize(), 2u);

    s.pop();
    EXPECT_EQ(s.getSize(), 1u);

    s.push(3);
    s.push(4);
    EXPECT_EQ(s.getSize(), 3u);

    s.clear();
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.getSize(), 0u);
}

TEST(StackEmplaceTest, EmplaceInt) {
    CountingCustomMemoryResource mem;
    Stack<int> s(&mem);

    s.emplace(10);
    s.emplace(20);
    s.emplace(30);

    EXPECT_EQ(s.getSize(), 3u);
    EXPECT_EQ(s.top(), 30);

    s.pop();
    EXPECT_EQ(s.top(), 20);
}

TEST(StackEmplaceTest, EmplaceSquare) {
    CountingCustomMemoryResource mem;
    Stack<Square<int>> s(&mem);

    s.emplace(
        std::make_pair(0, 0),
        std::make_pair(1, 0),
        std::make_pair(1, 1),
        std::make_pair(0, 1)
    );

    s.emplace(
        std::make_pair(10, 10),
        std::make_pair(11, 10),
        std::make_pair(11, 11),
        std::make_pair(10, 11)
    );

    EXPECT_EQ(s.getSize(), 2u);

    auto& sq = s.top();
    EXPECT_EQ(sq.a.first, 10);
    EXPECT_EQ(sq.b.second, 10);
}

TEST(StackEmplaceTest, AllocationCount) {
    CountingCustomMemoryResource mem;

    {
        Stack<int> s(&mem);
        s.emplace(123);
        EXPECT_EQ(mem.allocCount, 1u);
        EXPECT_EQ(mem.deallocCount, 0u);
    }

    EXPECT_EQ(mem.deallocCount, 1u);
}

// ---------- MAIN ----------
int main(int argc, char **argv) {
    MR_LOG_ENABLED = false;
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
