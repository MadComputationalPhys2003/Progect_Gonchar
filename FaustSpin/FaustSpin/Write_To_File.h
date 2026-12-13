#pragma once
//Ai generated! I hate writting funrions like these! Everything other in FaustSpin is not AI!
#include "Subprograms/Urfaust.h"
#include "FaustSpinSimulation.h"
#include "Additional calculus/Angles.h"
#include "Additional calculus/CurvesPart1.h"
#include "Additional calculus/IonMagnetMoment.h"

#include <algorithm>
#include <array>
#include <string_view>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <numbers>
#include <optional>
#include <ostream>
#include <cmath>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include <stdexcept>

namespace WriteFileUrFaust {

    inline const char* dimension_name(UrFaust::Dimension mode)
    {
        switch (mode) {
        case UrFaust::Dimension::one:   return "1D";
        case UrFaust::Dimension::two:   return "2D";
        case UrFaust::Dimension::three: return "3D";
        default:
            throw std::invalid_argument("Unknown dimension");
        }
    }

    inline const char* spin_length_mode_name(
        InitIons::Ions::SpinLengthInit mode)
    {
        switch (mode) {
        case InitIons::Ions::SpinLengthInit::constant:
            return "constant";

        case InitIons::Ions::SpinLengthInit::different:
            return "different";

        default:
            throw std::invalid_argument("Unknown spin length mode");
        }
    }

    inline const char* spin_direction_mode_name(
        InitIons::Ions::SpinDirectionInit mode)
    {
        switch (mode) {
        case InitIons::Ions::SpinDirectionInit::parallel:
            return "parallel";

        case InitIons::Ions::SpinDirectionInit::random:
            return "random";

        case InitIons::Ions::SpinDirectionInit::file:
            return "file";

        default:
            throw std::invalid_argument("Unknown spin direction mode");
        }
    }

    inline const char* exchange_mode_name(
        ExchangeIntegral::ExchangeIntegralInit mode)
    {
        switch (mode) {
        case ExchangeIntegral::ExchangeIntegralInit::constant:
            return "constant";

        case ExchangeIntegral::ExchangeIntegralInit::matrix:
            return "matrix";

        default:
            throw std::invalid_argument("Unknown exchange mode");
        }
    }

    inline std::ofstream open_txt_file(
        const std::filesystem::path& filename,
        std::ios::openmode mode = std::ios::trunc)
    {
        if (!filename.parent_path().empty()) {
            std::filesystem::create_directories(
                filename.parent_path()
            );
        }

        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(filename, std::ios::out | mode);
        output.imbue(std::locale::classic());

        output << std::setprecision(
            std::numeric_limits<double>::max_digits10
        );

        return output;
    }

    inline const char* lattice_type_name(
        Dimension dimension, std::optional<LatticeType> latticeType)
    {
        if (dimension == Dimension::one) {
            return "Chain";
        }
        switch (latticeType.value_or(dimension == Dimension::two
                    ? LatticeType::square : LatticeType::simplecube)) {
        case LatticeType::square:     return "Square";
        case LatticeType::triangle:   return "Triangular";
        case LatticeType::honeycomb:  return "Honeycomb";
        case LatticeType::simplecube: return "Simple cubic";
        case LatticeType::BCC:        return "BCC";
        case LatticeType::FCC:        return "FCC";
        }
        throw std::invalid_argument("Unknown lattice type");
    }

    inline void write_parameters_txt(
        std::ostream& output,
        UrFaust::Dimension dimension,
        std::uint64_t lx,
        std::uint64_t ly,
        std::uint64_t lz,
        InitIons::Ions::SpinLengthInit spinLengthMode,
        InitIons::Ions::SpinDirectionInit spinDirectionMode,
        ExchangeIntegral::ExchangeIntegralInit exchangeMode,
        double epsilon,
        std::optional<LatticeType> latticeType = std::nullopt)
    {
        output
            << "#dimension: "
            << dimension_name(dimension) << '\n'
            << "#Lattice type: " << lattice_type_name(dimension, latticeType) << '\n'

            << "#Lx,Ly,Lz: "
            << lx << ' ' << ly << ' ' << lz << '\n'

            << "#Spin length mode: "
            << spin_length_mode_name(spinLengthMode) << '\n'

            << "#Spin direction mode: "
            << spin_direction_mode_name(spinDirectionMode) << '\n'

            << "#Exchange Integral mode: "
            << exchange_mode_name(exchangeMode) << '\n'

            << "#Energy Error: "
            << epsilon << "\n\n";
    }

    inline void write_spin_txt(
        std::ostream& output,
        std::size_t index,
        std::size_t iteration,
        double spinLength,
        const Vector3D_Decart::Vector3D_Dec& direction)
    {
        output
            << iteration << ' '
            << index << ' '
            << spinLength << ' '
            << direction[0] << ' '
            << direction[1] << ' '
            << direction[2] << '\n';
    }

    inline void write_energy_txt(
        std::ostream& output,
        std::size_t iteration,
        double energy)
    {
        output
            << iteration << ' '
            << energy << '\n';
    }

    inline std::string tex_number(double value)
    {
        if (!std::isfinite(value)) {
            throw std::invalid_argument(
                "Cannot export a non-finite number"
            );
        }

        std::ostringstream text;
        text.imbue(std::locale::classic());
        text << std::setprecision(6) << value;

        const std::string number = text.str();
        const std::size_t position = number.find_first_of("eE");

        if (position == std::string::npos) {
            return number;
        }

        return "$" + number.substr(0, position) +
            "\\times 10^{" +
            std::to_string(std::stoi(number.substr(position + 1))) +
            "}$";
    }

