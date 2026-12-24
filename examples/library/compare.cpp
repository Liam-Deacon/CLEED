// The same as compare.c in C++11:
//
//   c++ -std=c++11 compare.cpp -I"$CLEED/include" -L"$CLEED/lib" -Wl,-rpath,"$CLEED/lib" -lcleed_core -lm -o compare
#include <cstdio>
#include <cleed_core.hpp>

int main(int argc, char *argv[]) {
  if (argc != 3) {
    std::fprintf(stderr, "usage: compare <experiment> <theory>\n");
    return 1;
  }
  try {
    const std::vector<cleed::Pair> pairs{{cleed::Curve::read(argv[1]), cleed::Curve::read(argv[2])}};
    cleed::Options options;
    options.shift_first = -5.0;  // all other options have their default values
    options.shift_last = 5.0;
    const auto result = cleed::rFactor(pairs, options);
    std::printf("Rp = %.4f, shift %.1f eV, range %.0f eV\n", result.value, result.shift, result.range);
  } catch (const std::exception &error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
  }
}
