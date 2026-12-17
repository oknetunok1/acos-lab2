#include "substring_search.h"

#include <array>
#include <iostream>
#include <stdexcept>

namespace {

void check(const char* name, const std::string& text, const std::string& pattern,
           const std::vector<std::size_t>& expected) {
    if (find_sequential(text, pattern) != expected) {
        throw std::runtime_error(std::string(name) + ": sequential search failed");
    }

    const std::array<std::size_t, 7> thread_counts = {1, 2, 4, 6, 8, 10, 16};
    for (const std::size_t count : thread_counts) {
        if (find_parallel(text, pattern, count) != expected) {
            throw std::runtime_error(std::string(name) + ": parallel search failed for " +
                                     std::to_string(count) + " threads");
        }
    }
}

void check_zero_threads() {
    try {
        find_parallel("abc", "a", 0);
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("zero threads: expected std::invalid_argument");
}

}  // namespace

int main() {
    try {
        check("empty text", "", "abc", {});
        check("empty pattern", "abc", "", {});
        check("both empty", "", "", {});
        check("pattern longer than text", "ab", "abc", {});
        check("whole text matches", "abc", "abc", {0});
        check("whole text differs", "abc", "abd", {});
        check("no matches", "abababa", "xx", {});
        check("first and last positions", "abc---abc", "abc", {0, 6});
        check("one-character pattern", "xaxax", "x", {0, 2, 4});
        check("overlapping matches", "aaaaa", "aaa", {0, 1, 2});
        check("uneven ranges and overlapping matches", "abababababa", "aba", {0, 2, 4, 6, 8});
        // Two workers split the six candidate starts at index 3.
        check("match crosses worker boundary", "--abc---", "abc", {2});
        check("match begins at worker boundary", "---abc--", "abc", {3});
        check("embedded zero byte", std::string("a\0ba\0b", 6), std::string("\0b", 2), {1, 4});

        std::string longer_text(40, '-');
        longer_text.replace(4, 3, "abc");
        longer_text.replace(17, 3, "abc");
        longer_text.replace(37, 3, "abc");
        check("enough candidate starts for every thread count", longer_text, "abc", {4, 17, 37});
        check_zero_threads();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "All substring search tests passed.\n";
}
