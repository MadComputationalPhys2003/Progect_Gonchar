#pragma once

#include "Urfaust.h"

#include <optional>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include <filesystem>
#include <fstream>

namespace UrFaustSim {

    struct SimulationConfig {
        std::uint64_t lx{ 2 };
        std::uint64_t ly{ 1 };
        std::uint64_t lz{ 1 };

        UrFaust::Dimension dimension{
            UrFaust::Dimension::one
        };

        std::variant<double, std::vector<double>>
            spinLength{ 1.0 };

        InitIons::Ions::SpinLengthInit spinLengthMode{
            InitIons::Ions::SpinLengthInit::constant
        };

        std::variant<double, std::vector<FM::Matrix>>
            exchangeIntegral{ -1.0 };

        ExchangeIntegral::ExchangeIntegralInit exchangeMode{
            ExchangeIntegral::ExchangeIntegralInit::constant
        };

        InitIons::Ions::SpinDirectionInit initialization{
            InitIons::Ions::SpinDirectionInit::parallel
        };
        Vector3D_Decart::Vector3D_Dec parallelDirection{
         1.0, 0.0, 0.0
        };
        std::optional<int> directionSeed;
        std::string directionFile;

        double epsilon{ 1.0e-10 };
        std::size_t maxSweeps{ 1000 };
        std::filesystem::path outputDirectory{ "Output" };

        bool exportSpinTxt{ false };
        bool exportEnergyTxt{ false };
        bool exportResultTex{ false };

        std::filesystem::path texTemplatePath{
            "Latex templates/UrFaustResult.tex"
        };

        std::size_t texRowsPerPage{ 30 };

        // lx, ly and lz count conventional cells. In 1D no type is needed.
        std::optional<LatticeType> latticeType;

