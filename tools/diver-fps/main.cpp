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
#include "jfs/CXXFuzzingBackend/CXXFuzzingSolver.h"
#include "jfs/CXXFuzzingBackend/CXXFuzzingSolverOptions.h"
#include "jfs/CXXFuzzingBackend/ClangOptions.h"
#include "jfs/CXXFuzzingBackend/CmdLine/CXXProgramBuilderOptionsBuilder.h"
#include "jfs/CXXFuzzingBackend/CmdLine/ClangOptionsBuilder.h"
#include "jfs/CXXFuzzingBackend/CmdLine/CommandLineCategory.h"
#include "jfs/Core/IfVerbose.h"
#include "jfs/Core/JFSContext.h"
#include "jfs/Core/JFSTimerMacros.h"
#include "jfs/Core/Model.h"
#include "jfs/Core/ModelValidator.h"
#include "jfs/Core/SMTLIB2Parser.h"
#include "jfs/Core/ScopedJFSContextErrorHandler.h"
#include "jfs/Core/ToolErrorHandler.h"
#include "jfs/Core/ASTMap.h"
#include "jfs/FuzzingCommon/CmdLine/FreeVariableToBufferAssignmentPassOptionsBuilder.h"
#include "jfs/FuzzingCommon/CmdLine/LibFuzzerOptionsBuilder.h"
#include "jfs/FuzzingCommon/CmdLine/SeedManagerOptionsBuilder.h"
#include "jfs/FuzzingCommon/DummyFuzzingSolver.h"
#include "jfs/Support/ErrorMessages.h"
#include "jfs/Support/ScopedTimer.h"
#include "jfs/Support/StatisticsManager.h"
#include "jfs/Support/version.h"
#include "jfs/Transform/QueryPassManager.h"
#include "jfs/Transform/StandardPasses.h"
#include "jfs/Z3Backend/Z3Solver.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/Signals.h"
#include "llvm/Support/raw_ostream.h"
#include <string>
#include <set>
#include <fstream>
#include <iostream>
#include <random>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <vector>
#include <numeric>  // for std::iota

#include <chrono>

// #include "jfs/Core/Z3Node.h"

using namespace jfs;
using namespace jfs::core;
using namespace jfs::transform;

#include <unordered_set>
#include <z3.h>

class MyBitSet {
public:
    MyBitSet(): siz(0), cap(0) {
        bitmap = (std::nullptr_t) nullptr;
    }
    MyBitSet(long long _siz): siz(_siz) {
        cap = (_siz + 63) >> 6;
        bitmap = new uint64_t[cap]{0};
    }
    MyBitSet(const MyBitSet& bs): siz(bs.siz), cap(bs.cap) {
        bitmap = new uint64_t[bs.cap]{0};
        memcpy(bitmap, bs.bitmap, sizeof(uint64_t) * cap);
    }
    ~MyBitSet(){  }

    void Free() {
        delete [] bitmap;
    }

    MyBitSet& operator = (const MyBitSet &bs) {
        if (this == &bs) return *this;
        delete [] bitmap;
        siz = bs.siz;
        cap = bs.cap;
        bitmap = new uint64_t[cap]{0};
        memcpy(bitmap, bs.bitmap, sizeof(uint64_t) * cap);
        return *this;
    }

    MyBitSet& operator |= (const MyBitSet &bs) {
        int len = cap < bs.cap ? cap : bs.cap;
        for(int i = 0; i < len; i ++)
            bitmap[i] |= bs.bitmap[i];
        return *this;
    }

    MyBitSet& operator %= (const MyBitSet &bs) { // |= ~bs
        int len = cap < bs.cap ? cap : bs.cap;
        for(int i = 0; i < len; i ++)
            bitmap[i] |= ~bs.bitmap[i];
        return *this;
    }

    bool set(int idx) {
        uint64_t& t1 = bitmap[idx >> 6];
        uint64_t cg = (1ull << (idx & 63));
        if ((t1 & cg) == 0ull){
            t1 |= cg;
            return true;
        }
        return false;
    }

    bool unset(int idx) {
        uint64_t& t1 = bitmap[idx >> 6];
        uint64_t cg = (1ull << (idx & 63));
        if ((t1 & cg) != 0ull){
            t1 ^= cg;
            return true;
        }
        return false;
    }

    bool get(int idx) const {
        return (bitmap[idx >> 6] >> (idx & 63)) & 1;
    }

    int getone() const {
        int cnt = 0;
        for(int i = 0; i < cap; i ++)
            for(uint64_t x = bitmap[i]; x; x >>= 1)
                cnt += (x & 1);
        return cnt;
    }

    void print() {
        for(long long i = 0; i < siz; i ++)
            std::cout << get(i) << " ";
        std::cout << "\n";
    }

private:
    uint64_t* bitmap;
    long long siz;
    int cap;
};

int mode = 1;

std::vector<std::string> models;
std::vector<MyBitSet> covered_ASTbits_array;

int post_opt_type = 0;
std::unordered_set<Z3_ast, Z3AstHash, Z3AstEqual> ASTnodes;
bool force_bit = false, post_opt_fuzzing_force = true;

std::unordered_map<std::string, std::vector<std::pair<int, int>>> ASTMap;

std::vector<std::pair<Z3_ast, std::string>> polarity;
Z3_context main_ctx;

MyBitSet thisround, fcovered;
std::vector<int> weight;

std::vector<int> final_models;
std::vector<int> covered_times;
std::vector<int> uncovered;
std::vector<std::string> Names;
std::vector<int> variableid, offset;
std::vector<int> tabu_last_step;
const int tabu_step = 5;

std::chrono::time_point<std::chrono::steady_clock> start;

