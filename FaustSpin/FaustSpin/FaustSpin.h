#pragma once
#include "Faust math/Vector3D_Decart.h"
#include "Lattice_Headers.h"
#include "Neighbor_Headers.h"
#include "Initialisation Headers/IonFaust.h"
#include "Initialisation Headers/Faust_Exchange_Integral.h"
#include"Initialisation Headers/Faust_Single_Ion_Anisotropy.h"
#include"Initialisation Headers/Faust_Zeeman_Term.h"
#include<random>
#include <variant>
#include<numbers>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <utility>
#include <vector>
//constexpr double mu_Bor = 9.2740100783e-24;  // Bohr magneton J/T
namespace FaustSpin {
	enum class Dimension {
		one,
		two,
		three
	};
	enum class LatticeType {
		square,
		triangle,
		honeycomb,
		simplecube,
		BCC,
		FCC
	};
	struct SetlatticeType2D
	{
	private:
		NeighborData ND;
		std::function<Cell2D(const Lattice2D::Lattice2D_Data&, double, double)> setters2D;
		inline void setLatticeType2D(LatticeType LT, const Lattice2D::Lattice2D_Data& lattice) {
			if (LT == LatticeType::square) {
				ND = Neighbors2DCube::get_neighbors_periodic_BC_2D_Cube(lattice);
				setters2D = Lattice2D_Setters::set_square_cell;
			}
			else if (LT == LatticeType::triangle) {
				ND = Neighbors2DTriangle::get_neighbors_periodic_BC_2D_triangle(lattice);
				setters2D = Lattice2D_Setters::set_triangle_cell;
			}
			else if (LT == LatticeType::honeycomb) {
				ND = Neighbors2D::get_neighbors_periodic_BC_2D_honeycomb(lattice);
				setters2D = Lattice2D_Setters::set_honeycomb_cell;
			}
			else {
				throw std::invalid_argument("Unknown type of 2D lattice");
			}
		}
	public:
		SetlatticeType2D(LatticeType lt, const Lattice2D::Lattice2D_Data& lattice)
		{
			setLatticeType2D(lt, lattice);
		}
		const NeighborData& getNeighbors2D() const { return ND; }
		const std::function<Cell2D(const Lattice2D::Lattice2D_Data&, double, double)>& getSetter2D() const { return setters2D; }

	};
	struct SetlatticeType3D {
	private:
		NeighborData ND;
		std::function<Cell3D(const Lattice3D::Lattice3D_Data&, double, double, double)> setters3D;
		inline void setLatticeType3D(LatticeType LT, const Lattice3D::Lattice3D_Data& lattice) {
			if (LT == LatticeType::simplecube) {
				ND = Neighbors3DCube::get_neighbors_periodic_BC_3D_Cube(lattice);
				setters3D = Lattice3D_Setters::set_cube_cell;
			}
			else if (LT == LatticeType::BCC) {
				ND = Neighbors3DCube::get_neighbors_periodic_BC_3D_BCC(lattice);
				setters3D = Lattice3D_Setters::set_BCC_cell;
			}
			else if (LT == LatticeType::FCC) {
				ND = Neighbors3DCube::get_neighbors_periodic_BC_3D_FCC(lattice);
				setters3D = Lattice3D_Setters::set_FCC_cell;
			}
			else {
				throw std::invalid_argument("Unknown type of 2D lattice");
			}
		};
	public:
		SetlatticeType3D(LatticeType lt, const Lattice3D::Lattice3D_Data& lattice)
		{
			setLatticeType3D(lt, lattice);
		}
		const NeighborData& getNeighbors3D() const { return ND; }
		const std::function<Cell3D(const Lattice3D::Lattice3D_Data&, double, double,double)>& getSetter3D() const { return setters3D; }

	};

	struct NeighborInit {
	private:
		Dimension dim;
		LatticeType lt;
		NeighborData ND1D;
		NeighborData ND2D;
		NeighborData ND3D;
		