    template <typename ResultType>
    inline void write_result_parameters_txt(
        std::ostream& output,
        const ResultType& result)
    {
        const auto& config = result.config;

        write_parameters_txt(
            output, config.dimension,
            config.lx, config.ly, config.lz,
            config.spinLengthMode,
            config.initialization,
            config.exchangeMode,
            config.epsilon,
            config.latticeType
        );
    }

    template <typename ResultType>
    inline void write_exchange_txt(
        std::ostream& output,
        const ResultType& result)
    {
        const auto& config = result.config;

        output.imbue(std::locale::classic());
        output << std::setprecision(
            std::numeric_limits<double>::max_digits10
        );

        write_result_parameters_txt(output, result);

        if (config.exchangeMode ==
            ExchangeIntegral::ExchangeIntegralInit::constant) {
            const double value =
                std::get<double>(config.exchangeIntegral);

            output << "# Constant isotropic exchange: J = "
                << value << "\n# Matrix J*I:\n";

            for (std::size_t row = 0; row < 3; ++row) {
                for (std::size_t column = 0; column < 3; ++column) {
                    if (column != 0) {
                        output << ' ';
                    }

                    output << std::setw(24)
                        << (row == column ? value : 0.0);
                }
                output << '\n';
            }
            return;
        }

        if (config.exchangeMode !=
            ExchangeIntegral::ExchangeIntegralInit::matrix) {
            throw std::invalid_argument("Unknown exchange mode");
        }

        const auto& matrices =
            std::get<std::vector<FM::Matrix>>(
                config.exchangeIntegral
            );

        const auto& pairs = result.exchangePairs;

        if (matrices.size() != pairs.size()) {
            throw std::invalid_argument("Exchange matrix count mismatch");
        }

        for (std::size_t index = 0; index < matrices.size(); ++index) {
            const FM::Matrix& matrix = matrices[index];

            if (matrix.get_rows() != 3 || matrix.get_cols() != 3) {
                throw std::invalid_argument("Exchange matrix must be 3x3");
            }

            output << "# Matrix " << index
                << ": i=" << pairs[index].first
                << " j=" << pairs[index].second << '\n';

            for (std::size_t row = 0; row < 3; ++row) {
                for (std::size_t column = 0; column < 3; ++column) {
                    if (column != 0) {
                        output << ' ';
                    }

                    output << std::setw(24)
                        << matrix[3 * row + column];
                }
                output << '\n';
            }
            output << '\n';
        }
    }

    template <typename ResultType>
    inline void write_all_txt(
        const ResultType& result,
        const std::filesystem::path& directory)
    {
        if (result.frames.empty()) {
            throw std::invalid_argument("No simulation results");
        }

        for (const auto& frame : result.frames) {
            if (frame.spinDirections.size() != result.spinLengths.size()) {
                throw std::invalid_argument("Spin count mismatch");
            }
        }

        std::ofstream spinOutput =
            open_txt_file(directory / "spin.txt");

        std::ofstream energyOutput =
            open_txt_file(directory / "energy.txt");

        std::ofstream exchangeOutput =
            open_txt_file(directory / "exchange_integrals.txt");

        write_result_parameters_txt(spinOutput, result);
        write_result_parameters_txt(energyOutput, result);

        spinOutput << "Iteration index spinlength nx ny nz\n";
        energyOutput << "Iteration Energy\n";

        for (const auto& frame : result.frames) {
            for (std::size_t i = 0; i < frame.spinDirections.size(); ++i) {
                write_spin_txt(
                    spinOutput, i, frame.sweep,
                    result.spinLengths[i],
                    frame.spinDirections[i]
                );
            }

            write_energy_txt(
                energyOutput, frame.sweep, frame.energy
            );
        }

        write_exchange_txt(exchangeOutput, result);

        spinOutput.close();
        energyOutput.close();
        exchangeOutput.close();
    }


}
namespace WriteFileUrFaust {

    template <typename ResultType>
    inline void write_result_tex(
        const ResultType& result,
        const std::filesystem::path& templatePath,
        const std::filesystem::path& outputPath,
        std::size_t rowsPerPage = 30)
    {
        std::ifstream input(
            templatePath,
            std::ios::in | std::ios::binary
        );

        if (!input) {
            throw std::runtime_error("Cannot open TeX template");
        }

        input.exceptions(std::ios::badbit);

        if (std::filesystem::exists(outputPath) &&
            std::filesystem::equivalent(templatePath, outputPath)) {
            throw std::invalid_argument(
                "TeX template and output must be different files"
            );
        }

        for (const auto& frame : result.frames) {
            if (frame.spinDirections.size() != result.spinLengths.size()) {
                throw std::invalid_argument(
                    "Spin directions and lengths have different sizes"
                );
            }
        }

        if (!outputPath.parent_path().empty()) {
            std::filesystem::create_directories(
                outputPath.parent_path()
            );
        }

        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);

        output.open(
            outputPath,
            std::ios::out | std::ios::trunc | std::ios::binary
        );

        output.imbue(std::locale::classic());

