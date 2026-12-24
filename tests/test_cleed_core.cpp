// The library cleed_core from C++: test_cleed_core_cpp theory.res type,vi,first,last,step,R,RR,shift,range ...
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>

#include "cleed_core.hpp"

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
  if (ok) return;
  std::cerr << "failed: " << what << "\n";
  failures++;
}

int errorOf(const std::function<void()> &f) {
  try {
    f();
  } catch (const cleed::Error &error) {
    check(std::string(error.what()).find(cleed_error_text(error.code())) != std::string::npos, "text of the error");
    return error.code();
  }
  return CLEED_OK;
}

// All beams of a result file of cleed_nsym
std::map<std::pair<int, int>, cleed::Curve> readBeams(const std::string &file) {
  std::map<std::pair<int, int>, cleed::Curve> beams;
  std::vector<std::pair<int, int>> names;
  std::ifstream stream(file);
  for (std::string line; std::getline(stream, line);) {
    std::istringstream words(line);
    std::string key;
    double energy, h, k, intensity;
    int number;
    if (line.compare(0, 4, "#bi ") == 0) {
      words >> key >> number >> h >> k;
      names.emplace_back(static_cast<int>(std::lround(h)), static_cast<int>(std::lround(k)));
    } else if (line[0] != '#') {
      words >> energy;
      for (const auto &name : names) {
        words >> intensity;
        beams[name].energy.push_back(energy);
        beams[name].intensity.push_back(intensity);
      }
    }
  }
  return beams;
}

}  // namespace

int main(int argc, char *argv[]) {
  const cleed::Curve line({10., 20., 30.}, {0., 5., 1.});
  check(line.at(15.) == 2.5 && line.at(0.) == 0. && line.at(99.) == 1., "interpolation");
  check(std::isnan(cleed::Curve().at(1.)), "empty curve");
  check(errorOf([] { cleed::Curve({1., 2.}, {3.}).at(1.); }) == CLEED_ERROR_CURVE, "different lengths");
  check(errorOf([] { cleed::Curve::read("missing.txt"); }) == CLEED_ERROR_FILE, "missing file");
  check(errorOf([] { cleed::rFactor({}); }) == CLEED_ERROR_ARGUMENT, "no pairs");
  check(errorOf([] { cleed::rFactor({cleed::Pair(cleed::Curve(), cleed::Curve())}); }) != CLEED_OK, "empty curves");
  check(errorOf([] {
          cleed::rFactor({cleed::Pair({{1., 2., 3.}, {1., 2., 1.}}, {{100., 200.}, {1., 2.}})});
        }) == CLEED_ERROR_OVERLAP, "no common energies");

  const cleed::Curve a({1., 2., 3., 4.}, {1., 5., 2., 3.}), b({1., 2., 3., 4.}, {2., 4., 3., 1.});
  double last = 0.;
  for (double weight : {0.01, 1., 100.}) {  // the second pair has a worse R factor than the first
    const double value = cleed::rFactor({cleed::Pair(a, a), cleed::Pair(a, b, weight)}).value;
    check(value > 1.2 * last, "weights");
    last = value;
  }

  auto beams = readBeams(argv[1]);
  cleed::Curve sum = beams.at({1, 1});
  for (std::size_t i = 0; i < sum.intensity.size(); i++) sum.intensity[i] += beams.at({2, -1}).intensity[i];
  std::vector<cleed::Pair> pairs{{cleed::Curve::read("nicu_11.smo2"), sum}};
  const std::map<std::string, std::pair<int, int>> files{
      {"nicu_10.fsm", {1, 0}}, {"nicu_01.fsm", {0, 1}}, {"nicu_02.fsm", {0, 2}}, {"nicu_20.fsm", {2, 0}}};
  for (const auto &file : files) pairs.emplace_back(cleed::Curve::read(file.first), beams.at(file.second));

  const std::map<std::string, int> types{
      {"rp", CLEED_RP}, {"r1", CLEED_R1}, {"r2", CLEED_R2}, {"rb", CLEED_RB}, {"rs", CLEED_RS}};
  int comparisons = 0;
  for (int i = 2; i < argc; i++) {
    std::string text(argv[i]), type = text.substr(0, 2);
    for (char &c : text) c = (c == ',') ? ' ' : c;
    std::istringstream words(text.substr(3));
    cleed::Options options;
    double value, error, shift, range;
    options.type = types.at(type);
    words >> options.vi >> options.shift_first >> options.shift_last >> options.shift_step >> value >> error >> shift >> range;
    check(static_cast<bool>(words), "arguments");
    const auto r = cleed::rFactor(pairs, options);
    std::cout << argv[i] << ": " << r.value << "\n";
    check(std::fabs(r.value - value) < 2e-6 && std::fabs(r.error - error) < 2e-6, "R factor " + text);
    check(std::fabs(r.shift - shift) < 0.006 && std::fabs(r.range - range) < 0.006 && r.curves == 5, "shift, range " + text);
    comparisons++;
  }
  std::cout << comparisons << " comparisons with crfac\n";
  return failures == 0 ? 0 : 1;
}