	public:
		NeighborInit(const Lattice1D::Lattice1D_Data& lattice) :
			dim(Dimension::one), ND1D(Neighbors1D::get_neighbors_periodic_BC_1D(lattice))
		{
		}
		NeighborInit(LatticeType lltt,const Lattice2D::Lattice2D_Data& lattice, SetlatticeType2D slt2D) :
            dim(Dimension::two),ND2D(slt2D.getNeighbors2D())
		{
		}
		NeighborInit(LatticeType lltt,const Lattice3D::Lattice3D_Data& lattice, SetlatticeType3D slt3D) :
			dim(Dimension::three), ND3D(slt3D.getNeighbors3D())
		{
		}
		const std::vector<uint64_t>& getIndices() const {
			if (dim == Dimension::one) {
				return ND1D.indices;
			}
			if (dim == Dimension::two) {
				return ND2D.indices;
			}
			if (dim == Dimension::three) {
				return ND3D.indices;
			}
			throw std::logic_error("Unknown dimension");
		}
		const uint8_t& getCount() const {
			if (dim == Dimension::one) {
				return ND1D.count;
			}
			if (dim == Dimension::two) {
				return ND2D.count;
			}
			if (dim == Dimension::three) {
				return ND3D.count;
			}
			throw std::logic_error("Unknown dimension");
		}
		const std::vector<std::pair<std::size_t, std::size_t>>&
			getUniquePairs() const
		{
			if (dim == Dimension::one) {
				return ND1D.unique_pairs;
			}
			if (dim == Dimension::two) {
				return ND2D.unique_pairs;
			}
			if (dim == Dimension::three) {
				return ND3D.unique_pairs;
			}

			throw std::logic_error("Unknown dimension");
		}

		const std::vector<std::size_t>& getMatrixIndexBySlot() const
		{
			if (dim == Dimension::one) {
				return ND1D.matrixIndexBySlot;
			}
			if (dim == Dimension::two) {
				return ND2D.matrixIndexBySlot;
			}
			if (dim == Dimension::three) {
				return ND3D.matrixIndexBySlot;
			}

			throw std::logic_error("Unknown dimension");
		}
	};
	struct InitLattice {//попробовать с помощью интерфейса
	private:
		Dimension dim;
		Lattice1D::Lattice1D_Data lattice1D;
		Lattice2D::Lattice2D_Data lattice2D;
		Lattice3D::Lattice3D_Data lattice3D;
		NeighborInit neighbors;
		SetlatticeType2D chooselattice2Dtype(LatticeType lt, const Lattice2D::Lattice2D_Data& lattice) {
			return SetlatticeType2D::SetlatticeType2D(lt, lattice);
		}
		SetlatticeType3D chooselattice3Dtype(LatticeType lt, const Lattice3D::Lattice3D_Data& lattice) {
			return SetlatticeType3D::SetlatticeType3D(lt, lattice);
		}
	public:
		InitLattice(uint64_t lx, uint64_t x_0) :
			dim(Dimension::one),
			lattice1D(Lattice1D::create_lattice1D(Lattice1D::Lattice1D_Data(lx, x_0), Lattice1D_Setters::set_chain_cell)),
			lattice2D(Lattice2D::create_lattice2D(Lattice2D::Lattice2D_Data(1, 1, 1, 1), Lattice2D_Setters::set_square_cell)),
			lattice3D(Lattice3D::create_lattice3D(Lattice3D::Lattice3D_Data(1, 1, 1, 1, 1, 1), Lattice3D_Setters::set_cube_cell)),
			neighbors(lattice1D)
		{
		}
		InitLattice(uint64_t lx, uint64_t ly, uint64_t x_0, uint64_t y_0,LatticeType lt) :
			dim(Dimension::two),
			lattice1D(Lattice1D::create_lattice1D(Lattice1D::Lattice1D_Data(1, 1), Lattice1D_Setters::set_chain_cell)),
			lattice2D(Lattice2D::create_lattice2D(Lattice2D::Lattice2D_Data(lx, ly, x_0, y_0), 
				chooselattice2Dtype(lt,lattice2D).getSetter2D())),
			lattice3D(Lattice3D::create_lattice3D(Lattice3D::Lattice3D_Data(1, 1, 1, 1, 1, 1), Lattice3D_Setters::set_cube_cell)),
			neighbors(lt,lattice2D, chooselattice2Dtype(lt,lattice2D))
		{
		}
		InitLattice(uint64_t lx, uint64_t ly, uint64_t lz, uint64_t x_0, uint64_t y_0, uint64_t z_0, LatticeType lt) :
			dim(Dimension::three),
			lattice1D(Lattice1D::create_lattice1D(Lattice1D::Lattice1D_Data(1, 1), Lattice1D_Setters::set_chain_cell)),
			lattice2D(Lattice2D::create_lattice2D(Lattice2D::Lattice2D_Data(1, 1, 1, 1), Lattice2D_Setters::set_square_cell)),
			lattice3D(Lattice3D::create_lattice3D(Lattice3D::Lattice3D_Data(lx, ly, lz, x_0, y_0, z_0),
				chooselattice3Dtype(lt, lattice3D).getSetter3D())),
			neighbors(lt,lattice3D, chooselattice3Dtype(lt,lattice3D))
		{
		}
	public:
		const Lattice1D::Lattice1D_Data& get_lattice1D() const {
			if (dim != Dimension::one) {
				throw std::invalid_argument("Wrong dimension!");
			}
			return lattice1D;
		}
		const Lattice2D::Lattice2D_Data& get_lattice2D() const {
			if (dim != Dimension::two) {
				throw std::invalid_argument("Wrong dimension!");
			}
			return lattice2D;
		}
		const Lattice3D::Lattice3D_Data& get_lattice3D() const {
			if (dim != Dimension::three) {
				throw std::invalid_argument("Wrong dimension!");
			}
			return lattice3D;
		}
		const std::size_t& getN() const {
			if (dim == Dimension::one) {
				return lattice1D.get_N();
			}
			if (dim == Dimension::two) {
				return lattice2D.get_N();
			}
			if (dim == Dimension::three) {
				return lattice3D.get_N();
			}
			throw std::logic_error("Unknown dimension");
		};
		const std::vector<uint64_t>& getNeighborIndices() const
		{
			return neighbors.getIndices();
		}
		uint8_t getNeighborCount() const
		{
			return neighbors.getCount();
		}
		const std::vector<std::pair<std::size_t, std::size_t>>&
			getUniquePairs() const
		{
			return neighbors.getUniquePairs();
		}

