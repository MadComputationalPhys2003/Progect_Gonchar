#pragma once
#include "Neighbors_2D_Cube.h"
#include "../Pair_Indeces_Fill.h"
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace Neighbors2DTriangle
{
	struct NeighborData {
		std::vector<uint64_t> indices;
		std::uint8_t count{};
		std::vector<std::pair<std::size_t, std::size_t>> unique_pairs;
		std::vector<std::size_t> matrixIndexBySlot;
	};
	inline NeighborData get_neighbors_periodic_BC_2D_triangle(
		const Lattice2D::Lattice2D_Data& ld)
	{
		NeighborData nd;
		nd.count = 6;
		const std::uint64_t lx = ld.get_Lx();
		const std::uint64_t ly = ld.get_Ly();

		if (lx == 0 || ly == 0) {
			return nd;
		}
		if (lx > (nd.indices.max_size() / nd.count) / ly) {
			throw std::length_error("Triangular neighbor list is too large");
		}
		nd.indices.resize(nd.count * ld.get_N());

		for (std::uint64_t x = 0; x < lx; ++x) {
			const std::uint64_t x_plus = x + 1 == lx ? 0 : x + 1;
			const std::uint64_t x_minus = x == 0 ? lx - 1 : x - 1;
			for (std::uint64_t y = 0; y < ly; ++y) {
				const std::uint64_t y_plus = y + 1 == ly ? 0 : y + 1;
				const std::uint64_t y_minus = y == 0 ? ly - 1 : y - 1;
				const std::size_t slot = ld.get_index(x, y) * nd.count;

				nd.indices[slot] = ld.get_index(x_plus, y);
				nd.indices[slot + 1] = ld.get_index(x_minus, y);
				nd.indices[slot + 2] = ld.get_index(x, y_plus);
				nd.indices[slot + 3] = ld.get_index(x, y_minus);
				nd.indices[slot + 4] = ld.get_index(x_minus, y_plus);
				nd.indices[slot + 5] = ld.get_index(x_plus, y_minus);
			}
		}

		NeighborPairs::fill(nd.indices, nd.count, nd.unique_pairs, nd.matrixIndexBySlot);
		return nd;
	}
}
