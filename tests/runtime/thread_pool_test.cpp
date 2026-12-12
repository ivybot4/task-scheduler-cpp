#include <atomic>

#include <gtest/gtest.h>

#include "scheduler/thread_pool.h"

using scheduler::ThreadPool;

// shutdown must finish all jobs in the queue before it returns.
TEST(ThreadPoolTest, RunsAllSubmittedJobs) {
    constexpr int kJobs = 1000;
    std::atomic<int> done{0};

    ThreadPool pool(4);
    for (int i = 0; i < kJobs; ++i) {
        ASSERT_TRUE(pool.submit([&done] { ++done; }));
    }
    pool.shutdown();

    EXPECT_EQ(done.load(), kJobs);
}
