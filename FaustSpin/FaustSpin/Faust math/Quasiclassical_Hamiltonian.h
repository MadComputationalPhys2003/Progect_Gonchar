#pragma once
#include"../FaustSpin.h"

namespace QH {
	inline double exchange_interaction_term(FaustSpin::FaustSpinSystemInit& sps)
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
	inline double single_ion_anisotropy_term(FaustSpin::FaustSpinSystemInit& sps) {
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
	inline double Zeenman_Term(FaustSpin::FaustSpinSystemInit& sps) {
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
}
