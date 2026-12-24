#pragma once
#include "Faust math/Vector3D_Decart.h"
#include "Lattice_Headers.h"
#include "Neighbor_Headers.h"
#include "Initialisation Headers/IonFaust.h"
#include "Initialisation Headers/Faust_Exchange_Integral.h"
#include "Initialisation Headers/Faust_Single_Ion_Anisotropy.h"
#include "Initialisation Headers/Faust_Zeeman_Term.h"
#include <variant>
#include <optional>
#include <cstddef>
#include <utility>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace FaustSpin {

	namespace Selectors {

		std::function<Cell2D(const Lattice2D::Lattice2D_Data&, double, double)> select_setters2D(LatticeType LT);

		NeighborData select_neighbors2D(LatticeType LT, const Lattice2D::Lattice2D_Data& lattice);

		std::function<Cell3D(const Lattice3D::Lattice3D_Data&, double, double, double)> select_setters3D(LatticeType LT);

		NeighborData select_neighbors3D(LatticeType LT, const Lattice3D::Lattice3D_Data& lattice);

	}
	struct NeighborInit {
	private:
		Dimension dim;
		NeighborData ND1D;
		NeighborData ND2D;
		NeighborData ND3D;

	public:
		NeighborInit(const Lattice1D::Lattice1D_Data& lattice);

		NeighborInit(LatticeType lltt, const Lattice2D::Lattice2D_Data& lattice);

		NeighborInit(LatticeType lltt, const Lattice3D::Lattice3D_Data& lattice);

		const std::vector<uint64_t>& getIndices() const;

		const uint8_t& getCount() const;

		const std::vector<std::pair<std::size_t, std::size_t>>&
			getUniquePairs() const;

		const std::vector<std::size_t>& getMatrixIndexBySlot() const;

	};
	struct InitLattice {//попробовать с помощью интерфейса
	private:
		Dimension dim;
		Lattice1D::Lattice1D_Data lattice1D;
		Lattice2D::Lattice2D_Data lattice2D;
		Lattice3D::Lattice3D_Data lattice3D;
		NeighborInit neighbors;
	public:
		//Igne Natura Renovatur Integra
		InitLattice(uint64_t lx, uint64_t x_0);

		InitLattice(uint64_t lx, uint64_t ly, uint64_t x_0, uint64_t y_0, LatticeType lt);

		InitLattice(uint64_t lx, uint64_t ly, uint64_t lz, uint64_t x_0, uint64_t y_0, uint64_t z_0, LatticeType lt);

	public:
		const Lattice1D::Lattice1D_Data& get_lattice1D() const;

		const Lattice2D::Lattice2D_Data& get_lattice2D() const;

		const Lattice3D::Lattice3D_Data& get_lattice3D() const;

		const std::size_t& getN() const;

		const std::vector<uint64_t>& getNeighborIndices() const;

		uint8_t getNeighborCount() const;

		const std::vector<std::pair<std::size_t, std::size_t>>&
			getUniquePairs() const;

		const std::vector<std::size_t>& getMatrixIndexBySlot() const;

	};
	class FaustSpinSystemInit {
	private:
		InitLattice il;
		InitIons::Ions ions;
		ExchangeIntegral exchangeIntegral;
		Single_Ion_Anisotropy single;
		Zeeman_Term zeenman;
		ExchangeIntegral::ExchangeIntegralInit EII;
		Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init SIAI;
		Zeeman_Term::Zeeman_Term_Init ZTI;
		Vector3D_Decart::Vector3D_Dec B;
		double eps;
		LatticeType LT;
		static InitLattice makeInitLattice(Dimension dim, uint64_t lx, uint64_t ly, uint64_t lz,
			uint64_t x0, uint64_t y0, uint64_t z0, LatticeType lltt);

		static InitIons::Ions makeInitIons(
			std::size_t n,
			InitIons::Ions::SpinLengthInit sli,
			InitIons::Ions::SpinDirectionInit sdi,
			const std::string& df,
			std::optional<int> directionSeed);

	public:
		bool exchange;
		bool ion_anisotropy;
		bool Zeeman;
		double mu_B = 0.057883817982; //мэ¬ / “л (meV/T)
		std::optional<Vector3D_Decart::Vector3D_Dec> anisotropy_direction;
		FaustSpinSystemInit(
			const uint64_t lx, const uint64_t ly, const uint64_t lz,
			const uint64_t x0, const uint64_t y0, const uint64_t z0,
			std::variant<double, std::vector<double>> spin,
			std::variant<double, std::vector<FM::Matrix>> j,
			std::variant<double, std::vector<FM::Matrix>> dsia,
			std::variant<double, std::vector<FM::Matrix>> zennman1,
			InitIons::Ions::SpinLengthInit sli,
			InitIons::Ions::SpinDirectionInit sdi,
			ExchangeIntegral::ExchangeIntegralInit eii,
			Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init siai,
			Zeeman_Term::Zeeman_Term_Init zti,
			Vector3D_Decart::Vector3D_Dec b,
			Dimension d,
			double ee,
			LatticeType lt,
			bool ex = true,
			bool ia = false,
			bool zee = false,
			std::string df = " ",
			std::optional<int> directionSeed = std::nullopt,
			std::optional<Vector3D_Decart::Vector3D_Dec> ad = Vector3D_Decart::Vector3D_Dec(0.0, 0.0, 1)
		);

		void setParallelDirection(
			const Vector3D_Decart::Vector3D_Dec& direction);

		std::vector<Vector3D_Decart::Vector3D_Dec> getSpinDirections() const;

		const InitLattice& getLattice()const;

		const InitIons::Ions& getIons() const;

		InitIons::Ions& getIons();

		const ExchangeIntegral& getExchangeIntegral() const;

		const Single_Ion_Anisotropy& getSingle_Ion_Anisotropy()const;

		const Zeeman_Term& getZeenmanTerm()const;

		const Vector3D_Decart::Vector3D_Dec& getMagneticField() const;

		const ExchangeIntegral::ExchangeIntegralInit& getExchangeIntegralInit()const;

		const Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init& getSingle_Ion_Anisotropy_Init()const;

		const Zeeman_Term::Zeeman_Term_Init& getZeeman_Term_Init()const;

	};
	double Hamiltonan(FaustSpinSystemInit& sps);

	InitIons::Ions Iterative_minimization_step(FaustSpinSystemInit& sps);

}
