//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 12/7/21.
//

#include <algorithm>
#include <iostream>
#include <filesystem>
#include <memory>

#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include <sdsl/config.hpp>
#include <sdsl/construct.hpp>

#include "rlcsa.h"

DEFINE_string(data, "", "Data file. (MANDATORY)");
DEFINE_bool(sais, true, "SE_SAIS or LIBDIVSUFSORT algorithm for Suffix Array construction.");

DEFINE_int32(min_f, 8, "Minimum factor parameter f (used to compute sampling).");
DEFINE_int32(max_f, 16, "Maximum factor parameter f (used to compute sampling).");

const std::string KEY_RLCSA = "rlcsa";
const std::string KEY_BWT_RUN_FIRST = std::string(sdsl::conf::KEY_BWT) + "_run_first";

void SetupCommonCounters(benchmark::State &t_state) {
  t_state.counters["n"] = 0;
  t_state.counters["r"] = 0;
  t_state.counters["s"] = 0;
  t_state.counters["r'"] = 0;
  t_state.counters["mr'"] = 0;
}

auto BM_BuildRLCSA = [](benchmark::State &t_state, sdsl::cache_config *t_config, const std::string &t_data_path) {
  auto n = std::filesystem::file_size(t_data_path) + 1;
  std::size_t r = 0;
  {
    sdsl::int_vector_buffer<> buf(sdsl::cache_file_name(KEY_BWT_RUN_FIRST, *t_config));
    r = buf.good() ? buf.size() : 0;
  }
  std::size_t factor = t_state.range(0);
  std::size_t s = 0 < factor && 0 < r ? std::max<std::size_t>(1, double(n) / r * factor / 8.0) : 32; // Sampling n

  auto output_filename = sdsl::cache_file_name(std::to_string(s) + "_" + KEY_RLCSA, *t_config);

  for (auto _ : t_state) {
    if (!std::filesystem::exists(output_filename + ".rlcsa.sa_samples")) {

      auto data = std::make_unique<CSA::uchar[]>(n);
      {
        std::ifstream input(t_data_path.c_str(), std::ios_base::binary);
        input.read((char *) data.get(), n - 1);
        input.close();

        std::replace(data.get(), data.get() + n - 1, 0, 2);
        data[n - 1] = 0;
      }

      auto rlcsa = std::make_unique<CSA::RLCSA>(data.get(), n, 32, s, 1, false);
      rlcsa->writeTo(output_filename);
    }
  }

  SetupCommonCounters(t_state);
  t_state.counters["n"] = n;
  t_state.counters["r"] = r;
  t_state.counters["s"] = s;
};

int main(int argc, char **argv) {
  gflags::SetUsageMessage("This program calculates the ri items for the given text.");
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_data.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  sdsl::construct_config().byte_algo_sa = FLAGS_sais
                                          ? sdsl::SE_SAIS
                                          : sdsl::LIBDIVSUFSORT; // or LIBDIVSUFSORT for less space-efficient but faster construction

  std::string data_path = FLAGS_data;
  sdsl::cache_config config(false, ".", sdsl::util::basename(FLAGS_data));

  benchmark::RegisterBenchmark("RLCSA", BM_BuildRLCSA, &config, data_path)
      ->DenseRange(FLAGS_min_f, FLAGS_max_f, 2);

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}