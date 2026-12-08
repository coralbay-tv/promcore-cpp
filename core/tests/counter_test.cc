#include "promcore/counter.h"

#include <gtest/gtest.h>

#include <atomic>
#include <thread>
#include <vector>

namespace promcore {
namespace {

// Template test fixture
template <typename T>
class CounterTest : public ::testing::Test {
protected:
  using CounterType = T;
  using ValueType = decltype(std::declval<T>().Value());

  T counter;
};

// Define the types to test
using CounterTypes = ::testing::Types<CounterDouble, CounterInt>;
TYPED_TEST_SUITE(CounterTest, CounterTypes);

TYPED_TEST(CounterTest, initialize_with_zero) {
  using ValueType = typename TestFixture::ValueType;
  EXPECT_EQ(this->counter.Value(), ValueType{0});
}

TYPED_TEST(CounterTest, inc) {
  this->counter.Increment();
  using ValueType = typename TestFixture::ValueType;
  EXPECT_EQ(this->counter.Value(), ValueType{1});
}

TYPED_TEST(CounterTest, inc_number) {
  using ValueType = typename TestFixture::ValueType;
  this->counter.Increment(ValueType{4});
  EXPECT_EQ(this->counter.Value(), ValueType{4});
}

TYPED_TEST(CounterTest, inc_multiple) {
  using ValueType = typename TestFixture::ValueType;
  this->counter.Increment();
  this->counter.Increment();
  this->counter.Increment(ValueType{5});
  EXPECT_EQ(this->counter.Value(), ValueType{7});
}

TYPED_TEST(CounterTest, inc_negative_value) {
  using ValueType = typename TestFixture::ValueType;
  this->counter.Increment(ValueType{5});
  this->counter.Increment(ValueType{-5});
  EXPECT_EQ(this->counter.Value(), ValueType{5});
}

TYPED_TEST(CounterTest, reset) {
  using ValueType = typename TestFixture::ValueType;
  this->counter.Increment();
  this->counter.Reset();
  EXPECT_EQ(this->counter.Value(), ValueType{0});
  this->counter.Increment(ValueType{5});
  this->counter.Increment();
  EXPECT_EQ(this->counter.Value(), ValueType{6});
}

TYPED_TEST(CounterTest, concurrent_increments_never_negative) {
  using ValueType = typename TestFixture::ValueType;
  constexpr int kThreads = 8;
  constexpr int kOpsPerThread = 50000;
  std::atomic<bool> start{false};
  std::atomic<bool> saw_negative{false};
  std::vector<std::thread> threads;

  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&]() {
      while (!start.load(std::memory_order_relaxed)) {
      }
      for (int i = 0; i < kOpsPerThread; ++i) {
        this->counter.Increment();
        if (this->counter.Value() < ValueType{0}) {
          saw_negative.store(true, std::memory_order_relaxed);
        }
      }
    });
  }

  start.store(true, std::memory_order_relaxed);
  for (auto& th : threads) {
    th.join();
  }

  EXPECT_FALSE(saw_negative.load());
  EXPECT_EQ(this->counter.Value(), ValueType{kThreads * kOpsPerThread});
}

}  // namespace
}  // namespace promcore
