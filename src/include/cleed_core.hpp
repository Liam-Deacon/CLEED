/**
 * @file cleed_core.hpp
 * @brief The R factor of CLEED for C++11 and later. Everything is in this file, link the library cleed_core.
 */
/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef CLEED_CORE_HPP
#define CLEED_CORE_HPP

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cleed_core.h"

namespace cleed {

/** @brief All functions throw this if they fail, except std::bad_alloc from the vectors if there is not enough memory. */
class Error : public std::runtime_error {
public:
  explicit Error(int code, const std::string &about = "")
      : std::runtime_error(about + (about.empty() ? "" : ": ") + cleed_error_text(code)), code_(code) {}
  /** @brief One of the CLEED_ERROR_... values. */
  int code() const noexcept { return code_; }

private:
  int code_;
};

struct Pair;
struct Options;
inline cleed_rfactor_result rFactor(const std::vector<Pair> &pairs, const Options &options);

/** @brief One I(V) curve: energies in eV, in increasing order, with their intensities. */
struct Curve {
  std::vector<double> energy, intensity;

  Curve() = default;
  Curve(std::vector<double> energies, std::vector<double> intensities)
      : energy(std::move(energies)), intensity(std::move(intensities)) {}

  /** @brief Read a file with two columns. */
  static Curve read(const std::string &file) {
    cleed_curve c;
    const int rc = cleed_curve_read(&c, file.c_str());
    if (rc != CLEED_OK) throw Error(rc, file);
    struct Guard {
      cleed_curve *curve;
      ~Guard() { cleed_curve_free(curve); }
    } guard{&c};
    return Curve(std::vector<double>(c.energy, c.energy + c.n), std::vector<double>(c.intensity, c.intensity + c.n));
  }

  /** @brief The intensity on the straight line between two points. */
  double at(double e) const {
    const cleed_curve c = view();
    return cleed_curve_interp(&c, e);
  }

private:
  friend cleed_rfactor_result rFactor(const std::vector<Pair> &pairs, const Options &options);

  /* The curve for the functions in C, which do not change it. The memory belongs to the vectors. */
  cleed_curve view() const {
    if (energy.size() != intensity.size()) throw Error(CLEED_ERROR_CURVE, "energies and intensities");
    cleed_curve c;
    c.n = energy.size();
    c.energy = const_cast<double *>(energy.data());
    c.intensity = const_cast<double *>(intensity.data());
    return c;
  }
};

/** @brief The two curves of one beam. */
struct Pair {
  Curve experiment, theory;
  double weight;

  Pair(Curve measured, Curve calculated, double w = 1.0)
      : experiment(std::move(measured)), theory(std::move(calculated)), weight(w) {}
};

/** @brief The options of cleed_rfactor, with the default values. */
struct Options : cleed_rfactor_options {
  Options() { cleed_rfactor_defaults(this); }
};

/** @brief Compare calculated with measured curves, like crfac. */
inline cleed_rfactor_result rFactor(const std::vector<Pair> &pairs, const Options &options = Options()) {
  std::vector<cleed_curve> curves;
  std::vector<cleed_curve_pair> list;
  curves.reserve(2 * pairs.size());
  for (const Pair &pair : pairs) {
    curves.push_back(pair.experiment.view());
    curves.push_back(pair.theory.view());
    list.push_back(cleed_curve_pair{&curves[curves.size() - 2], &curves[curves.size() - 1], pair.weight});
  }

  cleed_rfactor_result result;
  const int rc = cleed_rfactor(list.data(), list.size(), &options, &result);
  if (rc != CLEED_OK) throw Error(rc);
  return result;
}

}  // namespace cleed

#endif  // CLEED_CORE_HPP
