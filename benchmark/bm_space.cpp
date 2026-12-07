//
// Space breakdown of the RLCSA for each sampling factor f (s = n/r * f/8), separating the inverse SA
// samples, which support display/extract but not locating.
//

#include <algorithm>
#include <iostream>
#include <memory>

#include <benchmark/benchmark.h>

#include <gflags/gflags.h>

#include <sdsl/config.hpp>
#include <sdsl/int_vector_buffer.hpp>

#include "rlcsa.h"

DEFINE_string(data_dir, "./", "Data directory.");
DEFINE_string(data_name, "data", "Data file basename.");

DEFINE_int32(min_f, 8, "Minimum factor parameter f (used to compute sampling).");
DEFINE_int32(max_f, 16, "Maximum factor parameter f (used to compute sampling).");

const std::string KEY_RLCSA = "rlcsa";
const std::string KEY_BWT_RUN_FIRST = std::string(sdsl::conf::KEY_BWT) + "_run_first";

int main(int argc, char *argv[]) {
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  sdsl::cache_config config(true, FLAGS_data_dir, FLAGS_data_name);
  std::size_t n = sdsl::int_vector_buffer<8>(sdsl::cache_file_name(sdsl::key_bwt_trait<8>::KEY_BWT, config)).size();
  std::size_t r = sdsl::int_vector_buffer<>(sdsl::cache_file_name(KEY_BWT_RUN_FIRST, config)).size();

  auto bm_space = [config, n, r](benchmark::State &t_state) {
    std::size_t factor = t_state.range(0);
    std::size_t s = std::max<std::size_t>(1, double(n) / r * factor / 8.0); // Same sampling as bm_locate

    auto filename = sdsl::cache_file_name(std::to_string(s) + "_" + KEY_RLCSA, config);
    if (!std::ifstream(filename + ".rlcsa.sa_samples")) {
      t_state.SkipWithError(("Missing index " + filename).c_str());
      return;
    }
    CSA::RLCSA rlcsa(filename);

    for (auto _ : t_state) {
    }

    double total = rlcsa.reportSize();
    double samples = rlcsa.getSASamples()->reportLocateSize();
    double inverse = rlcsa.getSASamples()->reportInverseSize();

    t_state.counters["n"] = n;
    t_state.counters["r"] = r;
    t_state.counters["s"] = s;
    t_state.counters["Size(bytes)"] = total;
    t_state.counters["Size_psi(bytes)"] = total - samples - inverse;
    t_state.counters["Size_samples(bytes)"] = samples;
    t_state.counters["Size_inverse_samples(bytes)"] = inverse;
    t_state.counters["Size_locate(bytes)"] = total - inverse;
    t_state.counters["Bits_x_Symbol"] = total * 8 / n;
    t_state.counters["Bits_x_Symbol_locate"] = (total - inverse) * 8 / n;
  };

  benchmark::RegisterBenchmark("RLCSA/space", bm_space)->DenseRange(FLAGS_min_f, FLAGS_max_f, 1)->Iterations(1);

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}
