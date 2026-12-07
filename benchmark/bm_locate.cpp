//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 12/7/21.
//

#include <algorithm>
#include <iostream>

#include <benchmark/benchmark.h>

#include <gflags/gflags.h>

#include <sdsl/config.hpp>
#include <sdsl/construct.hpp>

#include "bm_locate.h"
#include "rlcsa.h"

DEFINE_string(patterns, "", "Patterns file. (MANDATORY)");
DEFINE_string(data_dir, "./", "Data directory.");
DEFINE_string(data_name, "data", "Data file basename.");

DEFINE_int32(min_f, 8, "Minimum factor parameter f (used to compute sampling).");
DEFINE_int32(max_f, 16, "Maximum factor parameter f (used to compute sampling).");

DEFINE_bool(report_stats, false, "Report statistics for benchmark (mean, median, ...).");
DEFINE_int32(reps, 10, "Repetitions for the locate query benchmark.");
DEFINE_double(min_time, 0, "Minimum time (seconds) for the locate query micro benchmark.");

DEFINE_bool(print_result, false, "Execute benchmark that print results per index.");

const std::string KEY_RLCSA = "rlcsa";
const std::string KEY_BWT_RUN_FIRST = std::string(sdsl::conf::KEY_BWT) + "_run_first";

template<uint8_t t_width = 8>
class Factory {
 public:
  explicit Factory(sdsl::cache_config t_config) : config_{std::move(t_config)} {
    n_ = sdsl::int_vector_buffer<t_width>(sdsl::cache_file_name(sdsl::key_bwt_trait<t_width>::KEY_BWT, config_)).size();
    r_ = sdsl::int_vector_buffer<>(sdsl::cache_file_name(KEY_BWT_RUN_FIRST, config_)).size();
  }

  auto sizeSequence() const { return n_; }

  struct Index {
    std::shared_ptr<CSA::RLCSA> idx;
    std::size_t size = 0;
  };

  Index make(std::size_t t_factor) {
    std::size_t s = 0 < t_factor ? std::max<std::size_t>(1, double(n_) / r_ * t_factor / 8.0) : 32; // Sampling size

    auto it = indexes_.find(s);
    if (it != indexes_.end()) {
      return it->second;
    }

    Index index;
    index.idx = std::make_shared<CSA::RLCSA>(sdsl::cache_file_name(std::to_string(s) + "_" + KEY_RLCSA, config_));
    index.size = index.idx->reportSize();

    indexes_[s] = index;

    return index;
  }

 private:
  sdsl::cache_config config_;

  std::size_t n_ = 0;
  std::size_t r_ = 0;

  std::map<std::size_t, Index> indexes_;
};

int main(int argc, char *argv[]) {
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_patterns.empty() || FLAGS_data_name.empty() || FLAGS_data_dir.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  // Query patterns
  auto patterns = ReadPatterns(FLAGS_patterns);

  // Indexes
  sdsl::cache_config config(true, FLAGS_data_dir, FLAGS_data_name);
  auto factory = std::make_shared<Factory<>>(config);

  // Index builder
  auto make_index = [factory](const auto &tt_state) {
    auto idx = factory->make(tt_state.range(0));

    auto locate = [idx](const auto &ttt_pattern) {
      auto range = idx.idx->count(ttt_pattern);
      auto occs_raw = idx.idx->locate(range);
      auto n_occs = CSA::length(range);

      std::vector<std::size_t> occs;
      occs.reserve(n_occs);
      std::copy(occs_raw, occs_raw + n_occs, std::back_inserter(occs));

      delete[] occs_raw;
      return occs;
    };

    return std::make_pair(locate, idx.size);
  };

  LocateBenchmarkConfig locate_bm_config{FLAGS_report_stats, FLAGS_reps, FLAGS_min_time, FLAGS_print_result};
  // Benchmarks
  const std::string name = "RLCSA";
  auto bms = RegisterLocateBenchmarks(name, make_index, patterns, factory->sizeSequence(), locate_bm_config, true);
  // Index with sampling
  for (auto &bm : bms) {
    bm.second->DenseRange(FLAGS_min_f, FLAGS_max_f, 2);
  }

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}