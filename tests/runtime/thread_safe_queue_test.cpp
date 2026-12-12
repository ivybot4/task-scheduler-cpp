#include <algorithm>
#include <chrono>
#include <optional>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "scheduler/thread_safe_queue.h"

using scheduler::ThreadSafeQueue;

TEST(ThreadSafeQueueTest, FirstInFirstOut) {
    ThreadSafeQueue<int> queue;
    queue.push(1);
    queue.push(2);
    queue.push(3);

    EXPECT_EQ(queue.pop(), 1);
    EXPECT_EQ(queue.pop(), 2);
    EXPECT_EQ(queue.pop(), 3);
}

// If close does not wake the waiting thread, join never returns,
// and the CTest timeout stops the test.
TEST(ThreadSafeQueueTest, BlockingPopReturnsAfterClose) {
    ThreadSafeQueue<int> queue;
    std::optional<int> result = 0;

    std::thread consumer([&] { result = queue.pop(); });
    // Give the consumer time to start waiting in pop.
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    queue.close();
    consumer.join();

    EXPECT_EQ(result, std::nullopt);
}

TEST(ThreadSafeQueueTest, ManyProducersManyConsumersLoseNoItem) {
    constexpr int kProducers = 4;
    constexpr int kConsumers = 4;
    constexpr int kItemsPerProducer = 10000;

    ThreadSafeQueue<int> queue;

    std::vector<std::thread> producers;
    for (int p = 0; p < kProducers; ++p) {
        producers.emplace_back([&queue, p] {
            for (int i = 0; i < kItemsPerProducer; ++i) {
                queue.push(p * kItemsPerProducer + i);
            }
        });
    }

    // Each consumer writes only to its own vector, so no lock is needed.
    std::vector<std::vector<int>> received(kConsumers);
    std::vector<std::thread> consumers;
    for (int c = 0; c < kConsumers; ++c) {
        consumers.emplace_back([&queue, &received, c] {
            while (std::optional<int> item = queue.pop()) {
                received[c].push_back(*item);
            }
        });
    }

    for (auto& producer : producers) {
        producer.join();
    }
    queue.close();
    for (auto& consumer : consumers) {
        consumer.join();
    }

    std::vector<int> all;
    for (const auto& items : received) {
        all.insert(all.end(), items.begin(), items.end());
    }
    std::sort(all.begin(), all.end());

    std::vector<int> expected(kProducers * kItemsPerProducer);
    for (int i = 0; i < static_cast<int>(expected.size()); ++i) {
        expected[i] = i;
    }
    EXPECT_EQ(all, expected);
}