llvm::cl::opt<bool> NotResetFlag(
    "not-restart", llvm::cl::desc("disable reset"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> JustRemoveFlag(
    "just-remove", llvm::cl::desc("just remove"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> NoOptimizeFlag(
    "no-optimize", llvm::cl::desc("no optimize"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> UseWeightFlag(
    "use_weight", llvm::cl::desc("Enable weight"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> NotUseWeightFlag(
    "not_use_weight", llvm::cl::desc("Disable post weight"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> BinaryScoreFlag(
    "binary-score", llvm::cl::desc("use binary"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> UsePostOptFuzzingFlag(
    "use_post_opt_fuzzing", llvm::cl::desc("Enable post optimization"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> NotUsePostOptFuzzingFlag(
    "not_use_post_opt_fuzzing", llvm::cl::desc("Disable post optimization"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> UsePolarityBranchFlag(
    "use_polarity_branch", llvm::cl::desc("Enable polarity branching"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> NotUsePolarityBranchFlag(
    "not_use_polarity_branch", llvm::cl::desc("Disable polarity branching"),
    llvm::cl::init(false), llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> UseFuzzingGuidanceFlag(
    "use_fuzzing_guidance", llvm::cl::desc("Enable fuzzing guidance"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> NotUseFuzzingGuidanceFlag(
    "not_use_fuzzing_guidance", llvm::cl::desc("Disable fuzzing guidance"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);


llvm::cl::opt<int> FuzzContextMaxLen(
    "fuzz-context-max-len", llvm::cl::init(50),
    llvm::cl::desc("Maximum length of fuzzing context (default 50)"));

llvm::cl::opt<int> MustRatio(
    "must-ratio", llvm::cl::init(80),
    llvm::cl::desc("Percentage of 'must' constraints (default 80)"));

llvm::cl::opt<int> KeyProb(
    "key-prob", llvm::cl::init(10),
    llvm::cl::desc("Probability of selecting a key feature (default 10)"));

llvm::cl::opt<int> NotKeyProb(
    "not-key-prob", llvm::cl::init(70),
    llvm::cl::desc("Probability of selecting a non-key feature (default 70)"));

llvm::cl::opt<int> MinOptTime(
    "min-opt-time", llvm::cl::init(10),
    llvm::cl::desc("Min Optimization Time (default 10)"));

llvm::cl::opt<int> TimeLimit(
    "time-limit", llvm::cl::init(300),
    llvm::cl::desc("Time limit (default 300)"));

llvm::cl::opt<std::string> OutputPath("output-path",
                                      llvm::cl::desc("Specify the output file path"),
                                      llvm::cl::value_desc("path"),
                                      llvm::cl::init("./tmp.txt"));

// Final setting with default true
bool UsePolarityBranch = true;

bool UseFuzzingGuidance = true;

bool UseWeight = true;

unsigned int MaxTime = 15;

// --- For polarity seed ---
llvm::cl::opt<bool> UsePolaritySeedFlag(
    "use-context-aware-encode", llvm::cl::desc("Enable context aware encode"),
    llvm::cl::init(false), llvm::cl::Hidden, llvm::cl::ZeroOrMore);

llvm::cl::opt<bool> NotUsePolaritySeedFlag(
    "not-use-context-aware-encode", llvm::cl::desc("Disable context aware encode"),
    llvm::cl::init(false), llvm::cl::ZeroOrMore);

// Final setting with default true
bool UsePolaritySeed = true;

llvm::cl::opt<unsigned long long> ExportModelN(
    "export-model-n", llvm::cl::init(0),
    llvm::cl::desc("Randomly pick N models to export, 0 means all are selected (default 0)"));
 
llvm::cl::opt<unsigned long long> ExportModelPct(
    "export-model-pct", llvm::cl::init(100),
    llvm::cl::desc("Randomly pick N\% of models to export, 100 means all are selected (default 100)"));

llvm::cl::opt<bool> ExportModelAsSMT2(
    "export-model-as-smt2", llvm::cl::init(true),
    llvm::cl::desc("Exported models are saved as SMT2 models (default true)"));

llvm::cl::opt<bool> ExportModelSMTCoverage(
    "export-model-smt-coverage", llvm::cl::init(false),
    llvm::cl::desc("Compute SMT coverage metric for exported models (default false)"));

namespace {
llvm::cl::opt<std::string> InputFilename(llvm::cl::Positional,
                                         llvm::cl::desc("<input file>"),
                                         llvm::cl::init("-"));
llvm::cl::opt<unsigned> Verbosity("v", llvm::cl::desc("Verbosity level"),
                                  llvm::cl::init(0),
                                  llvm::cl::ZeroOrMore);

llvm::cl::opt<unsigned>
    MaxTime0("max-time", llvm::cl::desc("Max allowed solver time (seconds). "
                                       "Default is 0 which means no maximum"),
            llvm::cl::init(15));

llvm::cl::opt<std::string> OutputDirectory(
    "output-dir", llvm::cl::init(""),
    llvm::cl::desc("Output directory. If not set automatically create one"));

llvm::cl::opt<bool>
    KeepOutputDirectory("keep-output-dir", llvm::cl::init(false),
                        llvm::cl::desc("Keep output directory (default false)"),
                        llvm::cl::ZeroOrMore);

llvm::cl::opt<std::string>
    StatsFilename("stats-file",
                  llvm::cl::desc("Location to write stats file. `-` writes to "
                                 "stdout. (default don't write file)"),
                  llvm::cl::init(""));

// FIXME: Remove this when we provide a cleaner way to specify passes.
llvm::cl::opt<bool> DisableStandardPasses(
    "disable-standard-passes", llvm::cl::init(false),
    llvm::cl::desc("Do not run standard passes (default false)"),
    llvm::cl::Hidden);

llvm::cl::opt<bool> ShortStandardPasses(
    "short-standard-passes", llvm::cl::init(false),
    llvm::cl::desc("Use short sequence of standard passes (default false)"),
    llvm::cl::Hidden);

// FIXME: llvm::cl::opt<uint64_t> doesn't work it acts like a bool
// option.
llvm::cl::opt<unsigned long long>
    Seed("seed", llvm::cl::init(1),
         llvm::cl::desc("Seed for random number generator (default: 1)"));

llvm::cl::opt<bool> ExportModel(
    "export-model", llvm::cl::init(false),
    llvm::cl::desc("Save models as .smt2 files (default false)"));

enum RedirectOutputTy {
  WHEN_NOT_VERBOSE, // Legacy
  REDIRECT,
  NO_REDIRECT,
};

// FIXME: These don't really belong here
llvm::cl::opt<RedirectOutputTy> ClangOutputRedirect(
    "redirect-clang-output",
    llvm::cl::values(
        clEnumValN(WHEN_NOT_VERBOSE, "nv",
                   "Redirect when not in verbose output mode (default)"),
        clEnumValN(REDIRECT, "1", "Redirect Clang output"),
        clEnumValN(NO_REDIRECT, "0", "Do not redirect Clang output")),
    llvm::cl::init(WHEN_NOT_VERBOSE),
    llvm::cl::cat(jfs::cxxfb::cl::CommandLineCategory));
llvm::cl::opt<RedirectOutputTy> LibFuzzerOutputRedirect(
    "redirect-libfuzzer-output",
    llvm::cl::values(
        clEnumValN(WHEN_NOT_VERBOSE, "nv",
                   "Redirect when not in verbose output mode (default)"),
        clEnumValN(REDIRECT, "1", "Redirect LibFuzzer output"),
        clEnumValN(NO_REDIRECT, "0", "Do not redirect LibFuzzer output")),
    llvm::cl::init(WHEN_NOT_VERBOSE),
    llvm::cl::cat(jfs::cxxfb::cl::CommandLineCategory));

enum BackendTy {
  DUMMY_FUZZING_SOLVER,
  Z3_SOLVER,
  CXX_FUZZING_SOLVER,
};

llvm::cl::opt<BackendTy> SolverBackend(
    llvm::cl::desc("Solver backend"),
    llvm::cl::values(clEnumValN(DUMMY_FUZZING_SOLVER, "dummy", "dummy solver"),
                     clEnumValN(Z3_SOLVER, "z3", "Z3 backend"),
                     clEnumValN(CXX_FUZZING_SOLVER, "cxx",
                                "CXX fuzzing backend (default)")),
    llvm::cl::init(CXX_FUZZING_SOLVER));

llvm::cl::opt<bool>
    GetModel("get-model", llvm::cl::init(false),
             llvm::cl::desc("If sat report the found model (default false)"));

llvm::cl::opt<bool> ValidateModel(
    "validate-model", llvm::cl::init(false),
    llvm::cl::desc(
        "Validate model if one is found (default false). Implies -get-model"),
    llvm::cl::ZeroOrMore);

// This is a hidden option meant for testing the model saving functionality by
// ensuring that loading and saving models round trips as expected.
llvm::cl::opt<bool>
    DebugSaveModel("debug-save-model", llvm::cl::init(false),
                   llvm::cl::desc("Save model to disk if one is found (default "
                                  "false). Implies -get-model"),
                   llvm::cl::Hidden);

llvm::cl::opt<bool>
    CrashOnInvalidModel("crash-on-invalid-model", llvm::cl::init(true),
                   llvm::cl::desc("Crash if an invalid model is validated (default true)."),
                   llvm::cl::Hidden);
} // namespace

bool shouldRequestModel() {
  return GetModel || ValidateModel || DebugSaveModel || ExportModel;
}

void printVersion(llvm::raw_ostream& os) {
  os << support::getVersionString() << "\n";
  os << "\n";
  llvm::cl::PrintVersionMessage();
  return;
}

std::shared_ptr<jfs::fuzzingCommon::WorkingDirectoryManager>
makeWorkingDirectory(JFSContext& ctx) {
  if (OutputDirectory.size() > 0) {
    // Use user specified path for working directory
    return jfs::fuzzingCommon::WorkingDirectoryManager::makeAtPath(
        OutputDirectory, ctx, !KeepOutputDirectory);
  }
  // Use the current working directory as the base directory
  // and use as a prefix the name of the query.
  llvm::SmallVector<char, 256> currentDir;
  if (auto ec = llvm::sys::fs::current_path(currentDir)) {
    ctx.getErrorStream()
        << "(error failed to get current working directory because "
        << ec.message() << ")\n";
    exit(1);
  }
  llvm::StringRef currentDirAsStringRef(currentDir.data(), currentDir.size());
  llvm::StringRef prefix;
  if (InputFilename == "-") {
    prefix = "stdin";
  } else {
    // Not on standard input so get the name
    prefix = llvm::sys::path::filename(InputFilename);
  }
  return jfs::fuzzingCommon::WorkingDirectoryManager::makeInDirectory(
      /*directory=*/currentDirAsStringRef, /*prefix=*/prefix, ctx,
      !KeepOutputDirectory);
}

bool shouldRedirectOutput(RedirectOutputTy rot, JFSContext& ctx) {
  switch (rot) {
  case WHEN_NOT_VERBOSE: {
    if (ctx.getVerbosity() > 0) {
      return false;
    }
    return true;
  }
  case REDIRECT:
    return true;
  case NO_REDIRECT:
    return false;
  default:
    llvm_unreachable("Unhandled RedirectOutputTy");
  }
}

unsigned int model_size(Z3_context context, Z3_model model){
    unsigned int size = Z3_model_get_num_consts(context, model) + Z3_model_get_num_funcs(context, model);
    return size;
}

Z3_func_decl index_model(Z3_context context, Z3_model model, int i){
    unsigned int num_consts = Z3_model_get_num_consts(context, model);
    if (static_cast<unsigned>(i) < num_consts){
        return Z3_model_get_const_decl(context, model, static_cast<unsigned>(i));
    } else{
        return Z3_model_get_func_decl(context, model, i - num_consts);
    }
}

const char* convert_model(Z3_context context, Z3_model model){
    unsigned model_s = model_size(context, model);
    Z3_ast vector[model_s];
    for (unsigned i=0; i < model_s; i++){
        Z3_func_decl decl = index_model(context, model, i);
        Z3_ast interp = Z3_model_get_const_interp(context, model, decl);
        Z3_ast decl_app = Z3_mk_app(context, decl, 0, 0);
        Z3_ast eq = Z3_mk_eq(context, decl_app, interp);
        Z3_inc_ref(context, eq);
        vector[i] = eq;
    }

    Z3_ast and_ast = Z3_mk_and(context, model_s, vector);
    const char* smtlib = Z3_benchmark_to_smtlib_string(context, "", "", "sat", "", 0, NULL, and_ast);
    for (unsigned i=0; i < model_s; i++){
        Z3_dec_ref(context, vector[i]);
    }

    return smtlib;
}

int MaxSamples = 100;

std::unique_ptr<Solver>
makeSolver(JFSContext& ctx,
           std::shared_ptr<jfs::fuzzingCommon::WorkingDirectoryManager> wdm,
           llvm::StringRef pathToExecutable) {
  std::unique_ptr<Solver> solver;
  switch (SolverBackend) {
  case DUMMY_FUZZING_SOLVER: {
    std::unique_ptr<SolverOptions> solverOptions(new SolverOptions());
    solver.reset(new jfs::fuzzingCommon::DummyFuzzingSolver(
        std::move(solverOptions), std::move(wdm), ctx, polarity, main_ctx));
    break;
  }
  case Z3_SOLVER: {
    std::unique_ptr<SolverOptions> solverOptions(new SolverOptions());
    solver.reset(new jfs::z3Backend::Z3Solver(std::move(solverOptions), ctx));
    break;
  }
  case CXX_FUZZING_SOLVER: {
    // Tell ClangOptions to try and infer all paths
    auto clangOptions =
        jfs::cxxfb::cl::buildClangOptionsFromCmdLine(pathToExecutable);
    IF_VERB(ctx, clangOptions->print(ctx.getDebugStream()));

    auto seedManagerOpts =
        jfs::fuzzingCommon::cl::buildSeedManagerOptionsFromCmdLine();

    auto libFuzzerOptions =
        jfs::fuzzingCommon::cl::buildLibFuzzerOptionsFromCmdLine();
    // libFuzzerOptions->maxCrashes = MaxSamples;
    if (libFuzzerOptions->maxCrashes == 100 && MaxSamples == 1000)
      libFuzzerOptions->maxCrashes = 1000;

    auto cxxProgramBuilderOptions =
        jfs::cxxfb::cl::buildCXXProgramBuilderOptionsFromCmdLine();

    auto freeVariableToBufferAssignmentPassOptions =
        jfs::fuzzingCommon::cl::buildFVTBAPOptionsFromCmdLine();

    std::unique_ptr<jfs::cxxfb::CXXFuzzingSolverOptions> solverOptions(
        new jfs::cxxfb::CXXFuzzingSolverOptions(
            std::move(freeVariableToBufferAssignmentPassOptions),
            std::move(clangOptions), std::move(libFuzzerOptions),
            std::move(cxxProgramBuilderOptions), std::move(seedManagerOpts),
            DebugSaveModel));
    // Decide if the clang/LibFuzzer stdout/stderr should be redirected
    solverOptions->redirectClangOutput =
        shouldRedirectOutput(ClangOutputRedirect, ctx);
    solverOptions->redirectLibFuzzerOutput =
        shouldRedirectOutput(LibFuzzerOutputRedirect, ctx);

    solver.reset(new jfs::cxxfb::CXXFuzzingSolver(std::move(solverOptions),
                                                  std::move(wdm), ctx, polarity, main_ctx));
    break;
  }
  default:
    llvm_unreachable("unknown solver backend");
  }
  return solver;
}

std::function<void(void)> cancelFn;

void handleInterrupt() {
  if (cancelFn)
    cancelFn();
}

template <typename T>
void randomizeVector(std::vector<T>& vec, unsigned long long seed) {
    std::mt19937 g(seed);

    for (size_t i = vec.size() - 1; i > 0; --i) {
        std::uniform_int_distribution<size_t> distribution(0, i);
        size_t j = distribution(g);

        std::swap(vec[i], vec[j]);
    }
}

template <typename T = size_t>
std::vector<T> createRangeVector(size_t N) {
    std::vector<T> vec(N);
    std::iota(vec.begin(), vec.end(), static_cast<T>(0)); // Fill the vector with values from 0 to N-1
    return vec;
}

std::string getCurrentTimestamp() {
    // Get current time as time_point
    auto now = std::chrono::system_clock::now();
    
    // Convert to time_t to get calendar time
    std::time_t now_time_t = std::chrono::system_clock::to_time_t(now);
    
    // Convert to tm struct for local time
    std::tm now_tm = *std::localtime(&now_time_t);
    
    // Create a string stream to format the output
    std::stringstream ss;
    ss << std::put_time(&now_tm, "%Y-%m-%d %H:%M:%S");
    
    // Return the formatted string
    return ss.str();
}

std::vector<Model*> selectModels(jfs::core::SolverResponse* response, QueryPassManager& pm, int64_t& exportPMConvertModelsSeconds, JFSContext& ctx){
  // Depending on the execution mode, libFuzzer doesn't write to disk all generated crashes.
  // This is the total amount of models (crashes) generated regardless of the dumping mode.
  size_t totalGeneratedModels = response->getTotalGeneratedModelsCount();

  // Establish the number of models to load from the testcases generated by libFuzzer
  unsigned long long totalToExport = ExportModelN > 0 ? std::min((unsigned long long)ExportModelN, (unsigned long long)totalGeneratedModels) : (unsigned long long)totalGeneratedModels;
  totalToExport = ExportModelPct == 100 ? totalToExport : std::min(totalToExport, std::max((unsigned long long)1, (unsigned long long)((ExportModelPct/100.0)*totalGeneratedModels)));
  totalToExport = std::min((unsigned long long)response->getModelCount(), totalToExport); // safety check

  std::vector<Model*> selectedModels;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Resizing and randomizing\n";
  std::vector<size_t> indices{createRangeVector(totalToExport)};
  randomizeVector(indices, Seed);
  indices.resize(totalToExport);
  // ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Resizing and randomizing finished " << totalToExport << "/" << totalGeneratedModels << "\n";
  
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Loding models " << totalToExport << " \n";
  for (size_t modelIndex : indices){
    // The response->getModel() may trigger some model transformations in a lazy fashion.
    selectedModels.push_back(response->getModel(modelIndex));
  }
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Loding models finished\n";

  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Converting models\n";
  auto startPMConvertModels = std::chrono::steady_clock::now();
  for (auto it = selectedModels.begin(); it != selectedModels.end();) {
      bool convertModelSuccess = *it != nullptr && pm.convertModel(*it);
      it = convertModelSuccess ? ++it : selectedModels.erase(it);
  }
  exportPMConvertModelsSeconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - startPMConvertModels).count();
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Converting models finished\n";
  
  return selectedModels;
}

void dumpSMT2Models(JFSContext& ctx, std::vector<Model*>& selectedModels, std::string& exportedModelsDir, Query* originalQuery){
  std::set<std::string> existingModels;
  std::unordered_map<unsigned, std::string> z3AstCache;
  std::unordered_map<unsigned, std::string> z3DeclNameCache;
  std::vector<unsigned> z3DeclOrder;
  
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Writing SMT2 files\n";
  for (Model* model : selectedModels) {
    std::string smt2Model = model->getSMTLIBString2(z3AstCache, z3DeclNameCache, z3DeclOrder);
    auto insertRes = existingModels.insert(smt2Model);
    if (insertRes.second) {
      assert(originalQuery != nullptr);

      std::ofstream modelFile(exportedModelsDir + "/" + "model-" + std::to_string(existingModels.size()) + ".smt2");
      if (modelFile.is_open()) {
        modelFile << smt2Model;
        modelFile.flush();
        modelFile.close();
      }
    }
  }
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Writing SMT2 files finished\n";
}

extern int coverage_enable;
extern int coverage_bool;
extern int coverage_bv;
extern int coverage_all_bool;
extern int coverage_all_bv;

void computeCoverage(std::vector<Model*> selectedModels, Query* originalQuery, int64_t& secondsTaken){
  coverage_bool = 0;
  coverage_bv = 0;
  coverage_all_bool = 0;
  coverage_all_bv = 0;

  auto& jfsCtx = originalQuery->getContext();
  // jfsCtx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Computing SMT coverage\n";
  auto start = std::chrono::steady_clock::now();
  
  size_t constraintsSize = originalQuery->constraints.size();
  auto constraints = new Z3_ast[constraintsSize];
  for (size_t i=0; i < constraintsSize; i++){
    constraints[i] = originalQuery->constraints[i];
  }
  auto z3Context = jfsCtx.getZ3Ctx();
  Z3_ast bigAnd = Z3_mk_and(z3Context, constraintsSize, constraints);
  Z3ASTHandle bigAndHandle(bigAnd, z3Context); 
  bool first = true;
  for (Model* model : selectedModels){
    if (first){
      coverage_enable = 1;
      model->evaluate(bigAndHandle, true);
      coverage_enable = 0;
      first = false;
    }

    coverage_enable = 2;
    model->evaluate(bigAndHandle, true);
    coverage_enable = 0;
  }

  secondsTaken = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - start).count();
  // jfsCtx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Computing SMT coverage finished\n";
}

void writeCoverageStats(std::ofstream& stream){
    int bool_coverage = coverage_bool - coverage_all_bool;
    int bv_coverage = coverage_bv - coverage_all_bv;

    stream << "bool-coverage," << bool_coverage << "," << coverage_all_bool << std::endl;
    stream << "bv-coverage," << bv_coverage << "," << coverage_all_bv;
}

void dfs_recursive(Z3_context &ctx, Z3_ast ast) {
    if (ASTnodes.count(ast))
      return ;
    ASTnodes.insert(ast);

    Z3_ast_kind kind = Z3_get_ast_kind(ctx, ast);
    if (kind == Z3_APP_AST) {
        Z3_app app = Z3_to_app(ctx, ast);
        unsigned num_args = Z3_get_app_num_args(ctx, app);
        for (unsigned i = 0; i < num_args; ++i) {
            Z3_ast arg = Z3_get_app_arg(ctx, app, i);
            dfs_recursive(ctx, arg);
        }
    } else if (kind == Z3_QUANTIFIER_AST) {
        Z3_ast body = Z3_get_quantifier_body(ctx, ast);
        dfs_recursive(ctx, body);
    }
}

std::vector<std::pair<Z3_ast, unsigned>> polarity_expr;
std::vector<int> count_covered_times[2];
int AST_bits_num = 0;
std::mt19937 gen;

int get_score (Model* model, Z3_context &z3Context) {
  int idx = 0, score = 0;
  for (auto tmp_ : polarity_expr) {
    // [node, size]
    Z3_ast node = tmp_.first;
    unsigned size = tmp_.second;

    auto expr = Z3_translate(main_ctx, node, z3Context);
    Z3ASTHandle e(expr, z3Context);
    Z3_sort_kind kind = e.getSort().getKind();
    auto val = model->evaluate(e, true);

    if (kind == Z3_BOOL_SORT) {
      score += (count_covered_times[val.isTrue()][idx] == 0);
      idx ++;
    }
    else if (kind == Z3_BV_SORT) {
      auto &bv = val;
      for (unsigned i = 0; i < size; i ++) {
        Z3ASTHandle b = model->evaluate(Z3ASTHandle(Z3_mk_extract(z3Context, i, i, bv), z3Context), true);
        score += (count_covered_times[b.toStr()[2] == '1'][idx] == 0);
        idx ++;
      }
    }
    else if (kind == Z3_FLOATING_POINT_SORT) {
      
      Z3ASTHandle isnan = model->evaluate(Z3ASTHandle(Z3_mk_fpa_is_nan(z3Context, val), z3Context), true);

      if (isnan.isTrue()) {
        for (unsigned i = 0; i < val.getSort().getFloatingPointSignificandBitWidth() - 2; i ++)
          score += (count_covered_times[0][idx] == 0), idx ++;
        for (unsigned i = 0; i < val.getSort().getFloatingPointExponentBitWidth() + 1; i ++)
          score += (count_covered_times[1][idx] == 0), idx ++;
        score += (count_covered_times[0][idx] == 0), idx ++;
      }
      else {
        Z3ASTHandle bv = model->evaluate(Z3ASTHandle(Z3_mk_fpa_to_ieee_bv(z3Context, val), z3Context), true);
        for (unsigned i = 0; i < size; i ++) {
          Z3ASTHandle b = model->evaluate(Z3ASTHandle(Z3_mk_extract(z3Context, i, i, bv), z3Context), true);
          score += (count_covered_times[b.toStr()[2] == '1'][idx] == 0);
          idx ++;
        }
      }
    }
  }

  return score;
}

int update_info (Model* model, Z3_context &z3Context, bool notchangeweight = false) {
  
  MyBitSet bitmap(AST_bits_num << 1);

  int idx = 0, new_covered = 0;
  for (auto tmp_ : polarity_expr) {
    // [node, size]
    Z3_ast node = tmp_.first;
    unsigned size = tmp_.second;

    auto expr = Z3_translate(main_ctx, node, z3Context);
    Z3ASTHandle e(expr, z3Context);
    Z3_sort_kind kind = e.getSort().getKind();
    auto val = model->evaluate(e, true);

    if (kind == Z3_BOOL_SORT) {
      if (! count_covered_times[val.isTrue()][idx])
        new_covered ++;
      count_covered_times[val.isTrue()][idx] ++;
      bitmap.set(idx << 1 | val.isTrue());
      if (! thisround.get(idx << 1 | val.isTrue())) {
        if (! notchangeweight)
          weight[idx << 1 | val.isTrue()] += 1;
        thisround.set(idx << 1 | val.isTrue());
      }
      idx ++;
    }
    else if (kind == Z3_BV_SORT) {
      auto &bv = val;
      for (unsigned i = 0; i < size; i ++) {
        Z3ASTHandle b = model->evaluate(Z3ASTHandle(Z3_mk_extract(z3Context, i, i, bv), z3Context), true);
        bool _ = b.toStr()[2] == '1';
        if (! count_covered_times[_][idx])
            new_covered ++;
        count_covered_times[_][idx] ++;
        bitmap.set(idx << 1 | _);
        if (! thisround.get(idx << 1 | _)) {
          if (! notchangeweight)
            weight[idx << 1 | _] += 1;
          thisround.set(idx << 1 | _);
        }
        idx ++;
      }
    }
    else if (kind == Z3_FLOATING_POINT_SORT) {
      
      Z3ASTHandle isnan = model->evaluate(Z3ASTHandle(Z3_mk_fpa_is_nan(z3Context, val), z3Context), true);

      if (isnan.isTrue()) {
        for (unsigned i = 0; i < size; i ++) {
          unsigned bit = i < val.getSort().getFloatingPointSignificandBitWidth() - 2 || i == size - 1 ? 0 : 1;
          if (! count_covered_times[bit][idx])
            new_covered ++;
          count_covered_times[bit][idx] ++;
          bitmap.set(idx << 1 | bit);
          if (! thisround.get(idx << 1 | bit)) {
            if (! notchangeweight)
              weight[idx << 1 | bit] += 1;
            thisround.set(idx << 1 | bit);
          }
          idx ++;
        }
      }
      else {
        Z3ASTHandle bv = model->evaluate(Z3ASTHandle(Z3_mk_fpa_to_ieee_bv(z3Context, val), z3Context), true);
        for (unsigned i = 0; i < size; i ++) {
          Z3ASTHandle b = model->evaluate(Z3ASTHandle(Z3_mk_extract(z3Context, i, i, bv), z3Context), true);
          bool _ = b.toStr()[2] == '1';
          if (! count_covered_times[_][idx])
            new_covered ++;
          count_covered_times[_][idx] ++;
          bitmap.set(idx << 1 | _);
          if (! thisround.get(idx << 1 | _)) {
            if (! notchangeweight)
              weight[idx << 1 | _] += 1;
            thisround.set(idx << 1 | _);
          }
          idx ++;
        }
      }
    }
  }
  
  if (mode == 1) {
    ModelPrintOptions mpo; mpo.sortDecls = true;
    models.push_back(model->getSMTLIBString(&mpo));
    covered_ASTbits_array.push_back(bitmap);
  }
  
  return new_covered;
}

int covered_AST_bits_num = 0;
std::pair<int,int> choose_best_sample (const std::vector<Model*> &selectedModels, Z3_context &z3Context) {
  
  int sz = selectedModels.size();
  int best_score = 0;
  std::vector<int> choices;

  for (int i = 0; i < sz; i ++) {
    auto &model = selectedModels[i];
    int score = get_score(model, z3Context);

    if (score > best_score) {
      best_score = score;
      choices.clear(), choices.push_back(i);
    }
    else if (score == best_score)
      choices.push_back(i);
  }

  if (best_score == 0)
    return std::make_pair(-1, -1);
  
  std::cout << "best_score = " << best_score << "\n";
  return std::make_pair(choices[gen() % choices.size()], best_score);
}

void gen_polarity (Z3_context &main_ctx) {

  polarity.clear();
  ASTMap.clear();
  std::vector<std::pair<std::string, std::pair<int,int> > > forcebits;

  int idx = 0;
  for (auto tmp_ : polarity_expr) {
    // [node, size]
    Z3_ast node = tmp_.first;
    unsigned size = tmp_.second;

    std::string s(size, '1');
    bool is_varible = ((Z3_is_app(main_ctx, node)) && (Z3_get_app_num_args(main_ctx, Z3_to_app(main_ctx, node)) == 0));
    // bool is_varible = true;
    std::vector<std::pair<int,int>> vec;
    for (unsigned i = 0; i < size; i ++, idx ++) {
      int p = count_covered_times[0][idx];
      int q = count_covered_times[1][idx];

      if (is_varible && force_bit && (p == 0 || q == 0)) {
        std::string name = Z3_ast_to_string(main_ctx, node);
        forcebits.emplace_back(name, std::make_pair(i, p == 0 ? 0 : 1));
      }

      if (p + q == 0) {
      }
      else {
        if ((!is_varible) && p && q) {
          s[i] = '2'; // 不做限制
          continue ;
        }
        if (gen() % (p + q) < q)  // 0
          s[i] = '0';
      }
      vec.emplace_back(p, q);
    }
    if (UsePolarityBranch)
      polarity.emplace_back(node, s);
    
    if (UsePolaritySeed && (Z3_is_app(main_ctx, node)) && (Z3_get_app_num_args(main_ctx, Z3_to_app(main_ctx, node)) == 0) 
      && /*(vec.size() == 1 || vec[i].size() == 32 || vec[i].size() == 64)*/ vec.size() <= 64) {
      std::string name = Z3_ast_to_string(main_ctx, node);
    //   std::cout << "varible: " << name << "\n";
      ASTMap[name] = vec;
    }
  }
  
  if (UseFuzzingGuidance && force_bit) {
    std::vector<std::pair<int,int>> vec_seed;
    vec_seed.push_back(std::make_pair(gen(), gen()));
    ASTMap["0.0(seed)"] = vec_seed;

    std::vector<std::pair<int,int>> vec_hyperparameter;
    vec_hyperparameter.emplace_back(FuzzContextMaxLen, MustRatio);
    vec_hyperparameter.emplace_back(KeyProb, NotKeyProb);
    ASTMap["0.0(hyperparameter)"] = vec_hyperparameter;
  }
  
  if (force_bit && !forcebits.empty()) {
    int c = gen() % forcebits.size();
    std::vector<std::pair<int,int>> vec_force;
    vec_force.emplace_back(forcebits[c].second);
    ASTMap["0.0forcebit" + forcebits[c].first] = vec_force;
  }
}

bool post_opt_bitwuzla () {
  return false;
}

bool post_opt_fuzzing (const char* arg1, void* arg2, int round, Model* model_org, int score_org, Z3_context &z3Context_org, Z3_context &main_ctx) {

  std::cout << "post_opt_fuzzing\n";

  // gen polarity:
  polarity.clear();
  ASTMap.clear();

  int idx = 0;
  for (auto tmp_ : polarity_expr) {
    // [node, size]
    Z3_ast node = tmp_.first;
    unsigned size = tmp_.second;

    std::string s(size, '1');
    std::vector<std::pair<int,int>> vec;
    
    auto expr = Z3_translate(main_ctx, node, z3Context_org);
    Z3ASTHandle e(expr, z3Context_org);
    Z3_sort_kind kind = e.getSort().getKind();
    auto val = model_org->evaluate(e, true);

    if (kind == Z3_BOOL_SORT)
      s[0] = val.isTrue() ? '1' : '0';
    else if (kind == Z3_BV_SORT) {
      auto &bv = val;
      for (unsigned i = 0; i < size; i ++) {
        Z3ASTHandle b = model_org->evaluate(Z3ASTHandle(Z3_mk_extract(z3Context_org, i, i, bv), z3Context_org), true);
        s[i] = b.toStr()[2];
      }
    }
    else if (kind == Z3_FLOATING_POINT_SORT) {
      
      Z3ASTHandle isnan = model_org->evaluate(Z3ASTHandle(Z3_mk_fpa_is_nan(z3Context_org, val), z3Context_org), true);

      if (isnan.isTrue()) {
        for (unsigned i = 0; i < size; i ++)
          s[i] = i < val.getSort().getFloatingPointSignificandBitWidth() - 2 || i == size - 1  ? '0' : '1';
      }
      else {
        Z3ASTHandle bv = model_org->evaluate(Z3ASTHandle(Z3_mk_fpa_to_ieee_bv(z3Context_org, val), z3Context_org), true);
        for (unsigned i = 0; i < size; i ++) {
          Z3ASTHandle b = model_org->evaluate(Z3ASTHandle(Z3_mk_extract(z3Context_org, i, i, bv), z3Context_org), true);
          s[i] = b.toStr()[2];
        }
      }
    }

    bool is_varible = ((Z3_is_app(main_ctx, node)) && (Z3_get_app_num_args(main_ctx, Z3_to_app(main_ctx, node)) == 0));


    for (unsigned i = 0; i < size; i ++, idx ++) {
      if (s[i] == '1')
        // vec.emplace_back(0, 1);
	      vec.emplace_back(1, 0);
      else
        // vec.emplace_back(1, 0);
	      vec.emplace_back(0, 1);
      
      if (! is_varible)
        continue ;

      int p = count_covered_times[0][idx];
      int q = count_covered_times[1][idx];
      if (post_opt_fuzzing_force && p == 0 && s[i] == '0') {
        std::string name = Z3_ast_to_string(main_ctx, node);
        std::vector<std::pair<int,int> > vec_force;
        vec_force.emplace_back(i, 0);
        ASTMap["0.0forcebit" + name] = vec_force;
      }
      else if (post_opt_fuzzing_force && q == 0 && s[i] == '1') {
        std::string name = Z3_ast_to_string(main_ctx, node);
        std::vector<std::pair<int,int> > vec_force;
        vec_force.emplace_back(i, 1);
        ASTMap["0.0forcebit" + name] = vec_force;
      }
    }

    polarity.emplace_back(node, s);

    if (UsePolaritySeed && (Z3_is_app(main_ctx, node)) && (Z3_get_app_num_args(main_ctx, Z3_to_app(main_ctx, node)) == 0) 
      && /*(vec.size() == 1 || vec[i].size() == 32 || vec[i].size() == 64)*/ vec.size() <= 64) {
      std::string name = Z3_ast_to_string(main_ctx, node);
      ASTMap[name] = vec;
    }
  }

  if (UseFuzzingGuidance) {
    std::vector<std::pair<int,int>> vec_seed;
    vec_seed.push_back(std::make_pair(gen(), gen()));
    ASTMap["0.0(seed)"] = vec_seed;

    std::vector<std::pair<int,int>> vec_hyperparameter;
    vec_hyperparameter.emplace_back(FuzzContextMaxLen, MustRatio);
    vec_hyperparameter.emplace_back(KeyProb, NotKeyProb);
    ASTMap["0.0(hyperparameter)"] = vec_hyperparameter;
  }
  

  // fuzzing
  JFSContextConfig ctxCfg;
  ctxCfg.verbosity = Verbosity;
  ctxCfg.gathericStatistics = (StatsFilename != "");
  ctxCfg.seed = Seed + round;

  JFSContext ctx(ctxCfg);

  if (!(ExportModelPct >= 0 && ExportModelPct <= 100)){
        ctx.getErrorStream()
            << "Invalid range for ExportModelPct\n";
        abort();
  }


  std::chrono::steady_clock::time_point fuzzingTimeBegin = std::chrono::steady_clock::now();

  ToolErrorHandler toolHandler(/*ignoreCanceled*/ true);
  ScopedJFSContextErrorHandler errorHandler(ctx, &toolHandler);

  std::unique_ptr<llvm::raw_fd_ostream> sfStorage;
  llvm::raw_ostream* sf = nullptr;
  if (StatsFilename != "") {
    // Open stats file early so we fail early if it can't be opened
    std::error_code ec;
    if (StatsFilename == "-") {
      // We have to handle stdout specially. We use `outs()` which means
      // we can't also create a separate llvm::raw_fd_ostream() otherwise
      // we'll close the file twice.
      sf = &(llvm::outs());
    } else {
      sfStorage.reset(
          new llvm::raw_fd_ostream(StatsFilename, ec, llvm::sys::fs::F_Excl));
      if (ec) {
        ctx.getErrorStream()
            << jfs::support::getMessageForFailedOpenFileForWriting(
                   StatsFilename, ec);
        return 1;
      }
      sf = sfStorage.get();
    }
  }

  // Create parser
  SMTLIB2Parser parser(ctx);
  // Create pass manager
  QueryPassManager pm;

  // Create working directory and solver
  std::string pathToExecutable = llvm::sys::fs::getMainExecutable(arg1, arg2);

  auto wd = makeWorkingDirectory(ctx);
  std::unique_ptr<Solver> solver(makeSolver(ctx, wd, pathToExecutable));

  // Now set up cancel/interrupt handlers. We do this now so that all the
  // objects we need to interact with at cancellation time can be captured in
  // lambda.
  std::atomic<bool> parsingDone(false);
  std::atomic<bool> fuzzingDone(false);
  cancelFn = [&parsingDone, &solver, &pm, &ctx, &fuzzingDone]() {
    // Actions to perform if cancellation is requested
    IF_VERB(ctx, ctx.getDebugStream() << "(cancelling)\n");
    if (!parsingDone) {
      // HACK: We can't interrupt parsing so we have to just
      // do a best effort here and try to exit cleanly.
      // FIXME: We need to clean up the empty working directory.
      llvm::outs() << "unknown\n";
      exit(0);
    }
    if (!fuzzingDone){
      // This check is useful for sampling mode.
      // The solver may finish earlier due to the maximum number 
      // of samples instead of the time bound.
      pm.cancel();
      solver->cancel();
    }
  };

  // Setup interrupt handler. This basically just calls
  // cancelFn.
  llvm::sys::SetInterruptFunction(handleInterrupt);

  // Apply timeout
  jfs::support::ScopedTimer timer(MaxTime, [&ctx]() {
    IF_VERB(ctx, ctx.getDebugStream() << "(timeout)\n");
    cancelFn();
  });

  // Parse query
  std::shared_ptr<Query> query;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser starting)\n");
  {
    JFS_SM_TIMER(parse_query, ctx);
    auto bufferOrError = llvm::MemoryBuffer::getFileOrSTDIN(InputFilename);
    if (auto error = bufferOrError.getError()) {
      ctx.getErrorStream() << jfs::support::getMessageForFailedOpenFileOrSTDIN(
          InputFilename, error);
      return 1;
    }
    auto buffer(std::move(bufferOrError.get()));
    // NOTE: the ToolErrorHandler will deal with parsing errors.
    query = parser.parseMemoryBuffer(std::move(buffer));
  }
  parsingDone = true;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser finished)\n");
  std::unique_ptr<Query> originalQuery;
  if (ValidateModel || ExportModel) {
    // When we perform model validation we should do so with respect
    // to the original query. The query gets modified in place by the
    // passes so we have to make a copy.
    originalQuery.reset(new Query(*query));
  }
  if (Verbosity > 10)
    ctx.getDebugStream() << *query;

  // FIXME: We need a better way to control this on the command line, like
  // we can do with `jfs-opt`.
  // Run standard transformations
  if (!DisableStandardPasses) {
    if (ShortStandardPasses){
      AddShortStandardPasses(pm);
    } else {
      AddStandardPasses(pm);
    }
    pm.run(*query, polarity, main_ctx);
    if (Verbosity > 10)
      ctx.getDebugStream() << *query;
  }

  if (Verbosity > 0)
    ctx.getDebugStream() << "(using solver \"" << solver->getName() << "\")\n";

  int toolExitCode = 0;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving started\n";
  auto response = solver->solve(*query, /*produceModel=*/shouldRequestModel(), polarity, main_ctx, ASTMap);
  fuzzingDone = true;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving finished\n";

  std::chrono::steady_clock::time_point fuzzingTimeEnd = std::chrono::steady_clock::now();
  auto fuzzingTimeSeconds = std::chrono::duration_cast<std::chrono::seconds> (fuzzingTimeEnd - fuzzingTimeBegin).count();
  std::ofstream fuzzingTimeFile(std::string(wd->getPath().data()) + "/" + "fuzzing-time.csv");
  if (fuzzingTimeFile.is_open()) {
    fuzzingTimeFile << fuzzingTimeSeconds;
    fuzzingTimeFile.flush();
    fuzzingTimeFile.close();
  }

  if (Verbosity > 0) {
    ctx.getDebugStream() << "(" << solver->getName() << " responded with "
                         << SolverResponse::getSatString(response->sat)
                         << ")\n";
  }

  if (response->sat == SolverResponse::SAT && (GetModel || ValidateModel || DebugSaveModel) && !ExportModel) {

    for (size_t modelIndex=0; modelIndex < response->getModelCount(); modelIndex++){
      auto model = response->getModel(modelIndex);
      // Print the found model
      if (model) {
        // Convert the model if necessary so it satifies the constraints
        // originally given.
        bool convertModelSuccess = pm.convertModel(model);
        if (!convertModelSuccess) {
          ctx.raiseFatalError("Failed to convert model");
        }
        ModelPrintOptions mpo;
        // Sort the declarations so they are listed in a deterministic order.
        mpo.sortDecls = true;

        // Validate model if requested
        if (ValidateModel) {
          assert(originalQuery.get() != nullptr);
          ModelValidator validator;
          ModelValidationOptions mvo;
          mvo.warnOnVariablesMissingAssignment = true;
          mvo.assertCrashOnInvalidAssignment = CrashOnInvalidModel;
          validator.validate(*originalQuery, model, &mvo);
          if (validator.getNumberOfFailures() > 0) {
            ctx.getErrorStream() << "(error model validation failed:\n"
                                << validator.toStr() << "\n)";
            toolExitCode = 1;
          } else {
            IF_VERB(ctx, ctx.getDebugStream()
                            << "(model validation succeeded)\n");
          }
        }
      } else {
        // Don't bail out here because we may want to still record stats.
        ctx.getErrorStream() << "(error Failed to get model)\n";
        toolExitCode = 1;
      }
    }
  }

  int64_t exportPMConvertModelsSeconds = 0;
  std::vector<Model*> selectedModels = std::move(selectModels(response.get(), pm, exportPMConvertModelsSeconds, ctx));
  ModelPrintOptions mpo; mpo.sortDecls = true;
  auto& jfsCtx = originalQuery->getContext();
  auto z3Context = jfsCtx.getZ3Ctx();

  // auto [choice, score] = choose_best_sample(selectedModels, z3Context);
  auto tmp_ = choose_best_sample(selectedModels, z3Context);
  int choice = tmp_.first;
  int score = tmp_.second;

  std::cout << "score_org = " << score_org << ", score = " << score << '\n';
  if (choice < 0 || score <= score_org)
    return false;
  auto model =  selectedModels[choice];
  std::cout << model->getSMTLIBString(&mpo) << std::endl << std::endl;
  std::cout << "post_opt_fuzzing success\n";

  covered_AST_bits_num += score;
  update_info(model, z3Context);

  std::cout << "round = " << round << ", covered_AST_bits_num = " << covered_AST_bits_num << "\n";
  return true;
}


int generate_one_sample (Z3_context &main_ctx, const char* arg1, void* arg2, int round) {

  if ((UsePolarityBranch || UsePolaritySeed) && round > 0)
    gen_polarity (main_ctx);

  // Create context
  JFSContextConfig ctxCfg;
  ctxCfg.verbosity = Verbosity;
  ctxCfg.gathericStatistics = (StatsFilename != "");
  ctxCfg.seed = Seed + round;

  JFSContext ctx(ctxCfg);

  if (!(ExportModelPct >= 0 && ExportModelPct <= 100)){
        ctx.getErrorStream()
            << "Invalid range for ExportModelPct\n";
        abort();
  }


  std::chrono::steady_clock::time_point fuzzingTimeBegin = std::chrono::steady_clock::now();

  ToolErrorHandler toolHandler(/*ignoreCanceled*/ true);
  ScopedJFSContextErrorHandler errorHandler(ctx, &toolHandler);

  std::unique_ptr<llvm::raw_fd_ostream> sfStorage;
  llvm::raw_ostream* sf = nullptr;
  if (StatsFilename != "") {
    // Open stats file early so we fail early if it can't be opened
    std::error_code ec;
    if (StatsFilename == "-") {
      // We have to handle stdout specially. We use `outs()` which means
      // we can't also create a separate llvm::raw_fd_ostream() otherwise
      // we'll close the file twice.
      sf = &(llvm::outs());
    } else {
      sfStorage.reset(
          new llvm::raw_fd_ostream(StatsFilename, ec, llvm::sys::fs::F_Excl));
      if (ec) {
        ctx.getErrorStream()
            << jfs::support::getMessageForFailedOpenFileForWriting(
                   StatsFilename, ec);
        return 1;
      }
      sf = sfStorage.get();
    }
  }

  // Create parser
  SMTLIB2Parser parser(ctx);
  // Create pass manager
  QueryPassManager pm;

  // Create working directory and solver
  std::string pathToExecutable = llvm::sys::fs::getMainExecutable(arg1, arg2);

  auto wd = makeWorkingDirectory(ctx);
  std::unique_ptr<Solver> solver(makeSolver(ctx, wd, pathToExecutable));

  // Now set up cancel/interrupt handlers. We do this now so that all the
  // objects we need to interact with at cancellation time can be captured in
  // lambda.
  std::atomic<bool> parsingDone(false);
  std::atomic<bool> fuzzingDone(false);
  cancelFn = [&parsingDone, &solver, &pm, &ctx, &fuzzingDone]() {
    // Actions to perform if cancellation is requested
    IF_VERB(ctx, ctx.getDebugStream() << "(cancelling)\n");
    if (!parsingDone) {
      // HACK: We can't interrupt parsing so we have to just
      // do a best effort here and try to exit cleanly.
      // FIXME: We need to clean up the empty working directory.
      llvm::outs() << "unknown\n";
      exit(0);
    }
    if (!fuzzingDone){
      // This check is useful for sampling mode.
      // The solver may finish earlier due to the maximum number 
      // of samples instead of the time bound.
      pm.cancel();
      solver->cancel();
    }
  };

  // Setup interrupt handler. This basically just calls
  // cancelFn.
  llvm::sys::SetInterruptFunction(handleInterrupt);

  // Apply timeout
  jfs::support::ScopedTimer timer(MaxTime, [&ctx]() {
    IF_VERB(ctx, ctx.getDebugStream() << "(timeout)\n");
    cancelFn();
  });

  // Parse query
  std::shared_ptr<Query> query;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser starting)\n");
  {
    JFS_SM_TIMER(parse_query, ctx);
    auto bufferOrError = llvm::MemoryBuffer::getFileOrSTDIN(InputFilename);
    if (auto error = bufferOrError.getError()) {
      ctx.getErrorStream() << jfs::support::getMessageForFailedOpenFileOrSTDIN(
          InputFilename, error);
      return 1;
    }
    auto buffer(std::move(bufferOrError.get()));
    // NOTE: the ToolErrorHandler will deal with parsing errors.
    query = parser.parseMemoryBuffer(std::move(buffer));
  }
  parsingDone = true;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser finished)\n");
  std::unique_ptr<Query> originalQuery;
  if (ValidateModel || ExportModel) {
    // When we perform model validation we should do so with respect
    // to the original query. The query gets modified in place by the
    // passes so we have to make a copy.
    originalQuery.reset(new Query(*query));
  }
  if (Verbosity > 10)
    ctx.getDebugStream() << *query;

  // FIXME: We need a better way to control this on the command line, like
  // we can do with `jfs-opt`.
  // Run standard transformations
  if (!DisableStandardPasses) {
    if (ShortStandardPasses){
      AddShortStandardPasses(pm);
    } else {
      AddStandardPasses(pm);
    }
    pm.run(*query, polarity, main_ctx);
    if (Verbosity > 10)
      ctx.getDebugStream() << *query;
  }

  if (Verbosity > 0)
    ctx.getDebugStream() << "(using solver \"" << solver->getName() << "\")\n";

  int toolExitCode = 0;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving started\n";
  auto response = solver->solve(*query, /*produceModel=*/shouldRequestModel(), polarity, main_ctx, ASTMap);
  fuzzingDone = true;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving finished\n";

  std::chrono::steady_clock::time_point fuzzingTimeEnd = std::chrono::steady_clock::now();
  auto fuzzingTimeSeconds = std::chrono::duration_cast<std::chrono::seconds> (fuzzingTimeEnd - fuzzingTimeBegin).count();
  std::ofstream fuzzingTimeFile(std::string(wd->getPath().data()) + "/" + "fuzzing-time.csv");
  if (fuzzingTimeFile.is_open()) {
    fuzzingTimeFile << fuzzingTimeSeconds;
    fuzzingTimeFile.flush();
    fuzzingTimeFile.close();
  }

  if (Verbosity > 0) {
    ctx.getDebugStream() << "(" << solver->getName() << " responded with "
                         << SolverResponse::getSatString(response->sat)
                         << ")\n";
  }

  if (response->sat == SolverResponse::SAT && (GetModel || ValidateModel || DebugSaveModel) && !ExportModel) {

    for (size_t modelIndex=0; modelIndex < response->getModelCount(); modelIndex++){
      auto model = response->getModel(modelIndex);
      // Print the found model
      if (model) {
        // Convert the model if necessary so it satifies the constraints
        // originally given.
        bool convertModelSuccess = pm.convertModel(model);
        if (!convertModelSuccess) {
          ctx.raiseFatalError("Failed to convert model");
        }
        ModelPrintOptions mpo;
        // Sort the declarations so they are listed in a deterministic order.
        mpo.sortDecls = true;

        // Validate model if requested
        if (ValidateModel) {
          assert(originalQuery.get() != nullptr);
          ModelValidator validator;
          ModelValidationOptions mvo;
          mvo.warnOnVariablesMissingAssignment = true;
          mvo.assertCrashOnInvalidAssignment = CrashOnInvalidModel;
          validator.validate(*originalQuery, model, &mvo);
          if (validator.getNumberOfFailures() > 0) {
            ctx.getErrorStream() << "(error model validation failed:\n"
                                << validator.toStr() << "\n)";
            toolExitCode = 1;
          } else {
            IF_VERB(ctx, ctx.getDebugStream()
                            << "(model validation succeeded)\n");
          }
        }
      } else {
        // Don't bail out here because we may want to still record stats.
        ctx.getErrorStream() << "(error Failed to get model)\n";
        toolExitCode = 1;
      }
    }
  }

  int64_t exportPMConvertModelsSeconds = 0;
  std::vector<Model*> selectedModels = std::move(selectModels(response.get(), pm, exportPMConvertModelsSeconds, ctx));
  ModelPrintOptions mpo; mpo.sortDecls = true;
  auto& jfsCtx = originalQuery->getContext();
  auto z3Context = jfsCtx.getZ3Ctx();

  // auto [choice, score] = choose_best_sample(selectedModels, z3Context);
  auto tmp_ = choose_best_sample(selectedModels, z3Context);
  int choice = tmp_.first;
  int score = tmp_.second;

  std::cout << choice << "\n";
  if (choice < 0)
    return 1;
  auto model =  selectedModels[choice];
  std::cout << model->getSMTLIBString(&mpo) << std::endl << std::endl;

  bool postopt_success = false;
  if (post_opt_type == 1) // bitwuzla
    postopt_success = post_opt_bitwuzla ();
  
  else if (post_opt_type == 2) //
    postopt_success = post_opt_fuzzing (arg1, arg2, round, model, score, z3Context, main_ctx);

  if (! postopt_success) {
    covered_AST_bits_num += score;
    update_info(model, z3Context);
    std::cout << "round = " << round << ", covered_AST_bits_num = " << covered_AST_bits_num << "\n";
  }
  
  return toolExitCode;
}

int update_samples (const std::vector<Model*> &selectedModels, Z3_context &z3Context) {

  std::cerr << "update_samples\n";

  thisround = MyBitSet(AST_bits_num << 1);

  int sz = selectedModels.size(), new_covered = 0;
  for (int i = 0; i < sz; i ++) {
    auto &model = selectedModels[i];
    new_covered += update_info(model, z3Context);
  }

  // thisround.Free();

  std::cerr << "update_samples end\n";

  return new_covered;
}

int sampling (Z3_context &main_ctx, const char* arg1, void* arg2, int round) {

  if (round > 0)
    gen_polarity (main_ctx);

  JFSContextConfig ctxCfg;
  ctxCfg.verbosity = Verbosity;
  ctxCfg.gathericStatistics = (StatsFilename != "");
  ctxCfg.seed = Seed + round + gen();

  JFSContext ctx(ctxCfg);

  if (!(ExportModelPct >= 0 && ExportModelPct <= 100)){
        ctx.getErrorStream()
            << "Invalid range for ExportModelPct\n";
        abort();
  }


  std::chrono::steady_clock::time_point fuzzingTimeBegin = std::chrono::steady_clock::now();

  ToolErrorHandler toolHandler(/*ignoreCanceled*/ true);
  ScopedJFSContextErrorHandler errorHandler(ctx, &toolHandler);

  std::unique_ptr<llvm::raw_fd_ostream> sfStorage;
  llvm::raw_ostream* sf = nullptr;
  if (StatsFilename != "") {
    // Open stats file early so we fail early if it can't be opened
    std::error_code ec;
    if (StatsFilename == "-") {
      // We have to handle stdout specially. We use `outs()` which means
      // we can't also create a separate llvm::raw_fd_ostream() otherwise
      // we'll close the file twice.
      sf = &(llvm::outs());
    } else {
      sfStorage.reset(
          new llvm::raw_fd_ostream(StatsFilename, ec, llvm::sys::fs::F_Excl));
      if (ec) {
        ctx.getErrorStream()
            << jfs::support::getMessageForFailedOpenFileForWriting(
                   StatsFilename, ec);
        return 1;
      }
      sf = sfStorage.get();
    }
  }

  // Create parser
  SMTLIB2Parser parser(ctx);
  // Create pass manager
  QueryPassManager pm;

  // Create working directory and solver
  std::string pathToExecutable = llvm::sys::fs::getMainExecutable(arg1, arg2);

  auto wd = makeWorkingDirectory(ctx);
  std::unique_ptr<Solver> solver(makeSolver(ctx, wd, pathToExecutable));

  // Now set up cancel/interrupt handlers. We do this now so that all the
  // objects we need to interact with at cancellation time can be captured in
  // lambda.
  std::atomic<bool> parsingDone(false);
  std::atomic<bool> fuzzingDone(false);
  cancelFn = [&parsingDone, &solver, &pm, &ctx, &fuzzingDone]() {
    // Actions to perform if cancellation is requested
    IF_VERB(ctx, ctx.getDebugStream() << "(cancelling)\n");
    if (!parsingDone) {
      // HACK: We can't interrupt parsing so we have to just
      // do a best effort here and try to exit cleanly.
      // FIXME: We need to clean up the empty working directory.
      llvm::outs() << "unknown\n";
      exit(0);
    }
    if (!fuzzingDone){
      // This check is useful for sampling mode.
      // The solver may finish earlier due to the maximum number 
      // of samples instead of the time bound.
      pm.cancel();
      solver->cancel();
    }
  };

  // Setup interrupt handler. This basically just calls
  // cancelFn.
  llvm::sys::SetInterruptFunction(handleInterrupt);

  // Apply timeout
  jfs::support::ScopedTimer timer(MaxTime, [&ctx]() {
    IF_VERB(ctx, ctx.getDebugStream() << "(timeout)\n");
    cancelFn();
  });

  // Parse query
  std::shared_ptr<Query> query;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser starting)\n");
  {
    JFS_SM_TIMER(parse_query, ctx);
    auto bufferOrError = llvm::MemoryBuffer::getFileOrSTDIN(InputFilename);
    if (auto error = bufferOrError.getError()) {
      ctx.getErrorStream() << jfs::support::getMessageForFailedOpenFileOrSTDIN(
          InputFilename, error);
      return 1;
    }
    auto buffer(std::move(bufferOrError.get()));
    // NOTE: the ToolErrorHandler will deal with parsing errors.
    query = parser.parseMemoryBuffer(std::move(buffer));
  }
  parsingDone = true;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser finished)\n");
  std::unique_ptr<Query> originalQuery;
  if (ValidateModel || ExportModel) {
    // When we perform model validation we should do so with respect
    // to the original query. The query gets modified in place by the
    // passes so we have to make a copy.
    originalQuery.reset(new Query(*query));
  }
  if (Verbosity > 10)
    ctx.getDebugStream() << *query;

  // FIXME: We need a better way to control this on the command line, like
  // we can do with `jfs-opt`.
  // Run standard transformations
  if (!DisableStandardPasses) {
    if (ShortStandardPasses){
      AddShortStandardPasses(pm);
    } else {
      AddStandardPasses(pm);
    }
    pm.run(*query, polarity, main_ctx);
    if (Verbosity > 10)
      ctx.getDebugStream() << *query;
  }

  if (Verbosity > 0)
    ctx.getDebugStream() << "(using solver \"" << solver->getName() << "\")\n";

  int toolExitCode = 0;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving started\n";
  auto response = solver->solve(*query, /*produceModel=*/shouldRequestModel(), polarity, main_ctx, ASTMap);
  fuzzingDone = true;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving finished\n";

  std::chrono::steady_clock::time_point fuzzingTimeEnd = std::chrono::steady_clock::now();
  auto fuzzingTimeSeconds = std::chrono::duration_cast<std::chrono::seconds> (fuzzingTimeEnd - fuzzingTimeBegin).count();
  std::ofstream fuzzingTimeFile(std::string(wd->getPath().data()) + "/" + "fuzzing-time.csv");
  if (fuzzingTimeFile.is_open()) {
    fuzzingTimeFile << fuzzingTimeSeconds;
    fuzzingTimeFile.flush();
    fuzzingTimeFile.close();
  }

  if (Verbosity > 0) {
    ctx.getDebugStream() << "(" << solver->getName() << " responded with "
                         << SolverResponse::getSatString(response->sat)
                         << ")\n";
  }

  if (response->sat == SolverResponse::SAT && (GetModel || ValidateModel || DebugSaveModel) && !ExportModel) {

    for (size_t modelIndex=0; modelIndex < response->getModelCount(); modelIndex++){
      auto model = response->getModel(modelIndex);
      // Print the found model
      if (model) {
        // Convert the model if necessary so it satifies the constraints
        // originally given.
        bool convertModelSuccess = pm.convertModel(model);
        if (!convertModelSuccess) {
          ctx.raiseFatalError("Failed to convert model");
        }
        ModelPrintOptions mpo;
        // Sort the declarations so they are listed in a deterministic order.
        mpo.sortDecls = true;

        // Validate model if requested
        if (ValidateModel) {
          assert(originalQuery.get() != nullptr);
          ModelValidator validator;
          ModelValidationOptions mvo;
          mvo.warnOnVariablesMissingAssignment = true;
          mvo.assertCrashOnInvalidAssignment = CrashOnInvalidModel;
          validator.validate(*originalQuery, model, &mvo);
          if (validator.getNumberOfFailures() > 0) {
            ctx.getErrorStream() << "(error model validation failed:\n"
                                << validator.toStr() << "\n)";
            toolExitCode = 1;
          } else {
            IF_VERB(ctx, ctx.getDebugStream()
                            << "(model validation succeeded)\n");
          }
        }
      } else {
        // Don't bail out here because we may want to still record stats.
        ctx.getErrorStream() << "(error Failed to get model)\n";
        toolExitCode = 1;
      }
    }
  }

  if (response->sat != SolverResponse::SAT) {
    return -1;
  }

  int64_t exportPMConvertModelsSeconds = 0;
  std::vector<Model*> selectedModels = selectModels(response.get(), pm, exportPMConvertModelsSeconds, ctx);
  ModelPrintOptions mpo; mpo.sortDecls = true;
  auto& jfsCtx = originalQuery->getContext();
  auto z3Context = jfsCtx.getZ3Ctx();
  
  return update_samples(selectedModels, z3Context);

}

void just_remove () {
    
    int covered = 0;
    MyBitSet bitmap(AST_bits_num << 1);

    std::vector<int> about_to_remove;
    for (unsigned i = 0; i < models.size(); i ++) {
        bitmap |= covered_ASTbits_array[i];
        // bitmap.print();
        int one = bitmap.getone();
        if (one > covered) {
            final_models.push_back(i);
            covered = one;
            std::cout << "sample " << final_models.size() << " covered " << covered << " AST-bits\n";
        } else about_to_remove.push_back(i);
    }

    if (NoOptimizeFlag) {
      final_models.insert(final_models.end(), about_to_remove.begin(), about_to_remove.end());
    }
}

int get_score_weight (const MyBitSet& bitmap, const MyBitSet& already) {
  int score = 0;
  for (int i = 0; i < (AST_bits_num << 1); i ++)
    if (bitmap.get(i) && (! already.get(i)))
      score += UseWeight ? weight[i] : 1;
  return BinaryScoreFlag ? score > 0 : score;
}

std::pair<int, int> get_score_ifremove (const MyBitSet& bitmap) {
  std::pair<int, int> score = std::make_pair(0, 0);
  for (int i = 0; i < (AST_bits_num << 1); i ++)
    if (bitmap.get(i)) {
      if (covered_times[i] == 1)
        score.first += UseWeight ? weight[i] : 1;
      else if (covered_times[i] == 2)
        score.second += UseWeight ? weight[i] : 1;
    }
  if (BinaryScoreFlag)
    score.first = std::min(score.first, 1),
    score.second = std::min(score.second, 1);
  return score;
}

int get_which_remove_greedy () {
  // return 0;
  std::pair<int, int> mn_score = std::make_pair(-1, -1);
  std::vector<int> choices;

  for (unsigned i = 0; i < final_models.size(); i ++) {
    std::pair<int, int> score = get_score_ifremove(covered_ASTbits_array[i]);
    if (mn_score.first == -1 || score < mn_score) {
      mn_score = score;
      choices.clear(); choices.push_back(i);
    }
    else if (mn_score == score)
      choices.push_back(i);
  }

  int ran = gen() % choices.size();
  return choices[ran];
}

int get_which_remove_random () {
  return gen() % final_models.size();
}

void remove(int ord) {
  int idx = final_models[ord];
  if (ord != final_models.size() - 1)
    std::swap(final_models[ord], final_models[final_models.size() - 1]);
  final_models.pop_back();

  for (int i = 0; i < (AST_bits_num << 1); i ++)
    if (covered_ASTbits_array[idx].get(i) == 1) {
      covered_times[i] --;
      if (covered_times[i] == 0) {
        uncovered.push_back(idx);
        // fcovered.unset(idx);
      }
    }
}

std::pair<int,int> get_score_ifreplace(const MyBitSet& bitmap_org, const MyBitSet& bitmap_new) {
  std::pair<int, int> score = std::make_pair(0, 0);
  for (int i = 0; i < (AST_bits_num << 1); i ++) {
    if (bitmap_org.get(i)) {
      if (bitmap_new.get(i));
      else {
        if (covered_times[i] == 1)
          score.first --;
        else if (covered_times[i] == 2)
          score.second --;
      }
    }
    else if (bitmap_new.get(i)) {
      if (covered_times[i] == 0)
        score.first ++;
      else if (covered_times[i] == 1)
        score.second ++;
    }
  }
  return score;
}

void replace(int idi, int idj) {

  const MyBitSet& bitmap_org = covered_ASTbits_array[idi];
  const MyBitSet& bitmap_new = covered_ASTbits_array[idj];

  std::set<int> need_remove;

  for (int i = 0; i < (AST_bits_num << 1); i ++)
    if (bitmap_org.get(i)) {
      covered_times[i] --;
      if (covered_times[i] == 0 && (! bitmap_new.get(i))) {
        uncovered.push_back(i);
        // fcovered.unset(i);
      }
    }
  for (int i = 0; i < (AST_bits_num << 1); i ++)
    if (bitmap_new.get(i)) {
      covered_times[i] ++;
      if (covered_times[i] == 1) {
        need_remove.insert(i);
        // fcovered.set(i);
      }
    }

  for (int i = uncovered.size() - 1; i >= 0; i --)
    if (need_remove.find(uncovered[i]) != need_remove.end()) {
      if (i < uncovered.size() - 1)
        std::swap(uncovered[i], uncovered[uncovered.size() - 1]);
      uncovered.pop_back();
    }
  
  for (unsigned i = 0; i < final_models.size(); i ++)
    if (final_models[i] == idi) {
      final_models[i] = idj; break ;
    }

}

bool random_greedy_step (int cur_step) {

  int inf = 0x3f3f3f3f;
  std::pair<int, int> mx_score = std::make_pair(-inf, -inf);
  std::vector<std::pair<int, int> > choices;

  // drawback
  bool flag = false;
  if (gen() % 100 < 40) {

    int o = -1, i = -1, times = 20;
    while(times --) {
      o = gen() % final_models.size();
      i = final_models[o];
      if (cur_step - tabu_last_step[i] >= tabu_step)
        break ;
    }
    if (i == -1 || cur_step - tabu_last_step[i] < tabu_step)
      flag = true;
    
    else {
      for (unsigned j = 0; j < models.size(); j ++) if (i != j) {
        std::pair<int, int> score = get_score_ifreplace(covered_ASTbits_array[i], covered_ASTbits_array[j]);
        if (score.first > 0 && score > mx_score) {
          mx_score = score;
          choices.clear(); choices.push_back(std::make_pair(i, j));
        }
        else if(score == mx_score)
          choices.push_back(std::make_pair(i, j));
      }
    }
  }
  else
    flag = true;

  if (flag) {
    for (unsigned o = 0; o < final_models.size(); o ++) {
      int i = final_models[o];
      if (cur_step - tabu_last_step[i] < tabu_step)
        continue ;
      for (unsigned j = 0; j < models.size(); j ++) if (i != j) {
        std::pair<int, int> score = get_score_ifreplace(covered_ASTbits_array[i], covered_ASTbits_array[j]);
        if (score.first > 0 && score > mx_score) {
          mx_score = score;
          choices.clear(); choices.push_back(std::make_pair(o, j));
        }
        else if(score == mx_score)
          choices.push_back(std::make_pair(o, j));
      }
    }
  }

  if (mx_score.first < 0 || choices.empty()) {
    for (int b : uncovered)
      weight[b] += 1;
    
    // if (choices.empty())
      return 0;
  }

  int c = gen() % choices.size();
  tabu_last_step[choices[c].first] = tabu_last_step[choices[c].second] = cur_step;
  replace(choices[c].first, choices[c].second);
  return 1;
}

bool force_bit_step (const char* arg1, void* arg2, Z3_context &main_ctx, int cur_step) {

  std::cerr << "force_bit_step \n";

  // int o = gen() % final_models.size();
  // int ran = final_models[o];

  int o = -1, ran = -1;

  std::vector<int> valid_orders;
  for (unsigned i = 0; i < final_models.size(); i ++)
    if (cur_step - tabu_last_step[i] >= tabu_step)
      valid_orders.push_back(i);

  if (! valid_orders.empty())
    o = valid_orders[gen() % valid_orders.size()];
  else
    o = gen() % final_models.size();
  ran = final_models[o];

  // return ;

  // gen polarity:
  
  polarity.clear();
  ASTMap.clear();

  std::vector<std::pair<int,int>> vec_seed;
  vec_seed.push_back(std::make_pair(gen(), gen()));
  ASTMap["0.0(seed)"] = vec_seed;

  std::vector<std::pair<int,int>> vec_hyperparameter;
  vec_hyperparameter.emplace_back(FuzzContextMaxLen, MustRatio);
  vec_hyperparameter.emplace_back(KeyProb, NotKeyProb);
  ASTMap["0.0(hyperparameter)"] = vec_hyperparameter;

  std::vector<int> choices;
  for (int i : uncovered)
    if (offset[i >> 1] >= 0)
      choices.push_back(i);
  
  if (choices.empty()) {
    int mx_weight = 0;
    for (int i = 0; i < (AST_bits_num << 1); i ++)
      if (! covered_ASTbits_array[ran].get(i)) {
        if (! UseWeight) {
          choices.push_back(i); continue ;
        }

        if (weight[i] > mx_weight) {
          mx_weight = weight[i]; choices.clear(); choices.push_back(i);
        }
        else if (weight[i] == mx_weight)
          choices.push_back(i);
      }
  }

  int b = choices[gen() % choices.size()];
  int i = offset[b >> 1], v = (b & 1);
  // variableid offset

  std::vector<std::pair<int,int>> vec_force;
  vec_force.emplace_back(std::make_pair(offset[i], v));
  ASTMap["0.0forcebit" + Names[variableid[i]]] = vec_force;

  std::cerr << "0.0forcebit" + Names[variableid[i]] << ' '
	          << vec_force[0].first << ' ' << vec_force[0].second << '\n';
  
  // fuzzing
  JFSContextConfig ctxCfg;
  ctxCfg.verbosity = Verbosity;
  ctxCfg.gathericStatistics = (StatsFilename != "");
  ctxCfg.seed = gen();

  JFSContext ctx(ctxCfg);

  if (!(ExportModelPct >= 0 && ExportModelPct <= 100)){
        ctx.getErrorStream()
            << "Invalid range for ExportModelPct\n";
        abort();
  }


  std::chrono::steady_clock::time_point fuzzingTimeBegin = std::chrono::steady_clock::now();

  ToolErrorHandler toolHandler(/*ignoreCanceled*/ true);
  ScopedJFSContextErrorHandler errorHandler(ctx, &toolHandler);

  std::unique_ptr<llvm::raw_fd_ostream> sfStorage;
  llvm::raw_ostream* sf = nullptr;
  if (StatsFilename != "") {
    // Open stats file early so we fail early if it can't be opened
    std::error_code ec;
    if (StatsFilename == "-") {
      // We have to handle stdout specially. We use `outs()` which means
      // we can't also create a separate llvm::raw_fd_ostream() otherwise
      // we'll close the file twice.
      sf = &(llvm::outs());
    } else {
      sfStorage.reset(
          new llvm::raw_fd_ostream(StatsFilename, ec, llvm::sys::fs::F_Excl));
      if (ec) {
        ctx.getErrorStream()
            << jfs::support::getMessageForFailedOpenFileForWriting(
                   StatsFilename, ec);
        return 1;
      }
      sf = sfStorage.get();
    }
  }

  // Create parser
  SMTLIB2Parser parser(ctx);
  // Create pass manager
  QueryPassManager pm;

  // Create working directory and solver
  std::string pathToExecutable = llvm::sys::fs::getMainExecutable(arg1, arg2);

  auto wd = makeWorkingDirectory(ctx);
  std::unique_ptr<Solver> solver(makeSolver(ctx, wd, pathToExecutable));

  // Now set up cancel/interrupt handlers. We do this now so that all the
  // objects we need to interact with at cancellation time can be captured in
  // lambda.
  std::atomic<bool> parsingDone(false);
  std::atomic<bool> fuzzingDone(false);
  cancelFn = [&parsingDone, &solver, &pm, &ctx, &fuzzingDone]() {
    // Actions to perform if cancellation is requested
    IF_VERB(ctx, ctx.getDebugStream() << "(cancelling)\n");
    if (!parsingDone) {
      // HACK: We can't interrupt parsing so we have to just
      // do a best effort here and try to exit cleanly.
      // FIXME: We need to clean up the empty working directory.
      llvm::outs() << "unknown\n";
      exit(0);
    }
    if (!fuzzingDone){
      // This check is useful for sampling mode.
      // The solver may finish earlier due to the maximum number 
      // of samples instead of the time bound.
      pm.cancel();
      solver->cancel();
    }
  };

  // Setup interrupt handler. This basically just calls
  // cancelFn.
  llvm::sys::SetInterruptFunction(handleInterrupt);

  // Apply timeout
  jfs::support::ScopedTimer timer(MaxTime, [&ctx]() {
    IF_VERB(ctx, ctx.getDebugStream() << "(timeout)\n");
    cancelFn();
  });

  // Parse query
  std::shared_ptr<Query> query;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser starting)\n");
  {
    JFS_SM_TIMER(parse_query, ctx);
    auto bufferOrError = llvm::MemoryBuffer::getFileOrSTDIN(InputFilename);
    if (auto error = bufferOrError.getError()) {
      ctx.getErrorStream() << jfs::support::getMessageForFailedOpenFileOrSTDIN(
          InputFilename, error);
      return 1;
    }
    auto buffer(std::move(bufferOrError.get()));
    // NOTE: the ToolErrorHandler will deal with parsing errors.
    query = parser.parseMemoryBuffer(std::move(buffer));
  }
  parsingDone = true;
  IF_VERB(ctx, ctx.getDebugStream() << "(Parser finished)\n");
  std::unique_ptr<Query> originalQuery;
  if (ValidateModel || ExportModel) {
    // When we perform model validation we should do so with respect
    // to the original query. The query gets modified in place by the
    // passes so we have to make a copy.
    originalQuery.reset(new Query(*query));
  }
  if (Verbosity > 10)
    ctx.getDebugStream() << *query;

  // FIXME: We need a better way to control this on the command line, like
  // we can do with `jfs-opt`.
  // Run standard transformations
  if (!DisableStandardPasses) {
    if (ShortStandardPasses){
      AddShortStandardPasses(pm);
    } else {
      AddStandardPasses(pm);
    }
    pm.run(*query, polarity, main_ctx);
    if (Verbosity > 10)
      ctx.getDebugStream() << *query;
  }

  if (Verbosity > 0)
    ctx.getDebugStream() << "(using solver \"" << solver->getName() << "\")\n";

  int toolExitCode = 0;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving started\n";
  auto response = solver->solve(*query, /*produceModel=*/shouldRequestModel(), polarity, main_ctx, ASTMap);
  fuzzingDone = true;
  ctx.getWarningStream() << "[debug] " << getCurrentTimestamp() << " Solving finished\n";

  std::chrono::steady_clock::time_point fuzzingTimeEnd = std::chrono::steady_clock::now();
  auto fuzzingTimeSeconds = std::chrono::duration_cast<std::chrono::seconds> (fuzzingTimeEnd - fuzzingTimeBegin).count();
  std::ofstream fuzzingTimeFile(std::string(wd->getPath().data()) + "/" + "fuzzing-time.csv");
  if (fuzzingTimeFile.is_open()) {
    fuzzingTimeFile << fuzzingTimeSeconds;
    fuzzingTimeFile.flush();
    fuzzingTimeFile.close();
  }

  if (Verbosity > 0) {
    ctx.getDebugStream() << "(" << solver->getName() << " responded with "
                         << SolverResponse::getSatString(response->sat)
                         << ")\n";
  }

  if (response->sat == SolverResponse::SAT && (GetModel || ValidateModel || DebugSaveModel) && !ExportModel) {

    for (size_t modelIndex=0; modelIndex < response->getModelCount(); modelIndex++){
      auto model = response->getModel(modelIndex);
      // Print the found model
      if (model) {
        // Convert the model if necessary so it satifies the constraints
        // originally given.
        bool convertModelSuccess = pm.convertModel(model);
        if (!convertModelSuccess) {
          ctx.raiseFatalError("Failed to convert model");
        }
        ModelPrintOptions mpo;
        // Sort the declarations so they are listed in a deterministic order.
        mpo.sortDecls = true;

        // Validate model if requested
        if (ValidateModel) {
          assert(originalQuery.get() != nullptr);
          ModelValidator validator;
          ModelValidationOptions mvo;
          mvo.warnOnVariablesMissingAssignment = true;
          mvo.assertCrashOnInvalidAssignment = CrashOnInvalidModel;
          validator.validate(*originalQuery, model, &mvo);
          if (validator.getNumberOfFailures() > 0) {
            ctx.getErrorStream() << "(error model validation failed:\n"
                                << validator.toStr() << "\n)";
            toolExitCode = 1;
          } else {
            IF_VERB(ctx, ctx.getDebugStream()
                            << "(model validation succeeded)\n");
          }
        }
      } else {
        // Don't bail out here because we may want to still record stats.
        ctx.getErrorStream() << "(error Failed to get model)\n";
        toolExitCode = 1;
      }
    }
  }

  int64_t exportPMConvertModelsSeconds = 0;
  std::vector<Model*> selectedModels = std::move(selectModels(response.get(), pm, exportPMConvertModelsSeconds, ctx));
  ModelPrintOptions mpo; mpo.sortDecls = true;
  auto& jfsCtx = originalQuery->getContext();
  auto z3Context = jfsCtx.getZ3Ctx();
  
  int last = covered_ASTbits_array.size();
  int sz = selectedModels.size();

  std::cerr << "fuzzing end; get " << sz << " models\n";

  bool added = 0;
  for (int i = 0; i < sz; i ++) {
    auto &model = selectedModels[i];
    int new_covered = update_info(model, z3Context, true);
    int j = covered_ASTbits_array.size() - 1;

    if (new_covered > 0) {
      fcovered |= covered_ASTbits_array[j];
      for (int b = 0; b < (AST_bits_num << 1); b ++)
        covered_times[b] += covered_ASTbits_array[j].get(b);
      final_models.push_back(j);

      added = true;
    }
  }

  std::cerr << "added = " << added << '\n';

  if (added)
    return 1;

  std::pair<int,int> mx_score = std::make_pair(-0x3f3f3f3f, -0x3f3f3f3f);
  choices.clear();
  for (int i = last; i < (int) covered_ASTbits_array.size(); i ++) {
    std::pair<int,int> score = get_score_ifreplace(covered_ASTbits_array[ran], covered_ASTbits_array[i]);
    if (score > mx_score) {
      mx_score = score;
      choices.clear(); choices.push_back(i);
    }
    else if (score == mx_score)
      choices.push_back(i);
  }

  std::cerr << "mx_score: " << mx_score.first << ' ' << mx_score.second << '\n';

  if (choices.empty())
    return 0;

  int c = choices[gen() % choices.size()];
  replace(ran, c);
  return 1;
}

void remove_and_postopt (const char* arg1, void* arg2, Z3_context &main_ctx) {

  int mx_weight = 0;
  for (int i = 0; i < (AST_bits_num << 1); i ++)
    mx_weight = std::max(mx_weight, weight[i]);
  for (int i = 0; i < (AST_bits_num << 1); i ++) {
    weight[i] = mx_weight - weight[i] + 1;
    // if (! isvariable(i))
      // weight[i] += mx_weight[i];
  }
  
  // MyBitSet bitmap(AST_bits_num << 1);
  fcovered = MyBitSet(AST_bits_num << 1);

  std::vector<int> order(models.size(), 0);
  std::iota(order.begin(), order.end(), 0);
  shuffle(order.begin(), order.end(), gen);

  tabu_last_step = std::vector<int>(models.size(), -tabu_step);

  while (true) {

    int mx_score = -1;
    std::vector<int> choices;

    for (unsigned o = 0; o < order.size(); o ++) {
      
      int i = order[o];
      int score = get_score_weight(covered_ASTbits_array[i], fcovered);
      
      if (score > mx_score) {
        mx_score = score;
        choices.clear(); choices.push_back(o);
      }
      else if (score == mx_score)
        choices.push_back(o);
    }

    std::cerr << "mx_score = " << mx_score << '\n';
    
    if (mx_score <= 0 || choices.empty())
      break ;

    int c = gen() % choices.size();
    int o = choices[c], i = order[o];

    fcovered |= covered_ASTbits_array[i];
    for (int b = 0; b < (AST_bits_num << 1); b ++)
      covered_times[b] += covered_ASTbits_array[i].get(b);

    final_models.push_back(i);
    std::cout << "sample " << final_models.size() << " covered " << fcovered.getone() << " AST-bits\n";

    if (o != order.size() - 1)
      std::swap(order[o], order[order.size() - 1]);
    order.pop_back();
  }

  std::cout << "optimization begin\n";
  return ;

  int stop_length = 10000;
  int cur_step = 0, last_success_step = 0;

  std::vector<int> backup;

  for ( ; (final_models.size() > 1) && last_success_step < stop_length; ) {
    
    if (uncovered.empty()) {

      std::cerr << "current solution set size: " 
                << final_models.size() << ", step #" << cur_step << '\n';
      
      std::cout << "current solution set size: " 
                << final_models.size() << ", step #" << cur_step << '\n';

      backup = final_models;
      int ord = (gen() % 100 < 90) ? get_which_remove_greedy() : get_which_remove_random();
      remove(ord);
      last_success_step = 0;
    }

    cur_step ++;
    last_success_step ++;
    if (! random_greedy_step (cur_step))
      force_bit_step(arg1, arg2, main_ctx, cur_step);

    std::cerr << last_success_step << ' ' << uncovered.size() << '\n';
  }
}

int main(int argc, char** argv) {
  freopen("/dev/null", "w", stderr);

  start = std::chrono::steady_clock::now();

  llvm::cl::SetVersionPrinter(printVersion);
  llvm::cl::ParseCommandLineOptions(argc, argv);

  if (UsePolarityBranchFlag && NotUsePolarityBranchFlag) {
    llvm::errs() << "Cannot specify both -use_polarity_branch and -not_use_polarity_branch\n";
    exit(1);
  }
  if (UsePolarityBranchFlag)
    UsePolarityBranch = true;
  else if (NotUsePolarityBranchFlag)
    UsePolarityBranch = false;
  

  if (UsePostOptFuzzingFlag && NotUsePostOptFuzzingFlag) {
    llvm::errs() << "Cannot specify both -use_post_opt_fuzzing and -not_use_post_opt_fuzzing\n";
    exit(1);
  }
  if (UsePostOptFuzzingFlag)
    post_opt_type = 2;
  else
    post_opt_type = 0;
  

  if (UseFuzzingGuidanceFlag && NotUseFuzzingGuidanceFlag) {
    llvm::errs() << "Cannot specify both -use_fuzzing_guidance and -not_use_fuzzing_guidance\n";
    exit(1);
  }
  if (UseFuzzingGuidanceFlag)
    UseFuzzingGuidance = true;
  else if (NotUseFuzzingGuidanceFlag)
    UseFuzzingGuidance = false;
  
  if (UseWeightFlag && NotUseWeightFlag) {
    llvm::errs() << "Cannot specify both -use_fuzzing_guidance and -not_use_fuzzing_guidance\n";
    exit(1);
  }
  if (UseWeightFlag)
    UseWeight = true;
  else if (NotUseWeightFlag)
    UseWeight = false;
  
  bool JustRemove = JustRemoveFlag;

  MaxTime = MaxTime0;

  // std::cout << "NotResetFlag = " << NotResetFlag << "\n"
  //           << "UsePolarityBranch = " << UsePolarityBranch << ", "
  //           << "post_opt_type = " << post_opt_type << ", "
  //           << "JustRemove = " << JustRemove << ", "
  //           << "UseWeight = " << UseWeight << '\n'
  //           << "UseFuzzingGuidance = " << UseFuzzingGuidance << '\n'
  //           << "FuzzContextMaxLen = " << FuzzContextMaxLen << ", "
  //           << "MustRatio = " << MustRatio << ", "
  //           << "KeyProb = " << KeyProb << ", "
  //           << "NotKeyProb = " << NotKeyProb << '\n'
  //           << "MaxTime = " << MaxTime << ", "
  //           << "MaxSamples = " << MaxSamples << '\n';


  // polarity_seed
  if (UsePolaritySeedFlag && NotUsePolaritySeedFlag) {
    llvm::errs() << "Cannot specify both -use_polarity_seed and -not_use_polarity_seed\n";
    exit(1);
  }
  if (UsePolaritySeedFlag)
    UsePolaritySeed = true;
  else if (NotUsePolaritySeedFlag)
    UsePolaritySeed = false;

  std::string filename = InputFilename;
  std::cout << "smt2file: " << filename << std::endl;

  Z3_config z3Cfg = Z3_mk_config();
  main_ctx = Z3_mk_context_rc(z3Cfg);

  auto ast = Z3_parse_smtlib2_file(main_ctx, filename.c_str(), 0, 0, 0, 0, 0, 0);
  if (ast != nullptr) {
      std::cout << Z3_ast_to_string(main_ctx, ast) << std::endl;
      dfs_recursive(main_ctx, ast);
  } else {
      std::cerr << "Error: Failed to parse SMT file." << std::endl;
      exit(1);
  }

  int varible_num = 0;
  for (auto node : ASTnodes) {
    Z3_sort sort = Z3_get_sort(main_ctx, node);
    Z3_sort_kind kind = Z3_get_sort_kind(main_ctx, sort);
    unsigned size = 0;
    if (kind == Z3_BOOL_SORT)
      size = 1;
    else if (kind == Z3_BV_SORT)
      size = Z3_get_bv_sort_size(main_ctx, sort);
    else if (kind == Z3_FLOATING_POINT_SORT) {
      unsigned ebits = Z3_fpa_get_ebits(main_ctx, sort);
      unsigned sbits = Z3_fpa_get_sbits(main_ctx, sort);
      size = ebits + sbits;
    }
    else {
    }

    bool is_varible = ((Z3_is_app(main_ctx, node)) && (Z3_get_app_num_args(main_ctx, Z3_to_app(main_ctx, node)) == 0));
  
    if (size > 0) 
      polarity_expr.emplace_back(node, size);
    
    if (is_varible) {
      Names.push_back(Z3_ast_to_string(main_ctx, node));
      for (unsigned i = 0; i < size; i ++) {
        variableid.push_back(Names.size() - 1);
        offset.push_back(i);
      }
      varible_num ++;
    }
    else {
      for (unsigned i = 0; i < size; i ++) {
        variableid.push_back(-1);
        offset.push_back(-1);
      }
    }
    
    AST_bits_num += size;
  }

  count_covered_times[0] = std::vector<int>(AST_bits_num, 0);
  count_covered_times[1] = std::vector<int>(AST_bits_num, 0);

  weight = std::vector<int>(AST_bits_num << 1, 0);
  covered_times = std::vector<int>(AST_bits_num << 1, 0);

  gen.seed(Seed.getValue());

  if (NotResetFlag) {
    MaxTime = TimeLimit - 11;
    MaxSamples = 1000;
  }

  if (mode == 1) {

    int round = 0, sampleid = 0, covered_ASTbits = 0;
    int times = 0, retry_times = 0;
    while (true) {
        
        std::chrono::duration<double> elapsed_seconds = std::chrono::steady_clock::now() - start;
        std::cerr << "last time: " << TimeLimit - elapsed_seconds.count() << '\n';
        if (TimeLimit - elapsed_seconds.count() < MaxTime + MinOptTime) {
          break ;
        }

        int new_covered = sampling(main_ctx, argv[0], reinterpret_cast<void*>(reinterpret_cast<intptr_t>(main)), round);
        
        if (new_covered == -1) {
          UseFuzzingGuidance = false;
          UsePolarityBranch = false;
          UsePolaritySeed = false;
          
          std::chrono::duration<double> elapsed_seconds = std::chrono::steady_clock::now() - start;
          unsigned int last_time = TimeLimit - elapsed_seconds.count();
          
          if (times < 2) {
            times ++;
            MaxTime = std::min(MaxTime + 10, last_time - MinOptTime);
          }
          else {
            MaxTime = last_time - MinOptTime;
            MaxSamples = 1000;
          }
          
          continue ;
        }
        
        if (new_covered == 0) {

            UsePolaritySeed = false;
            force_bit = false;

            if (retry_times > 5) {
              MaxSamples = 1000, UsePolarityBranch = 0;
            }
            
            if (retry_times > 10)
                break ;
            else if (retry_times == 0)
                force_bit = true;
            
            retry_times ++;
        }
        else
            sampleid ++, force_bit = false, retry_times = 0;

        round ++ ;
        covered_ASTbits += new_covered;
        std::cout << "new_covered = " << new_covered << ", covered_ASTbits = " << covered_ASTbits << '\n';
        
        if (NotResetFlag)
          break ;
    }

    std::cout << "remove: \n";

    if (JustRemove)
      just_remove();
    else if (NoOptimizeFlag)
      final_models.resize(models.size()),
      std::iota(final_models.begin(), final_models.end(), 0);
    else
      remove_and_postopt(argv[0], reinterpret_cast<void*>(reinterpret_cast<intptr_t>(main)), main_ctx);
  }
  
  else {
    int round = 20, retry = 0;
    // round = 1;
    for (int i = 0; i < round; i ++) {
        if (generate_one_sample (main_ctx, argv[0], reinterpret_cast<void*>(reinterpret_cast<intptr_t>(main)), i) != 0) {
        i --;
        retry ++;
        force_bit = true;
        if (retry == 10)
            break ;
        }
        else
        force_bit = false;
    }
  }

  // Output
  std::ofstream fout(OutputPath);
  if (! fout.is_open()) {
    std::cerr << "Error: Failed to open file '" << OutputPath << "'" << std::endl;
    return 1;
  }
  for (int i : final_models)
    fout << models[i] << '\n';
  fout.close();
  
  std::cerr << "Successfully wrote data to " << OutputPath << std::endl;
  std::cout << "Successfully wrote data to " << OutputPath << std::endl;

     
  std::cout << "End\n";

  auto end = std::chrono::steady_clock::now();

  std::chrono::duration<double> elapsed_seconds = end - start;
  std::cout << "Used Time" << elapsed_seconds.count() << std::endl;

  return 0;
}