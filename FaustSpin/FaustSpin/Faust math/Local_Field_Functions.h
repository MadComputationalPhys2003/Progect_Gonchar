#pragma once
#include "Vector3D_Decart.h"
#include "../Lattice_Headers.h"
#include "../Neighbor_Headers.h"
#include "../Initialisation Headers/IonFaust.h"
#include "../Initialisation Headers/Faust_Exchange_Integral.h"
#include"../Initialisation Headers/Faust_Single_Ion_Anisotropy.h"
#include"../Initialisation Headers/Faust_Zeeman_Term.h"
#include"../FaustSpin.h"
#include<random>
#include <variant>
#include<numbers>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <utility>
#include <vector>

namespace LFF {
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
		const std::size_t& i, std::optional<Vector3D_Decart::Vector3D_Dec>ax) {
		Vector3D_Decart::Vector3D_Dec h_an(0.0, 0.0, 0.0);
		Vector3D_Decart::Vector3D_Dec default_direction(0.0, 0.0, 1.0);
		double h_temp = 0;
		if (mode == Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init::constant) {
			const double D = std::get<double>(sinan);
			h_temp = -2 * D * Vector3D_Decart::scalar_product(ions.get_direction(i), ax.value_or(default_direction)) * ions.get_spin_length(i);
			h_an = ax.value_or(default_direction) * h_temp;
			return h_an;
		}
		else {
			const auto& D = std::get<std::vector<FM::Matrix>>(sinan);
			for (std::size_t k = 0; k < 3; ++k) {
				for (std::size_t a = 0; a < 3; ++a) {
					h_an[k] -= ions.get_direction(i)[a] * ions.get_spin_length(i) * (D.at(i)[3 * k + a] + D.at(i)[3 * a + k]);
				}
			}
			return  h_an;
		}
	}
	inline Vector3D_Decart::Vector3D_Dec Zeenman_field(const std::variant<double, std::vector<FM::Matrix>>& zeenman,
		const Zeeman_Term::Zeeman_Term_Init& mode, const Vector3D_Decart::Vector3D_Dec& B, const double mu_Bor,
		const std::size_t index)
	{
		Vector3D_Decart::Vector3D_Dec h_zee(0.0, 0.0, 0.0);
		if (mode == Zeeman_Term::Zeeman_Term_Init::constant) {
			const double g = std::get<double>(zeenman);
			h_zee = mu_Bor * g * B;
			return h_zee;
		}
		else {
			const auto& g = std::get<std::vector<FM::Matrix>>(zeenman).at(index);
			for (std::size_t k = 0; k < 3; ++k) {
				for (std::size_t a = 0; a < 3; ++a) {
					h_zee[k] += mu_Bor * B[a] * g[3 * a + k];
				}
			}
			return h_zee;
		}
	}
	inline Vector3D_Decart::Vector3D_Dec Local_field(
		const FaustSpin::FaustSpinSystemInit& sps, std::size_t i)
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

				// Периодические слоты могут ссылаться на одну и ту же связь.
				if (j == i || std::find(first, current, k) != current) {
					continue;
				}

				h += exchange_field(exchange, mode, ions, i, j, k);
			}
		}

		if (sps.ion_anisotropy) {
			h += anisotropic_field(
				sps.getSingle_Ion_Anisotropy().get_Single_Ion_Anisotropy(),
				sps.getSingle_Ion_Anisotropy_Init(), ions, i, sps.anisotropy_direction);
		}

		if (sps.Zeeman) {
			h += Zeenman_field(
				sps.getZeenmanTerm().get_Zeeman_Term(),
				sps.getZeeman_Term_Init(), sps.getMagneticField(), sps.mu_B, i);
		}

		return h;
	}
}