        std::uint64_t packedLx() const
        {
            std::uint64_t nodesPerCell = 1;
            if (latticeType == LatticeType::FCC) {
                nodesPerCell = 4;
            } else if (latticeType == LatticeType::honeycomb ||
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
        double energy{};

        std::vector<Vector3D_Decart::Vector3D_Dec>
            spinDirections;
    };

    struct SimulationResult {
        SimulationConfig config;
        std::vector<SimulationFrame> frames;

        std::size_t completedSweeps{};
        bool converged{};

        // Äëèíû ôèêñèðîâàíû âî âðåìÿ ðåëàêñàöèè.
        // Ïîýòîìó ñîõðàíÿåì èõ îäèí ðàç íà âåñü ðàñ÷¸ò.
        std::vector<double> spinLengths;
        std::vector<std::pair<std::size_t, std::size_t>> exchangePairs;
    };

    class Simulation {
    private:
        SimulationConfig config;

        std::size_t count;
        UrFaust::SpinSystem spinSystem;

        static std::size_t checkedProduct(
            std::size_t left,
            std::uint64_t right)
        {
            if (left == 0 || right == 0 ||
                right >
                std::numeric_limits<std::size_t>::max() / left) {
                throw std::invalid_argument(
                    "Lattice size is zero or exceeds the index range"
                );
            }

            return left * static_cast<std::size_t>(right);
        }

        static std::size_t spinCount(
            const SimulationConfig& value)
        {
            std::size_t result =
                checkedProduct(1, value.packedLx());

            result = checkedProduct(result, value.ly);

            return checkedProduct(result, value.lz);
        }

        static void validateLength(double value)
        {
            if (!std::isfinite(value) || value <= 0.0) {
                throw std::invalid_argument(
                    "Spin length must be finite and greater than zero"
                );
            }
        }

        static SimulationConfig validateConfig(
            SimulationConfig value)
        {
            // Íåàêòèâíûå ðàçìåðû ðàâíû åäèíèöå.
            // Àêòèâíûå ðàçìåðû >= 2 èñêëþ÷àþò ñâÿçè óçëà ñ ñîáîé.
            std::size_t neighbors = 0;
            switch (value.dimension) {
            case UrFaust::Dimension::one:
                if (value.lx < 2) {
                    throw std::invalid_argument(
                        "Lx must be at least 2"
                    );
                }

                value.ly = 1;
                value.lz = 1;
                value.latticeType.reset();
                neighbors = 2;
                break;

            case UrFaust::Dimension::two:
                if (value.lx < 2 || value.ly < 2) {
                    throw std::invalid_argument(
                        "Lx and Ly must be at least 2"
                    );
                }

                value.lz = 1;
                value.latticeType = value.latticeType.value_or(LatticeType::square);
                neighbors = value.latticeType == LatticeType::triangle ? 6 :
                            value.latticeType == LatticeType::honeycomb ? 3 : 4;
                break;

            case UrFaust::Dimension::three:
                if (value.lx < 2 ||
                    value.ly < 2 ||
                    value.lz < 2) {
                    throw std::invalid_argument(
                        "Lx, Ly and Lz must be at least 2"
                    );
                }
                value.latticeType = value.latticeType.value_or(LatticeType::simplecube);
                neighbors = value.latticeType == LatticeType::FCC ? 12 :
                            value.latticeType == LatticeType::BCC ? 8 : 6;
                break;

            default:
                throw std::invalid_argument(
                    "Unknown lattice dimension"
                );
            }

            const std::size_t n = spinCount(value);

            // Check neighbor-list size before allocating the lattice.
            checkedProduct(n, neighbors);

            switch (value.spinLengthMode) {
            case InitIons::Ions::SpinLengthInit::constant: {
                const double* length =
                    std::get_if<double>(&value.spinLength);

                if (length == nullptr) {
                    throw std::invalid_argument(
                        "Constant spin length requires one number"
                    );
                }

                validateLength(*length);
                break;
            }

            case InitIons::Ions::SpinLengthInit::different: {
                const std::vector<double>* lengths =
                    std::get_if<std::vector<double>>(
                        &value.spinLength
                    );

                if (lengths == nullptr ||
                    lengths->size() != n) {
                    throw std::invalid_argument(
                        "Different spin lengths require one value per ion"
                    );
                }

                for (double length : *lengths) {
                    validateLength(length);
                }
                break;
            }

            default:
                throw std::invalid_argument(
                    "Unknown spin length mode"
                );
            }

            switch (value.exchangeMode) {
            case ExchangeIntegral::ExchangeIntegralInit::constant: {
                const double* exchange =
                    std::get_if<double>(
                        &value.exchangeIntegral
                    );

                if (exchange == nullptr ||
                    !std::isfinite(*exchange)) {
                    throw std::invalid_argument(
                        "Constant exchange requires one finite number"
                    );
                }
                break;
            }

            case ExchangeIntegral::ExchangeIntegralInit::matrix: {
                const std::vector<FM::Matrix>* matrices =
                    std::get_if<std::vector<FM::Matrix>>(
                        &value.exchangeIntegral
                    );

                if (matrices == nullptr) {
                    throw std::invalid_argument("Matrix exchange requires a vector of matrices");
                }
                // SpinSystem checks the matrix count against its actual pairs.

                // Ðàçìåð 3x3 è êîíå÷íîñòü ýëåìåíòîâ
                // ïðîâåðÿåò ñåòòåð ExchangeIntegral.
                break;
            }

            default:
                throw std::invalid_argument(
                    "Unknown exchange mode"
                );
            }

            switch (value.initialization) {
            case InitIons::Ions::SpinDirectionInit::parallel: {
                const double length =
                    Vector3D_Decart::norm(value.parallelDirection);

                if (!std::isfinite(length) ||
                    std::abs(length - 1.0) > 1.0e-12) {
                    throw std::invalid_argument(
                        "Parallel direction must be a finite unit vector");
                }

                break;
            }
            case InitIons::Ions::SpinDirectionInit::random:
                if (value.directionSeed.has_value() &&
                    *value.directionSeed < 0) {
                    throw std::invalid_argument(
                        "Direction seed must be nonnegative");
                }
            break;

            case InitIons::Ions::SpinDirectionInit::file:
                if (value.directionFile.empty()) {
                    throw std::invalid_argument(
                        "Spin directions filename is empty"
                    );
                }
                break;

            default:
                throw std::invalid_argument(
                    "Unknown spin direction initialization"
                );
            }

            if (!std::isfinite(value.epsilon) ||
                value.epsilon <= 0.0) {
                throw std::invalid_argument(
                    "Epsilon must be finite and greater than zero"
                );
            }

            if (value.maxSweeps == 0) {
                throw std::invalid_argument(
                    "Maximum iterations must be greater than zero"
                );
            }

            return value;
        }

        static void validateEnergy(double energy)
        {
            if (!std::isfinite(energy)) {
                throw std::runtime_error(
                    "Simulation energy must be finite"
                );
            }
        }

        SimulationFrame captureFrame(
            std::size_t sweep,
            double energy) const
        {
            validateEnergy(energy);

            return SimulationFrame{
                sweep,
                energy,
                spinSystem.getSpinDirections()
            };
        }


    public:
        explicit Simulation(SimulationConfig value)
            : config(validateConfig(std::move(value))),
            count(spinCount(config)),
            spinSystem(
                config.packedLx(),
                config.ly,
                config.lz,
                0,
                0,
                0,
                config.spinLength,
                config.exchangeIntegral,
                config.spinLengthMode,
                config.initialization,
                config.exchangeMode,
                config.dimension,
                config.epsilon,
                config.latticeType.value_or(LatticeType::square),
                config.directionFile,
                config.directionSeed
            )
        {
            {
                if (config.initialization ==
                    InitIons::Ions::SpinDirectionInit::parallel) {
                    spinSystem.setParallelDirection(config.parallelDirection);
                }
            }
        }

        const SimulationConfig& getConfig() const
        {
            return config;
        }

        std::size_t getSpinCount() const
        {
            return count;
        }

        double getEnergy()
        {
            const double energy = UrFaust::Exchange_interaction_term(spinSystem);
            validateEnergy(energy);
            return energy;
        }
        std::vector<Vector3D_Decart::Vector3D_Dec>
            getSpinDirections() const
        {
            return spinSystem.getSpinDirections();
        }

        std::vector<double> getSpinLengths() const
        {
            if (const double* length =
                std::get_if<double>(
                    &config.spinLength
                )) {
                return std::vector<double>(
                    count,
                    *length
                );
            }

            return std::get<std::vector<double>>(
                config.spinLength
            );
        }

        SimulationResult run()
        {
            SimulationResult result;
            result.config = config;
            result.spinLengths = getSpinLengths();
            result.exchangePairs = spinSystem.getLattice().getUniquePairs();

            double previousEnergy = getEnergy();

            result.frames.push_back(
                captureFrame(0, previousEnergy)
            );

            for (std::size_t sweep = 0;
                sweep < config.maxSweeps;
                ++sweep) {

                UrFaust::Iterative_minimization_step(spinSystem);

                const double energy = getEnergy();
                result.completedSweeps = sweep + 1;

                result.frames.push_back(
                    captureFrame(result.completedSweeps, energy)
                );

                if (std::abs(energy - previousEnergy) < config.epsilon) {
                    result.converged = true;
                    break;
                }

                previousEnergy = energy;
            }

            return result;
        }
    };

};

