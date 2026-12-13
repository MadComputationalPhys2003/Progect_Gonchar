#pragma once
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
namespace FaustSpin {
	using ::Dimension;
	using ::LatticeType;
}

namespace UrFaust {
	using ::Dimension;
	using ::LatticeType;
}