        const auto& config = result.config;
        std::string line;
        int stage = 0;

        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }

            const std::size_t first =
                line.find_first_not_of(" \t");

            const std::size_t last =
                line.find_last_not_of(" \t");

            const std::string marker =
                first == std::string::npos
                ? std::string{}
            : line.substr(first, last - first + 1);

            if (marker == "% URFAUST_PARAMETERS") {
                if (stage != 0) {
                    throw std::runtime_error(
                        "Wrong TeX template marker order"
                    );
                }

                output
                    << "Dimension: "
                    << dimension_name(config.dimension)
                    << "\\par\n"
                    << "Lattice type: " << lattice_type_name(config.dimension, config.latticeType)
                    << "\\par\n"

                    << "\\[\n"
                    << "L_x = " << config.lx << ",\\qquad "
                    << "L_y = " << config.ly << ",\\qquad "
                    << "L_z = " << config.lz
                    << "\n\\]\n"

                    << "Spin length mode: "
                    << spin_length_mode_name(config.spinLengthMode)
                    << "\\par\n"

                    << "Spin direction mode: "
                    << spin_direction_mode_name(config.initialization)
                    << "\\par\n"

                    << "Exchange Integral mode: "
                    << exchange_mode_name(config.exchangeMode)
                    << "\\par\n"

                    << "Energy Error: "
                    << tex_number(config.epsilon)
                    << "\\par\n";

                stage = 1;
            }
            else if (marker == "% URFAUST_SPIN_ROWS") {
                if (stage != 1) {
                    throw std::runtime_error(
                        "Wrong TeX template marker order"
                    );
                }

                std::size_t rows = 0;

                for (const auto& frame : result.frames) {
                    for (std::size_t i = 0;
                        i < frame.spinDirections.size();
                        ++i) {

                        if (rowsPerPage != 0 && rows == rowsPerPage) {
                            output << "\\pagebreak\n";
                            rows = 0;
                        }

                        const auto& n = frame.spinDirections[i];

                        output
                            << frame.sweep << " & "
                            << i << " & "
                            << tex_number(result.spinLengths[i]) << " & "
                            << tex_number(n[0]) << " & "
                            << tex_number(n[1]) << " & "
                            << tex_number(n[2])
                            << " \\\\ \\hline\n";

                        ++rows;
                    }
                }

                stage = 2;
            }
            else if (marker == "% URFAUST_ENERGY_ROWS") {
                if (stage != 2) {
                    throw std::runtime_error(
                        "Wrong TeX template marker order"
                    );
                }

                std::size_t rows = 0;

                for (const auto& frame : result.frames) {
                    if (rowsPerPage != 0 && rows == rowsPerPage) {
                        output << "\\pagebreak\n";
                        rows = 0;
                    }

                    output
                        << frame.sweep << " & "
                        << tex_number(frame.energy)
                        << " \\\\ \\hline\n";

                    ++rows;
                }

                stage = 3;
            }
            else {
                output << line << '\n';
            }
        }

        if (!input.eof()) {
            throw std::runtime_error("Cannot read TeX template");
        }

        if (stage != 3) {
            throw std::runtime_error(
                "TeX template must contain all three URFAUST markers"
            );
        }

        output.close();
    }

}
namespace WriteFileFaustSpinSimulation {
    enum class ResultFrames { None = 0, Last, All };

    namespace detail {

        enum class Format { txt, tex, commented_txt };

        inline const char* dimension_name(FaustSpin::Dimension dimension)
        {
            switch (dimension) {
            case FaustSpin::Dimension::one:   return "1D";
            case FaustSpin::Dimension::two:   return "2D";
            case FaustSpin::Dimension::three: return "3D";
            }
            throw std::invalid_argument("Unknown FaustSpin dimension");
        }

        template <typename ResultType>
        inline void validate_result(const ResultType& result)
        {
            const std::size_t count = result.spinLengths.size();
            if (result.frames.empty() || count == 0) {
                throw std::invalid_argument("No FaustSpin results");
            }
            if (result.spinIndices.size() != count) {
                throw std::invalid_argument("Spin index and length counts differ");
            }
            for (const auto& frame : result.frames) {
                if (frame.spinDirections.size() != count) {
                    throw std::invalid_argument("Spin direction and length counts differ");
                }
            }

            const auto check = [](const auto& interaction, std::size_t expected) {
                if (const auto* matrices = std::get_if<std::vector<FM::Matrix>>(&interaction)) {
                    if (matrices->size() != expected) {
                        throw std::invalid_argument("Interaction matrix count mismatch");
                    }
                    for (const auto& matrix : *matrices) {
                        if (matrix.get_rows() != 3 || matrix.get_cols() != 3) {
                            throw std::invalid_argument("Interaction matrix must be 3x3");
                        }
                    }
                }
                };

            check(result.config.exchangeIntegral, result.exchangePairs.size());
            check(result.config.singleIonAnisotropy, count);
            check(result.config.gFactor, count);
        }

        inline void write_number(std::ostream& output, double value, Format format)
        {
            if (format == Format::tex) {
                output << WriteFileUrFaust::tex_number(value);
            }
            else {
                output << value;
            }
        }

        template <typename IndexLabel>
        inline void write_interaction(
            std::ostream& output, const char* title, bool enabled,
            const FaustSpinSim::Interaction& interaction, const char* indexHeader,
            IndexLabel indexLabel, Format format)
        {
            const bool tex = format == Format::tex;
            const char* end = tex ? "\\par\n" : "\n";
            const char* prefix = format == Format::commented_txt ? "# " : "";
            const auto* scalar = std::get_if<double>(&interaction);

            if (tex) {
                output << "\n\\par\\medskip\\noindent\\textbf{" << title << "}\\par\n";
            }
            else {
                output << "\n# " << title << '\n';
            }

            output << prefix << (enabled ? "Enabled" : "Disabled")
                << ", " << (scalar ? "constant" : "matrix") << " mode" << end;

            if (scalar) {
                output << prefix << "Value: ";
                write_number(output, *scalar, format);
                output << end;
                return;
            }

            const auto& matrices = std::get<std::vector<FM::Matrix>>(interaction);
            const char* separator = tex ? " & " : " ";
            const char* rowEnd = tex ? " \\\\ \\hline\n" : "\n";

            if (tex) {
                output << "\\begin{longtable}{|c|c|r|r|r|}\n\\hline\n";
            }
            else {
                output << "# ";
            }
            output << indexHeader << separator << "Row"
                << separator << "Col0" << separator << "Col1" << separator << "Col2"
                << rowEnd;
            if (tex) {
                output << "\\endhead\n";
            }

            for (std::size_t k = 0; k < matrices.size(); ++k) {
                const auto index = indexLabel(k);
                for (std::size_t row = 0; row < 3; ++row) {
                    output << prefix << index << separator << row;
                    for (std::size_t column = 0; column < 3; ++column) {
                        output << separator;
                        write_number(output, matrices[k][3 * row + column], format);
                    }
                    output << rowEnd;
                }
            }
            if (tex) {
                output << "\\end{longtable}\n";
            }
        }

