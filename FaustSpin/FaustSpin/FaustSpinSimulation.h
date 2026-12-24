#pragma once

#include "FaustSpin.h"
#include "Faust math/Quasiclassical_Hamiltonian.h"
#include "Faust math/Local_Field_Functions.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace FaustSpinSim {

    using Vector3 = Vector3D_Decart::Vector3D_Dec;
    using Interaction = std::variant<double, std::vector<FM::Matrix>>;
    using ExchangeMode = ExchangeIntegral::ExchangeIntegralInit;
    using AnisotropyMode = Single_Ion_Anisotropy::Single_Ion_Anisotropy_Init;
    using ZeemanMode = Zeeman_Term::Zeeman_Term_Init;
    using SpinLengthMode = InitIons::Ions::SpinLengthInit;
    using SpinDirectionMode = InitIons::Ions::SpinDirectionInit;

    struct SimulationConfig {
        std::uint64_t lx{ 2 };
        std::uint64_t ly{ 1 };
        std::uint64_t lz{ 1 };
        FaustSpin::Dimension dimension{ FaustSpin::Dimension::one };

        std::variant<double, std::vector<double>> spinLength{ 1.0 };
        SpinLengthMode spinLengthMode{ SpinLengthMode::constant };
        SpinDirectionMode initialization{ SpinDirectionMode::parallel };
        Vector3 parallelDirection{ 1.0, 0.0, 0.0 };
        std::optional<int> directionSeed;
        std::string directionFile;

        bool exchangeEnabled{ true };
        Interaction exchangeIntegral{ -1.0 };  // meV, in exchangePairs order
        ExchangeMode exchangeMode{ ExchangeMode::constant };

        bool anisotropyEnabled{ false };
        Interaction singleIonAnisotropy{ 0.0 };  // meV, in spinIndices order
        AnisotropyMode anisotropyMode{ AnisotropyMode::constant };
        std::optional<Vector3> anisotropyDirection;  // Unit axis, defaults to z.

        bool zeemanEnabled{ false };
        Interaction gFactor{ 2.0 };  // Dimensionless, in spinIndices order.
        ZeemanMode zeemanMode{ ZeemanMode::constant };
        Vector3 magneticField{ 0.0, 0.0, 0.0 };  // T

        double epsilon{ 1.0e-10 };  // Energy tolerance in meV.
        double directionTolerance{ 1.0e-7 };  // Chord length on the unit sphere.
        std::size_t maxSweeps{ 1000 };

        // When supplied, these directions override initialization, in lattice ion order.
        std::optional<std::vector<Vector3>> initialSpinDirections;

        // lx, ly and lz count conventional cells. In 1D no type is needed.
        std::optional<LatticeType> latticeType;

        std::uint64_t packedLx() const
        {
            std::uint64_t nodesPerCell = 1;
            if (latticeType == LatticeType::FCC) {
                nodesPerCell = 4;
            }
            else if (latticeType == LatticeType::honeycomb ||
                latticeType == LatticeType::BCC) {
                nodesPerCell = 2;
            }
            if (lx == 0 || lx > std::numeric_limits<std::uint64_t>::max() / nodesPerCell) {
                throw std::invalid_argument("Lx is zero or the lattice is too large");
            }
            return lx * nodesPerCell;
        }
    };

    struct SimulationFrame {
        std::size_t sweep{};
        double energy{};  // Total Hamiltonian in meV.
        std::vector<Vector3> spinDirections;
    };

    struct SimulationResult {
        SimulationConfig config;
        std::vector<SimulationFrame> frames;  // Initial state followed by completed sweeps.
        std::vector<std::size_t> spinIndices;
        std::vector<double> spinLengths;
        // In matrix mode, exchangeIntegral[k] acts from j to i for exchangePairs[k] = (i, j).
        std::vector<std::pair<std::size_t, std::size_t>> exchangePairs;
        double bohrMagneton{};  // meV/T
        std::size_t completedSweeps{};
        bool converged{};

        Vector3 spinVector(std::size_t frameIndex, std::size_t ionIndex) const
        {
            return spinLengths.at(ionIndex) * frames.at(frameIndex).spinDirections.at(ionIndex);
        }
    };

    namespace detail {

        inline bool finite(const Vector3& value)
        {
            return std::isfinite(value[0]) && std::isfinite(value[1]) && std::isfinite(value[2]);
        }

    } // namespace detail

    class Simulation {
    private:
        SimulationConfig config_;
        FaustSpin::FaustSpinSystemInit system_;
        Vector3 anisotropyAxis_;
        std::vector<Vector3> zeemanFields_;

        static std::size_t checkedProduct(std::size_t left, std::uint64_t right)
        {
            if (right == 0 || right > std::numeric_limits<std::size_t>::max() / left) {
                throw std::invalid_argument("Lattice extent is zero or the lattice is too large");
            }
            return left * static_cast<std::size_t>(right);
        }

        static SimulationConfig validateConfig(SimulationConfig config)
        {
            std::size_t neighbors = 0;
            switch (config.dimension) {
            case FaustSpin::Dimension::one:
                config.ly = 1;
                config.lz = 1;
                config.latticeType.reset();
                neighbors = 2;
                break;
            case FaustSpin::Dimension::two:
                config.lz = 1;
                config.latticeType = config.latticeType.value_or(LatticeType::square);
                neighbors = config.latticeType == LatticeType::triangle ? 6 :
                    config.latticeType == LatticeType::honeycomb ? 3 : 4;
                break;
            case FaustSpin::Dimension::three:
                config.latticeType = config.latticeType.value_or(LatticeType::simplecube);
                neighbors = config.latticeType == LatticeType::FCC ? 12 :
                    config.latticeType == LatticeType::BCC ? 8 : 6;
                break;
            default:
                throw std::invalid_argument("Unknown lattice dimension");
            }
            const std::size_t count =
                checkedProduct(checkedProduct(checkedProduct(1, config.packedLx()), config.ly), config.lz);
            checkedProduct(count, neighbors);
            if (config.initialSpinDirections && config.initialSpinDirections->size() != count) {
                throw std::invalid_argument("Expected one initial spin direction per ion");
            }

            if (!std::isfinite(config.epsilon) || config.epsilon <= 0.0 ||
                !std::isfinite(config.directionTolerance) || config.directionTolerance <= 0.0 ||
                config.maxSweeps == 0) {
                throw std::invalid_argument("Tolerances and maximum sweeps must be positive");
            }
            if (!detail::finite(config.magneticField)) {
                throw std::invalid_argument("Magnetic field must be finite");
            }
            switch (config.initialization) {
            case SpinDirectionMode::parallel:
            case SpinDirectionMode::random:
            case SpinDirectionMode::file:
                break;
            default:
                throw std::invalid_argument("Unknown spin direction initialization");
            }
            return config;
        }

        void prepareZeemanFields()
        {
            if (!config_.zeemanEnabled) {
                return;
            }
            if (const auto* g = std::get_if<double>(&config_.gFactor)) {
                zeemanFields_.push_back((system_.mu_B * *g) * config_.magneticField);
                return;
            }
            const auto& tensors = std::get<std::vector<FM::Matrix>>(config_.gFactor);
            zeemanFields_.reserve(tensors.size());
            for (const auto& tensor : tensors) {
                Vector3 field{ 0.0, 0.0, 0.0 };
                // Components of mu_B G^T B, with the same G as in the Hamiltonian.
                for (std::size_t column = 0; column < 3; ++column) {
                    for (std::size_t row = 0; row < 3; ++row) {
                        field[column] += tensor[3 * row + column] * config_.magneticField[row];
                    }
                }
                zeemanFields_.push_back(system_.mu_B * field);
            }
        }

        Vector3 linearField(std::size_t i) const
        {
            Vector3 field{ 0.0, 0.0, 0.0 };
            if (!zeemanFields_.empty()) {
                field = zeemanFields_[zeemanFields_.size() == 1 ? 0 : i];
            }
            if (!config_.exchangeEnabled) {
                return field;
            }

            const auto& lattice = system_.getLattice();
            const auto& neighbors = lattice.getNeighborIndices();
            const auto& pairsBySlot = lattice.getMatrixIndexBySlot();
            const std::size_t neighborCount = lattice.getNeighborCount();
            const std::size_t firstSlot = i * neighborCount;
            const auto firstPair = pairsBySlot.begin() + firstSlot;
            for (std::size_t offset = 0; offset < neighborCount; ++offset) {
                const std::size_t j = static_cast<std::size_t>(neighbors[firstSlot + offset]);
                const auto pair = firstPair + offset;
                // With periodic boundaries, multiple neighbor slots can name the same bond.
                if (j != i && std::find(firstPair, pair, *pair) == pair) {
                    field += LFF::exchange_field(
                        config_.exchangeIntegral, config_.exchangeMode, system_.getIons(), i, j, *pair);
                }
            }
            return field;
        }

        double energyChange(std::size_t i, const Vector3& field, const Vector3& difference,
            const Vector3& sum) const
        {
            using Vector3D_Decart::scalar_product;
            double change = -scalar_product(field, difference);
            if (config_.anisotropyEnabled) {
                if (const auto* D = std::get_if<double>(&config_.singleIonAnisotropy)) {
                    change += *D * scalar_product(difference, anisotropyAxis_) *
                        scalar_product(sum, anisotropyAxis_);
                }
                else {
                    const auto& D_i = std::get<std::vector<FM::Matrix>>(config_.singleIonAnisotropy)[i];
                    change += 0.5 * scalar_product(difference, D_i * sum) +
                        0.5 * scalar_product(sum, D_i * difference);
                }
            }
            if (!std::isfinite(change)) {
                throw std::runtime_error("Local energy change must be finite");
            }
            return change;
        }

        double minimizationSweep()
        {
            auto& ions = system_.getIons().ions;
            double largestChange = 0.0;
            for (std::size_t i = 0; i < ions.size(); ++i) {
                auto& ion = ions[i];
                const auto& direction = ion.get_direction();
                const double spinLength = ion.get_ion_spin_length();
                const auto field = linearField(i);
                auto localField = field;
                if (config_.anisotropyEnabled) {
                    localField += LFF::anisotropic_field(
                        config_.singleIonAnisotropy, config_.anisotropyMode,
                        system_.getIons(), i, config_.anisotropyDirection);
                }
                if (!detail::finite(localField)) {
                    throw std::runtime_error("Local effective field must be finite");
                }
                const double fieldScale =
                    std::max({ std::abs(localField[0]), std::abs(localField[1]), std::abs(localField[2]) });
                if (fieldScale == 0.0) {
                    continue;
                }
                const auto candidate = Vector3D_Decart::normalize(
                    Vector3{ localField[0] / fieldScale, localField[1] / fieldScale, localField[2] / fieldScale });
                const auto difference = candidate - direction;
                // energyChange accounts for anisotropy separately from the linear field.
                const double change =
                    energyChange(i, field, spinLength * difference, spinLength * (candidate + direction));
                if (change < 0.0) {
                    largestChange = std::max(largestChange, Vector3D_Decart::norm(difference));
                    ion.set_direction(candidate);
                }
            }
            return largestChange;
        }

        void restoreDirections(const std::vector<Vector3>& directions)
        {
            auto& ions = system_.getIons().ions;
            for (std::size_t i = 0; i < ions.size(); ++i) {
                ions[i].set_direction(directions[i]);
            }
        }

    public:
        explicit Simulation(SimulationConfig config)
            : config_(validateConfig(std::move(config))),
            system_(config_.packedLx(), config_.ly, config_.lz, 0, 0, 0,
                config_.spinLength, config_.exchangeIntegral,
                config_.singleIonAnisotropy, config_.gFactor,
                config_.spinLengthMode,
                config_.initialSpinDirections ? SpinDirectionMode::parallel : config_.initialization,
                config_.exchangeMode,
                config_.anisotropyMode, config_.zeemanMode, config_.magneticField,
                config_.dimension, config_.epsilon,
                config_.latticeType.value_or(LatticeType::square),
                config_.exchangeEnabled, config_.anisotropyEnabled, config_.zeemanEnabled,
                config_.directionFile, config_.directionSeed, config_.anisotropyDirection),
            anisotropyAxis_(config_.anisotropyDirection.value_or(Vector3{ 0.0, 0.0, 1.0 }))
        {
            if (config_.initialSpinDirections) {
                restoreDirections(*config_.initialSpinDirections);
            }
            else if (config_.initialization == SpinDirectionMode::parallel) {
                system_.setParallelDirection(config_.parallelDirection);
            }
            prepareZeemanFields();
        }

        const SimulationConfig& getConfig() const
        {
            return config_;
        }

        std::size_t getSpinCount() const
        {
            return system_.getLattice().getN();
        }

        double getEnergy()
        {
            const double energy = FaustSpin::Hamiltonan(system_);
            if (!std::isfinite(energy)) {
                throw std::runtime_error("Simulation energy must be finite");
            }
            return energy;
        }

        std::vector<Vector3> getSpinDirections() const
        {
            return system_.getSpinDirections();
        }

        std::vector<double> getSpinLengths() const
        {
            std::vector<double> lengths;
            lengths.reserve(getSpinCount());
            for (const auto& ion : system_.getIons().ions) {
                lengths.push_back(ion.get_ion_spin_length());
            }
            return lengths;
        }

        // Each run starts from the current state and counts its own sweeps from zero.
        SimulationResult run()
        {
            SimulationResult result;
            result.config = config_;
            result.spinIndices.resize(getSpinCount());
            std::iota(result.spinIndices.begin(), result.spinIndices.end(), std::size_t{ 0 });
            result.spinLengths = getSpinLengths();
            result.exchangePairs = system_.getLattice().getUniquePairs();
            result.bohrMagneton = system_.mu_B;
            result.frames.push_back({ 0, getEnergy(), getSpinDirections() });

            for (std::size_t sweep = 0; sweep < config_.maxSweeps; ++sweep) {
                const auto& previous = result.frames.back();
                try {
                    const double directionChange = minimizationSweep();
                    const double energy = getEnergy();
                    const bool converged = directionChange <= config_.directionTolerance &&
                        std::abs(previous.energy - energy) <= config_.epsilon;
                    if (energy > previous.energy) {
                        // The full energy can round differently from the local increments.
                        restoreDirections(previous.spinDirections);
                        result.converged = converged;
                        break;
                    }
                    result.frames.push_back({ sweep + 1, energy, getSpinDirections() });
                    result.completedSweeps = sweep + 1;
                    result.converged = converged;
                    if (converged) {
                        break;
                    }
                }
                catch (...) {
                    restoreDirections(result.frames.back().spinDirections);
                    throw;
                }
            }
            return result;
        }
    };

} // namespace FaustSpinSim
