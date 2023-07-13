//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 12/7/21.
//

#include <iostream>

#include <benchmark/benchmark.h>

#include <gflags/gflags.h>

#include <sdsl/config.hpp>
#include <sdsl/construct.hpp>

#include "rlcsa.h"

DEFINE_string(patterns, "", "Patterns file. (MANDATORY)");
DEFINE_string(data_dir, "./", "Data directory.");
DEFINE_string(data_name, "data", "Data file basename.");

DEFINE_int32(min_f, 8, "Minimum factor parameter f (used to compute sampling).");
DEFINE_int32(max_f, 16, "Maximum factor parameter f (used to compute sampling).");

DEFINE_bool(print_result, false, "Execute benchmark that print results per index.");

const std::string KEY_RLCSA = "rlcsa";
const std::string KEY_BWT_RUN_FIRST = std::string(sdsl::conf::KEY_BWT) + "_run_first";

void SetupDefaultCounters(benchmark::State &t_state) {
  t_state.counters["Collection_Size(bytes)"] = 0;
  t_state.counters["Size(bytes)"] = 0;
  t_state.counters["Bits_x_Symbol"] = 0;
  t_state.counters["Patterns"] = 0;
  t_state.counters["Time_x_Pattern"] = 0;
  t_state.counters["Occurrences"] = 0;
  t_state.counters["Time_x_Occurrence"] = 0;
}

// Benchmark Warm-up
static void BM_WarmUp(benchmark::State &_state) {
  for (auto _ : _state) {
    std::vector<int> empty_vector(1000000, 0);
  }

  SetupDefaultCounters(_state);
}
BENCHMARK(BM_WarmUp);

auto BM_QueryLocate = [](benchmark::State &t_state,
                         sdsl::cache_config *t_config,
                         std::size_t t_r,
                         const std::vector<std::string> &t_patterns,
                         std::size_t t_seq_size) {
  std::size_t factor = t_state.range(0);
  std::size_t s = 0 < factor ? double(t_seq_size) / t_r * factor / 8.0 : 32; // Sampling size

  CSA::RLCSA idx(sdsl::cache_file_name(std::to_string(s) + "_" + KEY_RLCSA, *t_config));
  std::size_t n_occs = 0;

  for (auto _ : t_state) {
    n_occs = 0;
    for (const auto &pattern : t_patterns) {
      auto range = idx.count(pattern);
      auto occs = idx.locate(range);
      n_occs += CSA::length(range);

      delete[] occs;
    }
  }

  SetupDefaultCounters(t_state);
  t_state.counters["Collection_Size(bytes)"] = t_seq_size;
  t_state.counters["Size(bytes)"] = idx.reportSize();
  t_state.counters["Bits_x_Symbol"] = idx.reportSize() * 8.0 / t_seq_size;
  t_state.counters["Patterns"] = t_patterns.size();
  t_state.counters["Time_x_Pattern"] = benchmark::Counter(
      t_patterns.size(), benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
  t_state.counters["Occurrences"] = n_occs;
  t_state.counters["Time_x_Occurrence"] = benchmark::Counter(
      n_occs, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
};

auto BM_PrintQueryLocate = [](benchmark::State &t_state,
                              const std::string &t_idx_name,
                              sdsl::cache_config *t_config,
                              std::size_t t_r,
                              const std::vector<std::string> &t_patterns,
                              std::size_t t_seq_size) {
  std::size_t factor = t_state.range(0);
  std::size_t s = 0 < factor ? double(t_seq_size) / t_r * factor / 8.0 : 32; // Sampling size

  std::string output_filename = "result-locate-" + t_idx_name + "_" + std::to_string(s) + ".txt";

  CSA::RLCSA idx(sdsl::cache_file_name(std::to_string(s) + "_" + KEY_RLCSA, *t_config));
  std::size_t n_occs = 0;

  for (auto _ : t_state) {
    std::ofstream out(output_filename);
    n_occs = 0;
    for (const auto &pattern : t_patterns) {
      out << pattern << std::endl;
      auto range = idx.count(pattern);
      auto range_size = CSA::length(range);
      auto occs = idx.locate(range);
      n_occs += range_size;

      std::sort(occs, occs + range_size);
      for (std::size_t i = 0; i < range_size; ++i) {
        out << "  " << occs[i] << std::endl;
      }

      delete[] occs;
    }
  }

  SetupDefaultCounters(t_state);
  t_state.counters["Collection_Size(bytes)"] = t_seq_size;
  t_state.counters["Size(bytes)"] = idx.reportSize();
  t_state.counters["Bits_x_Symbol"] = idx.reportSize() * 8.0 / t_seq_size;
  t_state.counters["Patterns"] = t_patterns.size();
  t_state.counters["Time_x_Pattern"] = benchmark::Counter(
      t_patterns.size(), benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
  t_state.counters["Occurrences"] = n_occs;
  t_state.counters["Time_x_Occurrence"] = benchmark::Counter(
      n_occs, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
};

int main(int argc, char *argv[]) {
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_patterns.empty() || FLAGS_data_name.empty() || FLAGS_data_dir.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  // Query patterns
  std::vector<std::string> patterns;
  {
    std::ifstream pattern_file(FLAGS_patterns.c_str(), std::ios_base::binary);
    if (!pattern_file) {
      std::cerr << "ERROR: Failed to open patterns file! (" << FLAGS_patterns << ")" << std::endl;
      return 3;
    }

    std::string buf;
    while (std::getline(pattern_file, buf)) {
      if (buf.empty())
        continue;

      patterns.emplace_back(buf);
    }
    pattern_file.close();
  }

  // Indexes
  sdsl::cache_config config(true, FLAGS_data_dir, FLAGS_data_name);

  std::size_t n = 0;
  {
    sdsl::int_vector_buffer<8> buf(sdsl::cache_file_name(sdsl::conf::KEY_BWT, config));
    n = buf.size();
  }

  std::size_t r = 0;
  {
    sdsl::int_vector_buffer<> buf(sdsl::cache_file_name(KEY_BWT_RUN_FIRST, config));
    r = buf.size();
  }

  benchmark::RegisterBenchmark("RLCSA", BM_QueryLocate, &config, r, patterns, n)
      ->DenseRange(FLAGS_min_f, FLAGS_max_f, 2);
  if (FLAGS_print_result) {
    benchmark::RegisterBenchmark("Print-RLCSA", BM_PrintQueryLocate, "RLCSA", &config, r, patterns, n)
        ->DenseRange(FLAGS_min_f, FLAGS_max_f, 2);
  }

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}