        template <typename ResultType>
        inline void write_parameters(
            std::ostream& output, const ResultType& result, Format format)
        {
            const auto& config = result.config;
            const bool tex = format == Format::tex;
            const char* end = tex ? "\\par\n" : "\n";
            const char* prefix = format == Format::commented_txt ? "# " : "";

            output << prefix << "Dimension: " << dimension_name(config.dimension) << end
                << prefix << "Lattice type: "
                << WriteFileUrFaust::lattice_type_name(config.dimension, config.latticeType) << end;
            if (tex) {
                output << "\\[\n"
                    << "L_x = " << config.lx << ",\\qquad "
                    << "L_y = " << config.ly << ",\\qquad "
                    << "L_z = " << config.lz << "\n\\]\n";
            }
            else {
                output << prefix << "Lx Ly Lz: " << config.lx << ' ' << config.ly
                    << ' ' << config.lz << '\n';
            }

            output << prefix << "Spin length mode: "
                << WriteFileUrFaust::spin_length_mode_name(config.spinLengthMode) << end
                << prefix << "Spin direction mode: "
                << WriteFileUrFaust::spin_direction_mode_name(config.initialization) << end
                << prefix << "Energy unit: meV" << end
                << prefix << "Completed sweeps: " << result.completedSweeps << end
                << prefix << "Converged: " << (result.converged ? "yes" : "no") << end;

            const auto number = [&](const char* label, double value) {
                output << prefix << label;
                write_number(output, value, format);
                output << end;
                };
            const auto vector = [&](const char* label, const FaustSpinSim::Vector3& value) {
                output << prefix << label << '(';
                write_number(output, value[0], format);
                output << ", ";
                write_number(output, value[1], format);
                output << ", ";
                write_number(output, value[2], format);
                output << ')' << end;
                };

            number("Energy tolerance (meV): ", config.epsilon);
            number("Direction tolerance: ", config.directionTolerance);
            number("Bohr magneton (meV/T): ", result.bohrMagneton);
            vector("Magnetic field B (T): ", config.magneticField);

            if (std::holds_alternative<double>(config.singleIonAnisotropy)) {
                vector("Anisotropy axis: ", config.anisotropyDirection.value_or(
                    FaustSpinSim::Vector3{ 0.0, 0.0, 1.0 }));
            }

            const auto pairIndex = [&](std::size_t k) {
                const auto& [i, j] = result.exchangePairs[k];
                return "(" + std::to_string(i) + "," + std::to_string(j) + ")";
                };
            const auto ionIndex = [&](std::size_t k) {
                return result.spinIndices[k];
                };

            write_interaction(output, "Exchange J (meV)", config.exchangeEnabled,
                config.exchangeIntegral, "Pair (i,j)", pairIndex, format);
            write_interaction(output, "Single-ion anisotropy D (meV)", config.anisotropyEnabled,
                config.singleIonAnisotropy, "Ion", ionIndex, format);
            write_interaction(output, "Zeeman g-factor or G tensor", config.zeemanEnabled,
                config.gFactor, "Ion", ionIndex, format);
        }

        enum class MomentReport { ions, total };

        inline std::pair<std::size_t, std::size_t> moment_frame_range(
            const FaustSpinSim::SimulationResult& result,
            std::optional<std::size_t> frameIndex)
        {
            if (result.frames.empty()) {
                throw std::invalid_argument("No FaustSpin results");
            }
            if (!frameIndex) {
                return { 0, result.frames.size() };
            }
            if (*frameIndex >= result.frames.size()) {
                throw std::out_of_range("Magnetic moment frame index is out of range");
            }
            return { *frameIndex, *frameIndex + 1 };
        }

        inline void write_commented_parameters(
            std::ostream& output, const FaustSpinSim::SimulationResult& result)
        {
            write_parameters(output, result, Format::commented_txt);

            const auto& config = result.config;
            output << "\n# Maximum sweeps: " << config.maxSweeps << '\n'
                << "# Initial directions override: "
                << (config.initialSpinDirections ? "yes" : "no") << '\n';
            if (config.directionSeed) {
                output << "# Configured direction seed: " << *config.directionSeed << '\n';
            }

            output << "# Ion SpinLength InitialNx InitialNy InitialNz\n";
            const auto& initialDirections = result.frames.front().spinDirections;
            for (std::size_t i = 0; i < result.spinIndices.size(); ++i) {
                const auto& direction = initialDirections[i];
                output << "# " << result.spinIndices[i] << ' ' << result.spinLengths[i]
                    << ' ' << direction[0] << ' ' << direction[1] << ' ' << direction[2] << '\n';
            }
        }

