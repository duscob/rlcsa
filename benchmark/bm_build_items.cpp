//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 12/7/21.
//

#include <iostream>
#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include <sdsl/config.hpp>
#include <sdsl/construct.hpp>

#include "rlcsa.h"

DEFINE_string(data, "", "Data file. (MANDATORY)");
DEFINE_bool(rebuild, false, "Rebuild all the items.");
DEFINE_bool(sais, true, "SE_SAIS or LIBDIVSUFSORT algorithm for Suffix Array construction.");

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
  std::size_t r = 0;
  {
    sdsl::int_vector_buffer<> buf(sdsl::cache_file_name(KEY_BWT_RUN_FIRST, *t_config));
    r = buf.size();
  }

  CSA::uchar *data = nullptr;
  CSA::usint size = 0;
  {
    std::ifstream input(t_data_path.c_str(), std::ios_base::binary);
    size = CSA::fileSize(input) + 1;
    data = new CSA::uchar[size];
    input.read((char *) data, size - 1);
    input.close();

    std::replace(data, data + size - 1, 0, 2);
    data[size - 1] = 0;
  }

  std::size_t factor = t_state.range(0);
  std::size_t s = 0 < factor ? double(size) / r * factor / 8.0 : 32; // Sampling size

  CSA::RLCSA *rlcsa = nullptr;
  for (auto _: t_state) {
    if (rlcsa != nullptr)
      delete rlcsa;

    rlcsa = new CSA::RLCSA(data, size, 32, s, 1, false);
  }

  delete[] data;

  auto output_filename = sdsl::cache_file_name(std::to_string(s) + "_" + KEY_RLCSA, *t_config);

  if (rlcsa != nullptr) {
    rlcsa->writeTo(output_filename);

    delete rlcsa;
  }

  SetupCommonCounters(t_state);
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

  if (!sdsl::cache_file_exists("16_" + KEY_RLCSA, config) || FLAGS_rebuild) {
    benchmark::RegisterBenchmark("BuildRLCSA", BM_BuildRLCSA, &config, data_path)->DenseRange(8, 16, 2);
  }

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}