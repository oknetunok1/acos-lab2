#ifndef SUBSTRING_SEARCH_H
#define SUBSTRING_SEARCH_H

#include <cstddef>
#include <string>
#include <vector>

std::vector<std::size_t> find_sequential(const std::string& text,
                                         const std::string& pattern);

std::vector<std::size_t> find_parallel(const std::string& text,
                                       const std::string& pattern,
                                       std::size_t thread_count);

#endif