        inline void write_magnetic_moment_table(
            std::ostream& output, const FaustSpinSim::SimulationResult& result,
            std::pair<std::size_t, std::size_t> frameRange, MomentReport report)
        {
            const bool perIon = report == MomentReport::ions;
            output << "\n# Frame is the zero-based index in the saved history.\n"
                << "# Frame Sweep" << (perIon ? " Ion" : "")
                << " MuX_meV_per_T MuY_meV_per_T MuZ_meV_per_T\n";

            const auto writeMoment = [&](const FaustSpinSim::Vector3& moment) {
                output << moment[0] << ' ' << moment[1] << ' ' << moment[2] << '\n';
                };
            const auto [begin, end] = frameRange;
            for (std::size_t frameIndex = begin; frameIndex < end; ++frameIndex) {
                const auto sweep = result.frames[frameIndex].sweep;
                if (perIon) {
                    for (std::size_t i = 0; i < result.spinIndices.size(); ++i) {
                        output << frameIndex << ' ' << sweep << ' ' << result.spinIndices[i] << ' ';
                        writeMoment(IonMagneticMoment::ion_magnetic_moment(result, frameIndex, i));
                    }
                }
                else {
                    output << frameIndex << ' ' << sweep << ' ';
                    writeMoment(IonMagneticMoment::total_magnetic_moment(result, frameIndex));
                }
            }
        }

        inline void write_magnetic_moments_txt(
            const FaustSpinSim::SimulationResult& result, const std::filesystem::path& filename,
            std::pair<std::size_t, std::size_t> frameRange, MomentReport report)
        {
            auto output = WriteFileUrFaust::open_txt_file(filename);
            output << (report == MomentReport::ions ? "# FaustSpin single-ion magnetic moments\n"
                : "# FaustSpin total magnetic moment\n");
            write_commented_parameters(output, result);
            write_magnetic_moment_table(output, result, frameRange, report);
            output.close();
        }

        using CurvePoints = std::vector<std::pair<double, double>>;

        inline std::size_t validate_spin_direction_scan(
            const FaustSpinSim::SimulationResult& result, std::size_t ionIndex,
            std::size_t axis, double minimum, double maximum, std::uint64_t pointCount)
        {
            if (axis > 2) {
                throw std::invalid_argument("Spin direction axis must be 0 (x), 1 (y), or 2 (z)");
            }
            if (ionIndex >= result.spinIndices.size()) {
                throw std::out_of_range("Spin direction ion index is out of range");
            }
            if (!std::isfinite(maximum - minimum) || minimum > maximum) {
                throw std::invalid_argument("Scan bounds must be finite and ordered");
            }
            if (pointCount < 2) {
                throw std::invalid_argument("A spin direction scan requires at least two points");
            }
            if (pointCount >= CurvePoints{}.max_size()) {
                throw std::length_error("Too many spin direction scan points");
            }
            validate_result(result);
            return static_cast<std::size_t>(pointCount);
        }

        inline void validate_spin_direction_points(CurvePoints& points, std::size_t pointCount)
        {
            // CurvesPart1 currently allocates one extra, unfilled pair after the scan.
            if (points.size() == pointCount + 1 && points.back() == CurvePoints::value_type{}) {
                points.pop_back();
            }
            if (points.size() != pointCount) {
                throw std::runtime_error("Unexpected number of spin direction curve points");
            }
            for (const auto& [x, direction] : points) {
                if (!std::isfinite(x) || !std::isfinite(direction)) {
                    throw std::runtime_error("Spin direction curve contains a non-finite point");
                }
            }
        }

        inline std::ofstream open_spin_direction_curve_txt(
            const std::filesystem::path& filename, const FaustSpinSim::SimulationResult& result,
            std::string_view variable, std::size_t ionIndex, std::size_t pointCount)
        {
            auto output = WriteFileUrFaust::open_txt_file(filename);
            output << "# FaustSpin spin direction versus " << variable
                << "\n# Reference simulation settings\n";
            write_commented_parameters(output, result);
            output << "\n# Field scan settings\n"
                << "# Zeeman term: enabled\n"
                << "# Ion: " << result.spinIndices[ionIndex] << '\n'
                << "# Points: " << pointCount << '\n';
            return output;
        }

        inline void write_spin_direction_curve_rows(
            std::ostream& output, std::string_view xColumn, std::size_t axis,
            const CurvePoints& points)
        {
            constexpr std::array directionColumns{ "nx", "ny", "nz" };
            output << "\n# " << xColumn << ' ' << directionColumns[axis] << '\n';
            for (const auto& [x, direction] : points) {
                output << x << ' ' << direction << '\n';
            }
        }

    } // namespace detail

    inline void write_ion_magnetic_moment_txt(
        const FaustSpinSim::SimulationResult& result, const std::filesystem::path& filename,
        std::optional<std::size_t> frameIndex = std::nullopt)
    {
        const auto frameRange = detail::moment_frame_range(result, frameIndex);
        detail::validate_result(result);
        detail::write_magnetic_moments_txt(result, filename, frameRange, detail::MomentReport::ions);
    }

    inline void write_total_magnetic_moment_txt(
        const FaustSpinSim::SimulationResult& result, const std::filesystem::path& filename,
        std::optional<std::size_t> frameIndex = std::nullopt)
    {
        const auto frameRange = detail::moment_frame_range(result, frameIndex);
        detail::validate_result(result);
        detail::write_magnetic_moments_txt(result, filename, frameRange, detail::MomentReport::total);
    }

