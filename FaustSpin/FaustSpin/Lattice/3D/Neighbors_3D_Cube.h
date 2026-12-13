#pragma once
#include "Latice3D.h"
#include "../Pair_Indeces_Fill.h"
#include"../Neighbor_Data.h"
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>
namespace Neighbors3DCube {
    
    inline NeighborData get_neighbors_periodic_BC_3D_Cube(
        const Lattice3D::Lattice3D_Data& ld
    ) {
        NeighborData nd;

        nd.count = 6;

        nd.indices.resize(
            static_cast<size_t>(nd.count) *
            ld.get_N()
        );

        //auto& neighbors = nd.indices;

        const uint64_t lx = ld.get_Lx();
        const uint64_t ly = ld.get_Ly();
        const uint64_t lz = ld.get_Lz();

        for (uint64_t x = 0; x < lx; ++x) {
            for (uint64_t y = 0; y < ly; ++y) {
                for (uint64_t z = 0; z < lz; ++z) {

                    const size_t i =
                        ld.get_index(x, y, z);

                    const size_t idx =
                        static_cast<size_t>(nd.count) * i;

                    if (x + 1 == lx) {
                        nd.indices[idx] =
                            ld.get_index(0, y, z);
                    }
                    else {
                        nd.indices[idx] =
                            ld.get_index(x + 1, y, z);
                    }

                    if (x == 0) {
                        nd.indices[idx + 1] =
                            ld.get_index(lx - 1, y, z);
                    }
                    else {
                        nd.indices[idx + 1] =
                            ld.get_index(x - 1, y, z);
                    }

                    if (y + 1 == ly) {
                        nd.indices[idx + 2] =
                            ld.get_index(x, 0, z);
                    }
                    else {
                        nd.indices[idx + 2] =
                            ld.get_index(x, y + 1, z);
                    }

                    if (y == 0) {
                        nd.indices[idx + 3] =
                            ld.get_index(x, ly - 1, z);
                    }
                    else {
                        nd.indices[idx + 3] =
                            ld.get_index(x, y - 1, z);
                    }

                    if (z + 1 == lz) {
                        nd.indices[idx + 4] =
                            ld.get_index(x, y, 0);
                    }
                    else {
                        nd.indices[idx + 4] =
                            ld.get_index(x, y, z + 1);
                    }

                    if (z == 0) {
                        nd.indices[idx + 5] =
                            ld.get_index(x, y, lz - 1);
                    }
                    else {
                        nd.indices[idx + 5] =
                            ld.get_index(x, y, z - 1);
                    }
                }
            }
        }

        NeighborPairs::fill(
            nd.indices,
            nd.count,
            nd.unique_pairs,
            nd.matrixIndexBySlot
        );

        return nd;
    }
    inline NeighborData get_neighbors_periodic_BC_3D_BCC(
        const Lattice3D::Lattice3D_Data& ld
    ) {
        NeighborData nd;
        nd.count = 8;

        const std::uint64_t lx = ld.get_Lx();
        const std::uint64_t ly = ld.get_Ly();
        const std::uint64_t lz = ld.get_Lz();

        if (lx == 0 || ly == 0 || lz == 0) {
            return nd;
        }
        if (lx % 2 != 0) {
            throw std::invalid_argument("BCC requires an even Lx");
        }
        if (lx > (nd.indices.max_size() / nd.count) / ly / lz) {
            throw std::length_error("BCC neighbor list is too large");
        }

        nd.indices.resize(static_cast<std::size_t>(nd.count) * ld.get_N());

        // Чётный x обозначает угол, нечётный — центр куба.
        for (std::uint64_t x = 0; x < lx; x += 2) {
            const std::array x_centers{ x + 1, x == 0 ? lx - 1 : x - 1 };

            for (std::uint64_t y = 0; y < ly; ++y) {
                const std::array y_centers{ y, y == 0 ? ly - 1 : y - 1 };

                for (std::uint64_t z = 0; z < lz; ++z) {
                    const std::array z_centers{ z, z == 0 ? lz - 1 : z - 1 };
                    const std::size_t corner = ld.get_index(x, y, z);
                    std::size_t slot = 0;

                    for (const auto bx : x_centers) {
                        for (const auto by : y_centers) {
                            for (const auto bz : z_centers) {
                                const std::size_t center = ld.get_index(bx, by, bz);
                                nd.indices[corner * nd.count + slot] = center;
                                nd.indices[center * nd.count + slot] = corner;
                                ++slot;
                            }
                        }
                    }
                }
            }
        }

        NeighborPairs::fill(
            nd.indices, nd.count, nd.unique_pairs, nd.matrixIndexBySlot
        );
        return nd;
    }

