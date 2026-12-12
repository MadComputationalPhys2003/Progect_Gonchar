#pragma once

#include "Neighbors_2D_Cube.h"
#include "../Pair_Indeces_Fill.h"
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace Neighbors2D {
	struct NeighborData {
		std::vector<uint64_t> indices;
		std::uint8_t count{};
		std::vector<std::pair<std::size_t, std::size_t>> unique_pairs;
		std::vector<std::size_t> matrixIndexBySlot;
	};
	inline NeighborData get_neighbors_periodic_BC_2D_honeycomb(
		const Lattice2D::Lattice2D_Data& ld)
	{
		NeighborData nd;
		nd.count = 3;
		const std::uint64_t lx = ld.get_Lx();
		const std::uint64_t ly = ld.get_Ly();

		if (lx == 0 || ly == 0) {
			return nd;
		}
		if (lx % 2 != 0) {
			throw std::invalid_argument("Honeycomb lattice requires an even Lx (two columns per cell)");
		}
		if (lx > (nd.indices.max_size() / nd.count) / ly) {
			throw std::length_error("Honeycomb neighbor list is too large");
		}
		nd.indices.resize(nd.count * ld.get_N());

		const auto add_bond = [&nd](std::size_t a, std::size_t b, std::size_t slot) {
			nd.indices[a * nd.count + slot] = b;
			nd.indices[b * nd.count + slot] = a;
			};

		// Even columns contain A sites, odd columns contain B sites.
		for (std::uint64_t x = 0; x < lx; x += 2) {
			const std::uint64_t b_column = x + 1;
			const std::uint64_t left_b_column = x == 0 ? lx - 1 : x - 1;
			for (std::uint64_t y = 0; y < ly; ++y) {
				const std::uint64_t y_minus = y == 0 ? ly - 1 : y - 1;
				const std::size_t a = ld.get_index(x, y);

				add_bond(a, ld.get_index(b_column, y), 0);
				add_bond(a, ld.get_index(left_b_column, y), 1);
				add_bond(a, ld.get_index(b_column, y_minus), 2);
			}
		}

		NeighborPairs::fill(nd.indices, nd.count, nd.unique_pairs, nd.matrixIndexBySlot);
		return nd;
	}
}