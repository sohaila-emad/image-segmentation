#pragma once
#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

namespace seg {

// Calls fn(i) for every i in [0, n), spread over the available CPU cores.
// fn must be safe to call concurrently for different i.
template <class F>
void parallelFor(int n, F fn, int chunk = 16) {
    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    if (hw == 1 || n < 2 * chunk) {
        for (int i = 0; i < n; ++i) fn(i);
        return;
    }
    std::atomic<int> next{0};
    auto worker = [&]() {
        for (;;) {
            const int start = next.fetch_add(chunk);
            if (start >= n) break;
            const int end = std::min(n, start + chunk);
            for (int i = start; i < end; ++i) fn(i);
        }
    };
    std::vector<std::thread> threads;
    for (unsigned t = 1; t < hw; ++t) threads.emplace_back(worker);
    worker();
    for (auto& t : threads) t.join();
}

}  // namespace seg
