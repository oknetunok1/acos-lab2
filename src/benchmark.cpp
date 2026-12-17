#include "substring_search.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <random>
#include <stdexcept>
#include <string_view>

namespace {

const std::vector<std::size_t> default_sizes = {1'000'000, 5'000'000, 20'000'000};
const std::vector<std::size_t> allowed_threads = {2, 4, 6, 8, 10, 16};
const std::string pattern = "acgtgcaatgccgtac";

std::size_t parse_positive(std::string_view argument) {
    std::size_t value = 0;
    const char* end = argument.data() + argument.size();
    const auto parsed = std::from_chars(argument.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end || value == 0) {
        throw std::invalid_argument("expected a positive integer: " + std::string(argument));
    }
    return value;
}

std::string make_text(std::size_t size) {
    std::mt19937 generator(42);
    const std::string_view alphabet = "acgt";
    std::string text(size, ' ');
    for (char& character : text) {
        character = alphabet[generator() % alphabet.size()];
    }

    if (size >= pattern.size()) {
        const std::size_t last = size - pattern.size();
        for (const std::size_t position : {std::size_t{0}, last / 2, last}) {
            text.replace(position, pattern.size(), pattern);
        }
    }
    return text;
}

std::vector<std::size_t> run_search(const std::string& text, std::size_t threads) {
    if (threads == 1) {
        return find_sequential(text, pattern);
    }
    return find_parallel(text, pattern, threads);
}

double measure(const std::string& text, std::size_t threads, std::size_t repetitions,
               const std::vector<std::size_t>& expected) {
    using Clock = std::chrono::steady_clock;

    if (run_search(text, threads) != expected) {
        throw std::runtime_error("search results differ during warm-up");
    }

    double total_ms = 0;
    for (std::size_t repetition = 0; repetition < repetitions; ++repetition) {
        const auto start = Clock::now();
        const auto positions = run_search(text, threads);
        const auto finish = Clock::now();

        if (positions != expected) {
            throw std::runtime_error("search results differ during measurement");
        }
        total_ms += std::chrono::duration<double, std::milli>(finish - start).count();
    }

    if (total_ms <= 0) {
        throw std::runtime_error("elapsed time is below timer resolution; use a larger text");
    }
    return total_ms / static_cast<double>(repetitions);
}

void print_usage(std::ostream& out) {
    out << "Usage: search_benchmark [csv_path] [repetitions] [text_sizes...]"
           " [--threads 2 4 6 8 10 16]\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        print_usage(std::cout);
        return 0;
    }

    try {
        const std::filesystem::path csv_path = argc > 1 ? argv[1] : "results/benchmark.csv";
        const std::size_t repetitions = argc > 2 ? parse_positive(argv[2]) : 5;
        if (repetitions < 2) {
            throw std::invalid_argument("at least two repetitions are required");
        }

        std::vector<std::size_t> sizes;
        int arg = 3;
        for (; arg < argc && std::string_view(argv[arg]) != "--threads"; ++arg) {
            const auto size = parse_positive(argv[arg]);
            if (std::find(sizes.begin(), sizes.end(), size) != sizes.end()) {
                throw std::invalid_argument("text sizes must be distinct");
            }
            sizes.push_back(size);
        }
        if (sizes.empty()) {
            sizes = default_sizes;
        }

        std::vector<std::size_t> thread_counts = allowed_threads;
        if (arg < argc) {
            thread_counts.clear();
            for (++arg; arg < argc; ++arg) {
                const auto threads = parse_positive(argv[arg]);
                if (std::find(allowed_threads.begin(), allowed_threads.end(), threads) ==
                    allowed_threads.end()) {
                    throw std::invalid_argument("allowed thread counts: 2, 4, 6, 8, 10, 16");
                }
                if (std::find(thread_counts.begin(), thread_counts.end(), threads) !=
                    thread_counts.end()) {
                    throw std::invalid_argument("thread counts must be distinct");
                }
                thread_counts.push_back(threads);
            }
            if (thread_counts.empty()) {
                throw std::invalid_argument("--threads requires at least one thread count");
            }
        }
        thread_counts.insert(thread_counts.begin(), 1);

        if (csv_path.has_parent_path()) {
            std::filesystem::create_directories(csv_path.parent_path());
        }
        std::ofstream csv(csv_path);
        csv.exceptions(std::ios::failbit | std::ios::badbit);
        csv.imbue(std::locale::classic());
        csv << std::setprecision(9);
        csv << "text_size,pattern_size,threads,repetitions,matches,mean_time_ms,speedup,efficiency\n";

        for (const std::size_t size : sizes) {
            const std::string text = make_text(size);
            const auto expected = find_sequential(text, pattern);
            double sequential_ms = 0;

            for (const std::size_t threads : thread_counts) {
                const double mean_ms = measure(text, threads, repetitions, expected);
                if (threads == 1) {
                    sequential_ms = mean_ms;
                }
                const double speedup = sequential_ms / mean_ms;
                const double efficiency = speedup / static_cast<double>(threads);

                csv << size << ',' << pattern.size() << ',' << threads << ',' << repetitions
                    << ',' << expected.size() << ',' << mean_ms << ',' << speedup
                    << ',' << efficiency << '\n';
                std::cout << "Size " << size << ", threads " << threads
                          << ", mean " << mean_ms << " ms\n";
            }
        }
        csv.close();
        std::cout << "Saved " << csv_path << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        print_usage(std::cerr);
        return 1;
    }
}
