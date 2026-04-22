//===----------------------------------------------------------------------===//
//
//                                     JFS
//
// Copyright 2017-2018 Daniel Liew
//
// This file is distributed under the MIT license.
// See LICENSE.txt for details.
//
//===----------------------------------------------------------------------===//
#include "jfs/FuzzingCommon/CmdLine/LibFuzzerOptionsBuilder.h"
#include "jfs/FuzzingCommon/CommandLineCategory.h"
#include "llvm/Support/CommandLine.h"

using namespace jfs::fuzzingCommon;

namespace {
// Only provide options for fields that are intended to be modified
// publicly.

llvm::cl::opt<unsigned long long> FuzzerRuns(
    "libfuzzer-runs",
    llvm::cl::desc(
        "Number of LibFuzzer input runs (0 means unbounded) (default: 0)"),
    llvm::cl::init(0), llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<unsigned> MutationDepth(
    "libfuzzer-mutation-depth",
    llvm::cl::desc("Number of mutations to apply to an input (default: 5)"),
    llvm::cl::init(5), llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<bool>
    CrossOver("libfuzzer-crossover",
              llvm::cl::desc("Enable crossover mutation (default: true)"),
              llvm::cl::init(true),
              llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<bool> PrintFinalStats(
    "libfuzzer-print-final-stats",
    llvm::cl::desc("Print LibFuzzer stats on exit (default: true)"),
    llvm::cl::init(true),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<bool> DefaultMutationsResizeInput(
    "libfuzzer-default-mutations-resize-input",
    llvm::cl::desc("LibFuzzer mutations resize input (default: false)"),
    llvm::cl::init(false),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<bool> Sample(
    "libfuzzer-sampling",
    llvm::cl::desc("Enables sampling mode, LibFuzzer won't stop after finding the first assignment (default: false)"),
    llvm::cl::init(false),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<unsigned> MaxSamples(
    "restart-lambda",
    llvm::cl::desc("LibFuzzer will halt after N samples are found, 0 means no limit. This option only works for sampling mode. (default: 0)"),
    llvm::cl::init(100),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<unsigned> SMTSamplerRegisterTimes(
    "libfuzzer-smtsampler-register-times",
    llvm::cl::desc("Number of times the SMTSampler heuristic is registred as a mutation. (default: 0)"),
    llvm::cl::init(0),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<unsigned> SMTSamplerThreshold(
    "libfuzzer-smtsampler-threshold",
    llvm::cl::desc("Minimum number of crashing inputs to trigger the mutation. (default: 3)"),
    llvm::cl::init(3),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<bool> SMTSamplerUseCurrentTestcase(
    "libfuzzer-smtsampler-use-current-testcase",
    llvm::cl::desc("Use testcase picked by libFuzzer to apply the heuristic (default: false)"),
    llvm::cl::init(false),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<bool> SaveArtifactsAtExit(
    "libfuzzer-save-artifacts-at-exit",
    llvm::cl::desc("Do not write crashing inputs to disk during fuzzing time. (default: false)"),
    llvm::cl::init(false),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));

llvm::cl::opt<unsigned> RssLimitMemory(
    "libfuzzer-rss-limit-mb",
    llvm::cl::desc("Memory limit for libfuzzer, 0 means no limit. (default: 2048)"),
    llvm::cl::init(2048),
    llvm::cl::cat(jfs::fuzzingCommon::CommandLineCategory));
}

llvm::cl::opt<bool> SingleCrashFile(
    "libfuzzer-single-crash-file", llvm::cl::init(false),
    llvm::cl::desc("Write crashes into a single file, only works with 'libfuzzer-save-artifacts-at-exit'. (default false)"));

extern llvm::cl::opt<unsigned long long> ExportModelN;
extern llvm::cl::opt<unsigned long long> ExportModelPct;

namespace jfs {
namespace fuzzingCommon {
namespace cl {

std::unique_ptr<jfs::fuzzingCommon::LibFuzzerOptions>
buildLibFuzzerOptionsFromCmdLine() {
  std::unique_ptr<jfs::fuzzingCommon::LibFuzzerOptions> libFuzzerOptions(
      new jfs::fuzzingCommon::LibFuzzerOptions());
  // Fuzzing runs
  libFuzzerOptions->runs = FuzzerRuns;

  // Mutation depth
  libFuzzerOptions->mutationDepth = MutationDepth;

  // Crossover
  libFuzzerOptions->crossOver = CrossOver;

  // LibFuzzer statistics printing
  libFuzzerOptions->printFinalStats = PrintFinalStats;

  // In our context it doesn't make sense to reduce inputs
  // because our inputs are always of fixed size.
  libFuzzerOptions->reduceInputs = false;

  libFuzzerOptions->defaultMutationsResizeInput = DefaultMutationsResizeInput;

  libFuzzerOptions->hardAbortHandling = !Sample;
  libFuzzerOptions->maxCrashes = MaxSamples;

  libFuzzerOptions->smtSamplerRegisterTimes = SMTSamplerRegisterTimes;
  libFuzzerOptions->smtSamplerThreshold = SMTSamplerThreshold;
  libFuzzerOptions->smtSamplerUseCurrentTestcase = SMTSamplerUseCurrentTestcase;
  libFuzzerOptions->saveArtifactsAtExit = SaveArtifactsAtExit;
  libFuzzerOptions->maxCrashesWrite = ExportModelN;
  libFuzzerOptions->maxCrashesWritePct = ExportModelPct;
  libFuzzerOptions->rssLimitMb = RssLimitMemory;
  libFuzzerOptions->singleCrashFile = SingleCrashFile;
  
  return libFuzzerOptions;
}
}
}
}