    inline void write_spin_direction_vs_B_direction_txt(
        const FaustSpinSim::SimulationResult& result, const std::filesystem::path& filename,
        std::size_t ionIndex, std::size_t axis, std::size_t angleFlag,
        double angleMax, double angleMin, double otherAngle, std::uint64_t pointCount)
    {
        const auto count = detail::validate_spin_direction_scan(
            result, ionIndex, axis, angleMin, angleMax, pointCount);
        if (angleFlag > 1 || !std::isfinite(otherAngle)) {
            throw std::invalid_argument("Invalid field angle flag or fixed angle");
        }
        const double fieldMagnitude = Vector3D_Decart::norm(result.config.magneticField);
        if (!std::isfinite(fieldMagnitude)) {
            throw std::invalid_argument("Field magnitude must be finite");
        }

        auto points = Curves1::spin_direction_vs_B_direction(
            result, ionIndex, axis, angleFlag, angleMax, angleMin, otherAngle, pointCount);
        detail::validate_spin_direction_points(points, count);

        auto output = detail::open_spin_direction_curve_txt(
            filename, result, "field direction", ionIndex, count);
        const bool scanTheta = angleFlag == 0;
        output << "# Fixed field magnitude (T): " << fieldMagnitude << '\n'
            << (scanTheta ? "# Fixed phi (rad): " : "# Fixed theta (rad): ") << otherAngle << '\n';
        detail::write_spin_direction_curve_rows(output, scanTheta ? "theta_rad" : "phi_rad", axis, points);
        output.close();
    }

