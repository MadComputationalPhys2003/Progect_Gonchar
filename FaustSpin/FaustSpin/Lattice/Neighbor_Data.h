#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>
struct NeighborData {
    std::vector<uint64_t> indices;
    std::uint8_t count{};
    std::vector<std::pair<std::size_t, std::size_t>> unique_pairs;
    std::vector<std::size_t> matrixIndexBySlot;
};