    inline NeighborData get_neighbors_periodic_BC_3D_FCC(
        const Lattice3D::Lattice3D_Data& ld
    ) {
        // Базис и смещения соседей в единицах половины ребра куба.
        constexpr std::array<std::array<std::uint64_t, 3>, 4> basis{ {
            {0, 0, 0}, {0, 1, 1}, {1, 0, 1}, {1, 1, 0}
        } };

        constexpr std::array<std::array<int, 3>, 12> steps{ {
            { 0, -1, -1}, { 0, -1,  1}, {0,  1, -1}, {0, 1, 1},
            {-1,  0, -1}, {-1,  0,  1}, {1,  0, -1}, {1, 0, 1},
            {-1, -1,  0}, {-1,  1,  0}, {1, -1,  0}, {1, 1, 0}
        } };

        NeighborData nd;
        nd.count = static_cast<std::uint8_t>(steps.size());

        const std::uint64_t lx = ld.get_Lx();
        const std::uint64_t ly = ld.get_Ly();
        const std::uint64_t lz = ld.get_Lz();

        if (lx == 0 || ly == 0 || lz == 0) {
            return nd;
        }
        if (lx % basis.size() != 0) {
            throw std::invalid_argument("FCC requires Lx divisible by four");
        }
        if (lx > (nd.indices.max_size() / nd.count) / ly / lz) {
            throw std::length_error("FCC neighbor list is too large");
        }

        nd.indices.resize(static_cast<std::size_t>(nd.count) * ld.get_N());

        const std::uint64_t period_x = 2 * (lx / basis.size());
        const std::uint64_t period_y = 2 * ly;
        const std::uint64_t period_z = 2 * lz;

        const auto wrap_step = [](std::uint64_t coordinate, int step,
            std::uint64_t period) {
                if (step < 0) {
                    return coordinate == 0 ? period - 1 : coordinate - 1;
                }
                if (step > 0) {
                    return coordinate + 1 == period ? std::uint64_t{ 0 } : coordinate + 1;
                }
                return coordinate;
            };

        for (std::uint64_t x = 0; x < lx; ++x) {
            const auto& offset = basis[x % basis.size()];
            const std::uint64_t hx = 2 * (x / basis.size()) + offset[0];

            for (std::uint64_t y = 0; y < ly; ++y) {
                const std::uint64_t hy = 2 * y + offset[1];

                for (std::uint64_t z = 0; z < lz; ++z) {
                    const std::uint64_t hz = 2 * z + offset[2];
                    const std::size_t idx = ld.get_index(x, y, z) * nd.count;

                    for (std::size_t slot = 0; slot < steps.size(); ++slot) {
                        const auto& step = steps[slot];
                        const std::uint64_t nx = wrap_step(hx, step[0], period_x);
                        const std::uint64_t ny = wrap_step(hy, step[1], period_y);
                        const std::uint64_t nz = wrap_step(hz, step[2], period_z);

                        // Чётности nx и ny выбирают один из четырёх узлов базиса.
                        const std::uint64_t site = 2 * (nx % 2) + ny % 2;
                        nd.indices[idx + slot] = ld.get_index(
                            basis.size() * (nx / 2) + site, ny / 2, nz / 2
                        );
                    }
                }
            }
        }

        NeighborPairs::fill(
            nd.indices, nd.count, nd.unique_pairs, nd.matrixIndexBySlot
        );
        return nd;
    }
}