		const std::vector<std::size_t>& getMatrixIndexBySlot() const
		{
			return neighbors.getMatrixIndexBySlot();
		}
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
			uint64_t x0, uint64_t y0, uint64_t z0,LatticeType lltt) {
			if (dim == Dimension::one) {
				return InitLattice(lx, x0);
			}
			if (dim == Dimension::two) {
				return InitLattice(lx, ly, x0, y0,lltt);
			}
			if (dim == Dimension::three) {
				return InitLattice(lx, ly, lz, x0, y0, z0,lltt);
			}
			throw std::logic_error("Unknown dimension");
		}
		static InitIons::Ions makeInitIons(
			std::size_t n,
			InitIons::Ions::SpinLengthInit sli,
			InitIons::Ions::SpinDirectionInit sdi,
			const std::string& df,
			std::optional<int> directionSeed)
		{
			return InitIons::Ions(n, sli, sdi, df, directionSeed);
		}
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
			std::variant<double, std::vector<FM::Matrix>> dsin,
			std::variant<double, std::vector<FM::Matrix>> zennman1,
			InitIons::Ions::SpinLengthInit sli,
			InitIons::Ions::SpinDirectionInit sdi,
			ExchangeIntegral::ExchangeIntegralInit eii,
			Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init siai,
			Zeeman_Term::Zeeman_Term_Init zti,
			Vector3D_Decart::Vector3D_Dec b,
			Dimension d,
			double ee,
			bool ex = true,
			bool ia = false,
			bool zee = false,
			std::string df = " ",
			std::optional<int> directionSeed = std::nullopt,
			std::optional<Vector3D_Decart::Vector3D_Dec> ad=Vector3D_Decart::Vector3D_Dec(0.0,0.0,1),
			LatticeType lt
		)
			: il(makeInitLattice(d, lx, ly, lz, x0, y0, z0,lt))
			, ions(makeInitIons(
				il.getN(), sli, sdi, df, directionSeed))
			, exchangeIntegral(il.getUniquePairs().size(), eii)
			, single(il.getN(), siai)
			, zeenman(il.getN(), zti)
			, EII(eii)
			, SIAI(siai)
			, ZTI(zti)
			, B(b)
			, eps(ee)
			, exchange(ex)
			, ion_anisotropy(ia)
			, Zeeman(zee)
			,anisotropy_direction(ad)
		{
			ions.set_spin(std::move(spin), sli);
			exchangeIntegral.set_eexchange_integral(std::move(j), eii);
			single.set_single_ion_anisotropy(std::move(dsin), siai);
			zeenman.set_zeeman_term(std::move(zennman1), zti);
		}
		void setParallelDirection(
			const Vector3D_Decart::Vector3D_Dec& direction)
		{
			const double length = Vector3D_Decart::norm(direction);

			if (!std::isfinite(length) ||
				std::abs(length - 1.0) > 1.0e-12) {
				throw std::invalid_argument(
					"Parallel direction must be a finite unit vector");
			}

			for (InitIons::Ion& ion : ions.ions) {
				ion.set_direction(direction);
			}
		}
		std::vector<Vector3D_Decart::Vector3D_Dec> getSpinDirections() const {
			return ions.get_Directions();
		};
		const InitLattice& getLattice()const {
			return il;
		}
		const InitIons::Ions& getIons() const {
			return ions;
		}
		InitIons::Ions& getIons(){
			return ions;
		}
		const ExchangeIntegral& getExchangeIntegral() const {
			return exchangeIntegral;
		}
		const Single_Ion_Anisotropy& getSingle_Ion_Anisotropy()const {
			return single;
		}
		const Zeeman_Term& getZeenmanTerm()const {
			return zeenman;
		}
		const Vector3D_Decart::Vector3D_Dec& getMagneticField() const {
			return B;
		}
		const ExchangeIntegral::ExchangeIntegralInit& getExchangeIntegralInit()const {
			return EII;
		}
		const Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init& getSingle_Ion_Anisotropy_Init()const {
			return SIAI;
		}
		const Zeeman_Term::Zeeman_Term_Init& getZeeman_Term_Init()const {
			return ZTI;
		}
	};
	namespace HamiltonianTermsAndMinAlgorithms {
		inline double exchange_interaction_term(FaustSpinSystemInit& sps)
		{
			double sum = 0.0;
			const auto& il = sps.getLattice();
			const auto& ions = sps.getIons();
			const auto& exchangeIntegral = sps.getExchangeIntegral();
			const auto& EII = sps.getExchangeIntegralInit();
			const auto& pairs = il.getUniquePairs();
			const auto& exchange =
				exchangeIntegral.get_exchange_integral();

			if (EII == ExchangeIntegral::ExchangeIntegralInit::constant) {
				const double J = std::get<double>(exchange);

				for (const auto& pair : pairs) {
					const std::size_t i = pair.first;
					const std::size_t j = pair.second;

					if (i == j) {
						continue;
					}

					sum += J
						* ions.get_spin_length(i)
						* ions.get_spin_length(j)
						* Vector3D_Decart::scalar_product(
							ions.get_direction(i),
							ions.get_direction(j)
						);
				}
			}
			else {
				const auto& J =
					std::get<std::vector<FM::Matrix>>(exchange);

				for (std::size_t k = 0; k < pairs.size(); ++k) {
					const std::size_t i = pairs[k].first;
					const std::size_t j = pairs[k].second;

					if (i == j) {
						continue;
					}

					sum += ions.get_spin_length(i)
						* ions.get_spin_length(j)
						* Vector3D_Decart::scalar_product(
							ions.get_direction(i),
							J[k] * ions.get_direction(j)
						);
				}
			}

			return sum;
		}
		inline double single_ion_anisotropy_term(FaustSpinSystemInit& sps) {
			double sum = 0.0;
			const auto& il = sps.getLattice();
			const auto& ions = sps.getIons();
			const auto& single_ion_anisotropy_term = sps.getSingle_Ion_Anisotropy();
			const auto& SIAI = sps.getSingle_Ion_Anisotropy_Init();
			const auto& sia =
				single_ion_anisotropy_term.get_Single_Ion_Anisotropy();
			const auto axis = sps.anisotropy_direction;
			Vector3D_Decart::Vector3D_Dec default_direction(0.0, 0.0, 1.0);
			if (SIAI == Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init::constant) {
				const double D = std::get<double>(sia);
				for (std::size_t i = 0; i < il.getN(); ++i) {
					const double Sz = ions.get_spin_length(i) * 
						Vector3D_Decart::scalar_product(ions.get_direction(i),
							axis.value_or(default_direction));
					sum += D * Sz * Sz;
				}
			}
			else if (SIAI == Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init::matrix) {
				const auto& D = std::get<std::vector<FM::Matrix>>(sia);
				for (std::size_t i = 0; i < il.getN(); i++) {
					const auto& D_i = D.at(i);
					for (std::size_t j = 0; j < 3; j++) {
						for (std::size_t k = 0; k < 3; k++) {
							sum += ions.get_spin_length(i) * ions.get_spin_length(i) *
								ions.get_direction(i)[j] * D_i[3 * j + k] * ions.get_direction(i)[k];
						}
					}
				}
			}
			return sum;
		}
		inline double Zeenman_Term(FaustSpinSystemInit& sps) {
			double sum = 0.0;
			const auto& il = sps.getLattice();
			const auto& ions = sps.getIons();
			const auto& zeeman = sps.getZeenmanTerm();
			const auto ZTI = sps.getZeeman_Term_Init();
			const auto& zt = zeeman.get_Zeeman_Term();
			const auto& B = sps.getMagneticField();

			const Vector3D_Decart::Vector3D_Dec field(B[0], B[1], B[2]);
			if (ZTI == Zeeman_Term::Zeeman_Term_Init::constant) {
				const double g = std::get<double>(zt);
				for (std::size_t i = 0; i < il.getN(); ++i) {
					const auto spin = ions.get_spin_length(i) * ions.get_direction(i);
					sum += g * Vector3D_Decart::scalar_product(field, spin);
				}
			}
			else if (ZTI == Zeeman_Term::Zeeman_Term_Init::matrix) {
				const auto& g = std::get<std::vector<FM::Matrix>>(zt);
				for (std::size_t i = 0; i < il.getN(); ++i) {
					const auto spin = ions.get_spin_length(i) * ions.get_direction(i);
					sum += Vector3D_Decart::scalar_product(field, g.at(i) * spin);
				}
			}
			else {
				throw std::invalid_argument("Unknown Zeeman term mode");
			}
			return -sps.mu_B * sum;
		}
		inline Vector3D_Decart::Vector3D_Dec exchange_field(const std::variant<double, std::vector<FM::Matrix>>& exint,
			const ExchangeIntegral::ExchangeIntegralInit& mode, const InitIons::Ions& ions,
			const std::size_t& i, const std::size_t& j, const std::size_t& k)
		{
			Vector3D_Decart::Vector3D_Dec h_ex(0.0, 0.0, 0.0);
			const double Sj = ions.get_spin_length(j);
			if (mode ==
				ExchangeIntegral::ExchangeIntegralInit::constant) {
				const double J = std::get<double>(exint);
				h_ex = -ions.get_direction(j) * (J * Sj);
				return h_ex;
			}
			else {
				const auto& J =
					std::get<std::vector<FM::Matrix>>(exint);
				if (i < j) {
					h_ex = -(J[k] * ions.get_direction(j)) * Sj;
				}
				else {
					h_ex = -(
						FM::transpose(J[k])
						* ions.get_direction(j)
						) * Sj;
				}
				return h_ex;
			}
		}
		inline Vector3D_Decart::Vector3D_Dec anisotropic_field(const std::variant<double, std::vector<FM::Matrix>>& sinan,
			const Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init& mode, const InitIons::Ions& ions,
			const std::size_t& i,std::optional<Vector3D_Decart::Vector3D_Dec>ax) {
			Vector3D_Decart::Vector3D_Dec h_an(0.0, 0.0, 0.0);
			Vector3D_Decart::Vector3D_Dec default_direction(0.0, 0.0, 1.0);
			double h_temp=0;
			if (mode == Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init::constant) {
				const double D = std::get<double>(sinan);
				h_temp = -2 * D *Vector3D_Decart::scalar_product( ions.get_direction(i),ax.value_or(default_direction)) * ions.get_spin_length(i);
				h_an=ax.value_or(default_direction)*h_temp;
				return h_an;
			}
			else {
				const auto& D = std::get<std::vector<FM::Matrix>>(sinan);
				for (std::size_t k = 0; k < 3; ++k) {
					for (std::size_t a = 0; a < 3; ++a) {
						h_an[k] -= ions.get_direction(i)[a] * ions.get_spin_length(i)*(D.at(i)[3 * k + a] + D.at(i)[3 * a + k]);
					}
				}
				return  h_an;
			}
		}
		inline Vector3D_Decart::Vector3D_Dec Zeenman_field(const std::variant<double, std::vector<FM::Matrix>>& zeenman,
			const Zeeman_Term::Zeeman_Term_Init& mode,const Vector3D_Decart::Vector3D_Dec& B, const double mu_Bor,
			const std::size_t index)
		{
			Vector3D_Decart::Vector3D_Dec h_zee(0.0, 0.0, 0.0);
			if (mode == Zeeman_Term::Zeeman_Term_Init::constant) {
				const double g = std::get<double>(zeenman);
				h_zee = mu_Bor* g *B;
				return h_zee;
			}
			else {
				const auto& g = std::get<std::vector<FM::Matrix>>(zeenman).at(index);
				for (std::size_t k = 0; k < 3; ++k) {
					for (std::size_t a = 0; a < 3; ++a) {
						h_zee[k] +=mu_Bor*B[a]*g[3 * a + k];
					}
				}
				return h_zee;
			}
		}
		inline Vector3D_Decart::Vector3D_Dec Local_field(
			const FaustSpinSystemInit& sps, std::size_t i)
		{
			const auto& lattice = sps.getLattice();
			if (i >= lattice.getN()) {
				throw std::out_of_range("Spin index out of range");
			}

			const auto& ions = sps.getIons();
			Vector3D_Decart::Vector3D_Dec h(0.0, 0.0, 0.0);

			if (sps.exchange) {
				const auto& exchange = sps.getExchangeIntegral().get_exchange_integral();
				const auto mode = sps.getExchangeIntegralInit();
				const auto& indices = lattice.getNeighborIndices();
				const auto& mapping = lattice.getMatrixIndexBySlot();
				const std::size_t count = lattice.getNeighborCount();
				const std::size_t base = i * count;
				const auto first = mapping.begin() + base;

				for (std::size_t a = 0; a < count; ++a) {
					const auto j = static_cast<std::size_t>(indices[base + a]);
					const auto current = first + a;
					const std::size_t k = *current;

					// ѕериодические слоты могут ссылатьс€ на одну и ту же св€зь.
					if (j == i || std::find(first, current, k) != current) {
						continue;
					}

					h += exchange_field(exchange, mode, ions, i, j, k);
				}
			}

			if (sps.ion_anisotropy) {
				h += anisotropic_field(
					sps.getSingle_Ion_Anisotropy().get_Single_Ion_Anisotropy(),
					sps.getSingle_Ion_Anisotropy_Init(), ions, i,sps.anisotropy_direction);
			}

			if (sps.Zeeman) {
				h += Zeenman_field(
					sps.getZeenmanTerm().get_Zeeman_Term(),
					sps.getZeeman_Term_Init(), sps.getMagneticField(), sps.mu_B, i);
			}

			return h;
		}
	}

	inline double Hamiltonan(FaustSpinSystemInit& sps) {
		return(sps.exchange ? HamiltonianTermsAndMinAlgorithms::exchange_interaction_term(sps) : 0.0)
			+ (sps.ion_anisotropy ? HamiltonianTermsAndMinAlgorithms::single_ion_anisotropy_term(sps) : 0.0)
			+ (sps.Zeeman ? HamiltonianTermsAndMinAlgorithms::Zeenman_Term(sps) : 0.0);
	}
	inline InitIons::Ions Iterative_minimization_step(FaustSpinSystemInit& sps) {
		auto& ions = sps.getIons();
		const std::size_t count = sps.getLattice().getN();
		for (std::size_t i = 0; i < count; i++) {
			if (sps.ion_anisotropy == true) {

			}
			auto h =HamiltonianTermsAndMinAlgorithms::Local_field(sps, i);
			double h_norm = Vector3D_Decart::norm(h);

			if (h_norm > 1.0e-15) {
				ions.ions[i].set_direction(
					h * (1.0 / h_norm)
				);
			}
		}
		return ions;
	}
}

	
