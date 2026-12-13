#pragma once
#include<array>
#include<functional>
#include<stdexcept>
#include<tuple>
#include<cstdint>
#include<vector>



struct Cell3D
{
	double x, y, z;
	Cell3D(double x=0, double y=0, double z=0) : x(x), y(y), z(z) {}
};
namespace Lattice3D {
	class Lattice3D_Data {
	private:
		uint64_t Lx, Ly, Lz; // Dimensions of the lattice
		size_t N; // Total number of cells
		std::vector<Cell3D> cells;// Vector to store the cells
		Cell3D cell0; // Reference cell
		bool lattice_set;//
	public:
		explicit Lattice3D_Data(uint64_t Lx, uint64_t Ly, uint64_t Lz,
			uint64_t x0 = 0, uint64_t y0 = 0, uint64_t z0 = 0) :
			Lx(Lx), Ly(Ly), Lz(Lz), cell0(x0, y0, z0) {
			N = static_cast<size_t>(Lx * Ly * Lz);
			cells.resize(N);
			lattice_set = false;
		}
		const Cell3D& get_cell(size_t index) const {
			if (!lattice_set) throw std::runtime_error("Lattice doesn't set");
			if (index >= N) throw std::out_of_range("Index out of range");
			return cells[index];
		}
		std::vector<Cell3D> get_cells() const {
			if (!lattice_set) throw std::runtime_error("Lattice doesn't set");
			return cells;
		}
		void set_cells(const std::vector<Cell3D>& new_cells) {
			if (new_cells.size() != N) throw std::invalid_argument("New cells vector size must match the total number of cells");
			cells = new_cells;
			lattice_set = true;
		}
		const Cell3D& get_cell0() const {
			return cell0;
		}
		const uint64_t& get_Lx() const { return Lx; }
		const uint64_t& get_Ly() const { return Ly; }
		const uint64_t& get_Lz() const { return Lz; }
		const size_t& get_N() const { return N; }
		std::array<uint64_t, 3> get_coords(size_t idx) const {
			if (idx >= N) throw std::out_of_range("Index out of range");
			uint64_t x=idx/(Ly*Lz);
			uint64_t r = idx % (Ly * Lz);
			uint64_t y = r / Lz;
			uint64_t z = r % Lz;
			return {x, y, z};
		}
		size_t get_index(uint64_t x, uint64_t y, uint64_t z) const {
			if (x >= Lx || y >= Ly || z >= Lz) {
				throw std::out_of_range("Coordinates out of range");
			}
			return static_cast<size_t>(x * Ly * Lz + y * Lz + z);
		}
	};
	inline Lattice3D_Data create_lattice3D(const Lattice3D_Data& ld, std::function<Cell3D(const Lattice3D_Data&, double, double,double)> func) {
		std::vector<Cell3D> new_cells(ld.get_N());
		size_t ion_count = 0;
		for (size_t x = 0; x < ld.get_Lx() && ion_count < ld.get_N(); x++) {
			for (size_t y = 0; y < ld.get_Ly() && ion_count < ld.get_N(); y++) {
				for (size_t z = 0; z < ld.get_Lz() && ion_count < ld.get_N(); z++) {
					new_cells[ion_count] = func(ld, x, y, z);
					ion_count++;
				}
			}
		}
		Lattice3D_Data new_lattice(ld.get_Lx(), ld.get_Ly(), ld.get_Lz(), ld.get_cell0().x, ld.get_cell0().y, ld.get_cell0().z);
		new_lattice.set_cells(new_cells);
		return new_lattice;
	}
}
namespace Lattice3D_Setters {
	inline Cell3D set_cube_cell(const Lattice3D::Lattice3D_Data& lattice,double x, double y, double z) {
		Cell3D cell_0 = lattice.get_cell0();
		double x0 = cell_0.x;
		double y0 = cell_0.y;
		double z0 = cell_0.z;
		if (x >= lattice.get_Lx() ||
			(y >= lattice.get_Ly() )||
			(z >= lattice.get_Lz())) {
			throw std::out_of_range("Coordinates out of range");
		}
		double x_cell = (x0 + x);
		double y_cell = (y0 + y);
		double z_cell = (z0 + z);
		return Cell3D(x_cell, y_cell, z_cell);
	}
	inline Cell3D set_BCC_cell(const Lattice3D::Lattice3D_Data& lattice, double x, double y, double z) {
		Cell3D cell_0 = lattice.get_cell0();
		double x0 = cell_0.x;
		double y0 = cell_0.y;
		double z0 = cell_0.z;
		if (x >= lattice.get_Lx() ||
			(y >= lattice.get_Ly()) ||
			(z >= lattice.get_Lz())) {
			throw std::out_of_range("Coordinates out of range");
		}
		const std::uint64_t cell_x = x / 2;
		const std::uint64_t site = static_cast<std::uint64_t>(x) % 2;
		const double shift = 0.5 * static_cast<double>(site);
		double x_cell = (x0 + static_cast<double>(cell_x) + shift);
		double y_cell = (y0 + y+shift);
		double z_cell = (z0 + z+shift);
		return Cell3D(x_cell, y_cell, z_cell);
	}
	inline Cell3D set_FCC_cell(const Lattice3D::Lattice3D_Data& lattice, double x, double y, double z) {
		Cell3D cell_0 = lattice.get_cell0();
		double x0 = cell_0.x;
		double y0 = cell_0.y;
		double z0 = cell_0.z;
		if (x >= lattice.get_Lx() ||
			(y >= lattice.get_Ly()) ||
			(z >= lattice.get_Lz())) {
			throw std::out_of_range("Coordinates out of range");
		}
		const std::uint64_t column = static_cast<std::uint64_t>(x);
		const std::uint64_t cell_x = column / 4;
		const std::uint64_t site = column % 4;

		constexpr std::array<std::array<double, 3>, 4> offsets{ {
			{0.0, 0.0, 0.0},  // угол
			{0.0, 0.5, 0.5},  // центр грани x = 0
			{0.5, 0.0, 0.5},  // центр грани y = 0
			{0.5, 0.5, 0.0}   // центр грани z = 0
		} };

		const auto& shift = offsets[site];

		return Cell3D(
			x0 + static_cast<double>(cell_x) + shift[0],
			y0 + y + shift[1],
			z0 + z + shift[2]);
	}

}