    inline void write_spin_direction_vs_B_module_txt(
        const FaustSpinSim::SimulationResult& result, const std::filesystem::path& filename,
        std::size_t ionIndex, std::size_t axis, const FaustSpinSim::Vector3& fieldDirection,
        double BMax, double BMin, std::uint64_t pointCount)
    {
        const auto count = detail::validate_spin_direction_scan(
            result, ionIndex, axis, BMin, BMax, pointCount);
        auto points = Curves1::spin_direction_vs_B_module(
            result, ionIndex, axis, fieldDirection, BMax, BMin, pointCount);
        detail::validate_spin_direction_points(points, count);

        auto output = detail::open_spin_direction_curve_txt(
            filename, result, "B along a fixed direction", ionIndex, count);
        const double norm = Vector3D_Decart::norm(fieldDirection);
        output << "# Fixed unit field direction: (" << fieldDirection[0] / norm << ", "
            << fieldDirection[1] / norm << ", " << fieldDirection[2] / norm << ")\n"
            << "# Field vector at each point: B_T times the fixed unit field direction\n";
        detail::write_spin_direction_curve_rows(output, "B_T", axis, points);
        output.close();
    }
    inline void write_total_magnetic_moment_direction_vs_B_direction_txt(
        const FaustSpinSim::SimulationResult& result,
        const std::filesystem::path& filename,
        std::size_t axis, std::size_t angleFlag,
        double angleMax, double angleMin, double fixedAngle,
        std::uint64_t pointCount)
    {
        if (axis > 2 || angleFlag > 1) {
            throw std::invalid_argument("Invalid axis or angle flag");
        }
        if (pointCount < 2 || pointCount >= detail::CurvePoints{}.max_size()) {
            throw std::invalid_argument("Invalid point count");
        }
        if (angleMin > angleMax || !std::isfinite(angleMax - angleMin)
            || !std::isfinite(fixedAngle)) {
            throw std::invalid_argument("Invalid scan angles");
        }

        detail::validate_result(result);
        const double fieldMagnitude = Vector3D_Decart::norm(result.config.magneticField);
        if (!std::isfinite(fieldMagnitude)) {
            throw std::invalid_argument("Field magnitude must be finite");
        }

        auto points = Curves1::total_magnetic_moment_direction_vs_B_direction(
            result, axis, angleFlag, angleMax, angleMin, fixedAngle, pointCount);
        detail::validate_spin_direction_points(points, static_cast<std::size_t>(pointCount));

        auto output = WriteFileUrFaust::open_txt_file(filename);
        output << "# Total magnetic moment component versus field direction\n"
            << "# Reference simulation settings\n";
        detail::write_commented_parameters(output, result);
        output << "\n# Field scan: Zeeman term enabled\n"
            << "# Fixed field magnitude (T): " << fieldMagnitude << '\n'
            << (angleFlag == 0 ? "# Fixed phi (rad): " : "# Fixed theta (rad): ")
            << fixedAngle << '\n';

        constexpr std::array columns{ "MuX_meV_per_T", "MuY_meV_per_T", "MuZ_meV_per_T" };
        output << "\n# " << (angleFlag == 0 ? "theta_rad" : "phi_rad")
            << ' ' << columns[axis] << '\n';
        for (const auto& [angle, moment] : points) {
            output << angle << ' ' << moment << '\n';
        }
        output.close();
    }
    inline void write_total_magnetic_moment_direction_vs_B_module_txt(
        const FaustSpinSim::SimulationResult& result,
        const std::filesystem::path& filename,
        std::size_t axis, double BMax, double BMin,
        const FaustSpinSim::Vector3& fieldDirection, std::uint64_t pointCount)
    {
        if (axis > 2) {
            throw std::invalid_argument("Invalid moment axis");
        }
        if (pointCount < 2 || pointCount >= detail::CurvePoints{}.max_size()) {
            throw std::invalid_argument("Invalid point count");
        }
        if (BMin > BMax || !std::isfinite(BMax - BMin)) {
            throw std::invalid_argument("Invalid field bounds");
        }

        const double norm = Vector3D_Decart::norm(fieldDirection);
        if (!std::isfinite(norm) || norm == 0.0) {
            throw std::invalid_argument("Field direction must be finite and nonzero");
        }

        detail::validate_result(result);
        auto points = Curves1::total_magnetic_moment_direction_vs_B_module(
            result, axis, BMax, BMin, fieldDirection, pointCount);
        detail::validate_spin_direction_points(points, static_cast<std::size_t>(pointCount));

        auto output = WriteFileUrFaust::open_txt_file(filename);
        output << "# Total magnetic moment component versus B\n"
            << "# Reference simulation settings\n";
        detail::write_commented_parameters(output, result);
        output << "\n# Field scan: Zeeman term enabled\n"
            << "# Fixed unit field direction: (" << fieldDirection[0] / norm << ", "
            << fieldDirection[1] / norm << ", " << fieldDirection[2] / norm << ")\n"
            << "# Field vector: B_T times the fixed unit field direction\n";

        constexpr std::array columns{ "MuX_meV_per_T", "MuY_meV_per_T", "MuZ_meV_per_T" };
        output << "\n# B_T " << columns[axis] << '\n';
        for (const auto& [field, moment] : points) {
            output << field << ' ' << moment << '\n';
        }
        output.close();
    }
    inline void write_total_magnetic_moment_module_vs_B_module_txt(
        const FaustSpinSim::SimulationResult& result,
        const std::filesystem::path& filename,
        double BMax, double BMin,
        const FaustSpinSim::Vector3& fieldDirection, std::uint64_t pointCount)
    {
        if (pointCount < 2 || pointCount >= detail::CurvePoints{}.max_size()) {
            throw std::invalid_argument("Invalid point count");
        }
        if (BMin > BMax || !std::isfinite(BMax - BMin)) {
            throw std::invalid_argument("Invalid field bounds");
        }

        const double norm = Vector3D_Decart::norm(fieldDirection);
        if (!std::isfinite(norm) || norm == 0.0) {
            throw std::invalid_argument("Field direction must be finite and nonzero");
        }

        detail::validate_result(result);
        auto points = Curves1::total_magnetic_moment_module_vs_B_module(
            result, BMax, BMin, pointCount, fieldDirection);
        detail::validate_spin_direction_points(points, static_cast<std::size_t>(pointCount));

        auto output = WriteFileUrFaust::open_txt_file(filename);
        output << "# Total magnetic moment magnitude versus B\n"
            << "# Reference simulation settings\n";
        detail::write_commented_parameters(output, result);
        output << "\n# Field scan: Zeeman term enabled\n"
            << "# Fixed unit field direction: (" << fieldDirection[0] / norm << ", "
            << fieldDirection[1] / norm << ", " << fieldDirection[2] / norm << ")\n"
            << "# Field vector: B_T times the fixed unit field direction\n"
            << "\n# B_T MuAbs_meV_per_T\n";

        for (const auto& [field, moment] : points) {
            output << field << ' ' << moment << '\n';
        }
        output.close();
    }
    inline void write_hysteresis_txt(
        const FaustSpinSim::SimulationResult& result,
        const std::filesystem::path& filename,
        double BMax, double BMin,
        const FaustSpinSim::Vector3& fieldDirection, std::uint64_t pointCount)
    {
        detail::validate_result(result);
        const auto points = Curves1::hysteresis(
            result, BMax, BMin, fieldDirection, pointCount);

        const double norm = std::hypot(
            fieldDirection[0], fieldDirection[1], fieldDirection[2]);

        auto output = WriteFileUrFaust::open_txt_file(filename);
        output << "# Magnetic hysteresis\n"
            << "# Reference simulation settings\n";
        detail::write_commented_parameters(output, result);
        output << "\n# Starting configuration: last frame of the reference simulation\n"
            << "# Fixed unit field direction: (" << fieldDirection[0] / norm << ", "
            << fieldDirection[1] / norm << ", " << fieldDirection[2] / norm << ")\n"
            << "# Scan order: BMax -> BMin -> BMax\n"
            << "# Points per branch: " << pointCount << '\n'
            << "\n# B_T MuParallel_meV_per_T\n";

        for (const auto& [field, moment] : points) {
            output << field << ' ' << moment << '\n';
        }
        output.close();
    }
    template <typename ResultType>
    inline void write_all_txt(
        const ResultType& result, const std::filesystem::path& directory)
    {
        detail::validate_result(result);

        auto spins = WriteFileUrFaust::open_txt_file(directory / "spin.txt");
        auto energy = WriteFileUrFaust::open_txt_file(directory / "energy.txt");
        auto parameters = WriteFileUrFaust::open_txt_file(directory / "parameters.txt");

        spins << "Iteration Index SpinLength nx ny nz\n";
        energy << "Iteration Energy_meV\n";

        for (const auto& frame : result.frames) {
            for (std::size_t i = 0; i < result.spinIndices.size(); ++i) {
                WriteFileUrFaust::write_spin_txt(
                    spins, result.spinIndices[i], frame.sweep,
                    result.spinLengths[i], frame.spinDirections[i]);
            }
            WriteFileUrFaust::write_energy_txt(energy, frame.sweep, frame.energy);
        }
        detail::write_parameters(parameters, result, detail::Format::txt);

        spins.close();
        energy.close();
        parameters.close();
    }

    inline void write_all_txt(
        const FaustSpinSim::SimulationResult& result, const std::filesystem::path& directory,
        std::optional<std::size_t> momentFrameIndex = std::nullopt)
    {
        const auto frameRange = detail::moment_frame_range(result, momentFrameIndex);
        write_all_txt<FaustSpinSim::SimulationResult>(result, directory);
        detail::write_magnetic_moments_txt(result, directory / "ion_magnetic_moments.txt",
            frameRange, detail::MomentReport::ions);
        detail::write_magnetic_moments_txt(result, directory / "total_magnetic_moment.txt",
            frameRange, detail::MomentReport::total);
    }

