#include "substring_search.h"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <thread>

namespace {

std::size_t candidate_count(const std::string& text, const std::string& pattern) {
    if (pattern.empty() || pattern.size() > text.size()) {
        return 0;
    }
    return text.size() - pattern.size() + 1;
}

void find_in_range(const std::string& text, const std::string& pattern,
                   std::size_t begin, std::size_t end,
                   std::vector<std::size_t>& positions) {
    for (std::size_t position = begin; position < end; ++position) {
        if (text.compare(position, pattern.size(), pattern) == 0) {
            positions.push_back(position);
        }
    }
}

struct WorkerResult {
    std::vector<std::size_t> positions;
    std::exception_ptr error;
};

void join_threads(std::vector<std::thread>& threads) {
    for (auto& thread : threads) {
        thread.join();
    }
}

}  // namespace

std::vector<std::size_t> find_sequential(const std::string& text,
                                         const std::string& pattern) {
    std::vector<std::size_t> positions;
    find_in_range(text, pattern, 0, candidate_count(text, pattern), positions);
    return positions;
}

std::vector<std::size_t> find_parallel(const std::string& text,
                                       const std::string& pattern,
                                       std::size_t thread_count) {
    if (thread_count == 0) {
        throw std::invalid_argument("thread count must be positive");
    }

    const std::size_t candidates = candidate_count(text, pattern);
    if (candidates == 0) {
        return {};
    }

    thread_count = std::min(thread_count, candidates);
    const std::size_t base_size = candidates / thread_count;
    const std::size_t extra = candidates % thread_count;
    std::vector<WorkerResult> results(thread_count);
    std::vector<std::thread> threads;
    threads.reserve(thread_count);

    std::size_t begin = 0;
    try {
        for (std::size_t i = 0; i < thread_count; ++i) {
            // The interval limits starts only. A match can extend past end.
            const std::size_t end = begin + base_size + (i < extra ? 1 : 0);
            // Each worker owns a separate result and reads the shared strings.
            threads.emplace_back([&text, &pattern, &results, i, begin, end] {
                try {
                    find_in_range(text, pattern, begin, end, results[i].positions);
                } catch (...) {
                    results[i].error = std::current_exception();
                }
            });
            begin = end;
        }
    } catch (...) {
        // If a thread could not start, wait for the ones already running.
        join_threads(threads);
        throw;
    }
    join_threads(threads);

    std::size_t total = 0;
    for (const auto& result : results) {
        if (result.error) {
            std::rethrow_exception(result.error);
        }
        total += result.positions.size();
    }

    std::vector<std::size_t> positions;
    positions.reserve(total);
    for (const auto& result : results) {
        positions.insert(positions.end(), result.positions.begin(), result.positions.end());
    }
    return positions;
}