    inline void write_all_txt(
        const FaustSpinSim::SimulationResult& result,
        const std::filesystem::path& directory,
        ResultFrames ionMomentFrames, ResultFrames totalMomentFrames, ResultFrames angleFrames)
    {
        write_all_txt<FaustSpinSim::SimulationResult>(result, directory);
        if (ionMomentFrames == ResultFrames::None &&
            totalMomentFrames == ResultFrames::None &&
            angleFrames == ResultFrames::None) {
            return;
        }

        auto output = WriteFileUrFaust::open_txt_file(directory / "parameters.txt", std::ios::app);
        output << "\n# Additional Calculus\n";
        const auto frameRange = [&](ResultFrames mode) {
            const std::size_t end = result.frames.size();
            return std::pair{ mode == ResultFrames::Last ? end - 1 : std::size_t{0}, end };
            };

        if (ionMomentFrames != ResultFrames::None) {
            output << "\n# Single Ion Magnetic Moments\n";
            detail::write_magnetic_moment_table(output, result, frameRange(ionMomentFrames),
                detail::MomentReport::ions);
        }
        if (totalMomentFrames != ResultFrames::None) {
            output << "\n# Total Magnetic Moment\n";
            detail::write_magnetic_moment_table(output, result, frameRange(totalMomentFrames),
                detail::MomentReport::total);
        }
        if (angleFrames != ResultFrames::None) {
            output << "\n# Angles Between Ions\n"
                << "# Frame Sweep IonI IonJ Angle_deg\n";
            constexpr double toDegrees = 180.0 / std::numbers::pi;
            const auto [begin, end] = frameRange(angleFrames);
            for (std::size_t frame = begin; frame < end; ++frame) {
                const auto angles = Angless::angles_between_ions_single_frame(result, frame);
                for (std::size_t k = 0; k < angles.size(); ++k) {
                    const auto& [i, j] = result.exchangePairs[k];
                    output << frame << ' ' << result.frames[frame].sweep << ' '
                        << result.spinIndices[i] << ' ' << result.spinIndices[j] << ' '
                        << angles[k] * toDegrees << '\n';
                }
            }
        }
        output.close();
    }

    template <typename ResultType>
    inline void write_result_tex(
        const ResultType& result, const std::filesystem::path& templatePath,
        const std::filesystem::path& outputPath, std::size_t rowsPerPage = 30)
    {
        detail::validate_result(result);

        std::ifstream input(templatePath, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Cannot open TeX template");
        }
        if (std::filesystem::exists(outputPath) &&
            std::filesystem::equivalent(templatePath, outputPath)) {
            throw std::invalid_argument("TeX template and output must be different files");
        }

        constexpr std::array<std::string_view, 3> markers{
            "% URFAUST_PARAMETERS",
            "% URFAUST_SPIN_ROWS",
            "% URFAUST_ENERGY_ROWS"
        };
        std::array<std::size_t, markers.size()> positions{};
        std::vector<std::string> lines;
        std::size_t stage = 0;

        for (std::string line; std::getline(input, line);) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            const auto first = line.find_first_not_of(" \t");
            const auto last = line.find_last_not_of(" \t");
            if (first != std::string::npos) {
                const auto text = std::string_view(line).substr(first, last - first + 1);
                if (std::find(markers.begin(), markers.end(), text) != markers.end()) {
                    if (stage == markers.size() || text != markers[stage]) {
                        throw std::runtime_error("Wrong TeX template marker order");
                    }
                    positions[stage++] = lines.size();
                }
            }
            lines.push_back(std::move(line));
        }
        if (input.bad() || !input.eof()) {
            throw std::runtime_error("Cannot read TeX template");
        }
        if (stage != markers.size()) {
            throw std::runtime_error("TeX template must contain all three URFAUST markers");
        }
        input.close();

        auto output = WriteFileUrFaust::open_txt_file(outputPath);
        const auto pageBreak = [&](std::size_t& rows) {
            if (rowsPerPage != 0 && rows == rowsPerPage) {
                output << "\\pagebreak\n";
                rows = 0;
            }
            ++rows;
            };

        for (std::size_t line = 0; line < lines.size(); ++line) {
            if (line == positions[0]) {
                detail::write_parameters(output, result, detail::Format::tex);
            }
            else if (line == positions[1]) {
                std::size_t rows = 0;
                for (const auto& frame : result.frames) {
                    for (std::size_t i = 0; i < result.spinIndices.size(); ++i) {
                        pageBreak(rows);
                        const auto& n = frame.spinDirections[i];
                        output << frame.sweep << " & " << result.spinIndices[i] << " & "
                            << WriteFileUrFaust::tex_number(result.spinLengths[i]) << " & "
                            << WriteFileUrFaust::tex_number(n[0]) << " & "
                            << WriteFileUrFaust::tex_number(n[1]) << " & "
                            << WriteFileUrFaust::tex_number(n[2]) << " \\\\ \\hline\n";
                    }
                }
            }
            else if (line == positions[2]) {
                std::size_t rows = 0;
                for (const auto& frame : result.frames) {
                    pageBreak(rows);
                    output << frame.sweep << " & " << WriteFileUrFaust::tex_number(frame.energy)
                        << " \\\\ \\hline\n";
                }
            }
            else {
                output << lines[line] << '\n';
            }
        }
        output.close();
    }

} // namespace WriteFileFaustSpinSimulation
