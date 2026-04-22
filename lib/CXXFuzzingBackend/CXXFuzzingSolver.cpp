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
#include "jfs/CXXFuzzingBackend/CXXProgram.h"
#include "jfs/CXXFuzzingBackend/CXXProgramBuilderPass.h"
#include "jfs/CXXFuzzingBackend/ClangInvocationManager.h"
#include "jfs/CXXFuzzingBackend/ClangOptions.h"
#include "jfs/Core/IfVerbose.h"
#include "jfs/Core/JFSTimerMacros.h"
#include "jfs/FuzzingCommon/FileSerializableModel.h"
#include "jfs/FuzzingCommon/JFSRuntimeFuzzingStat.h"
#include "jfs/FuzzingCommon/LibFuzzerInvocationManager.h"
#include "jfs/FuzzingCommon/SeedManager.h"
#include "jfs/FuzzingCommon/SortConformanceCheckPass.h"
#include "jfs/FuzzingCommon/WorkingDirectoryManager.h"
#include "jfs/Transform/QueryPass.h"
#include "jfs/Transform/QueryPassManager.h"
#include "llvm/Support/CommandLine.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <unordered_set>
#include <fstream>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include <iostream>
#include <random>

#include "llvm/Support/Path.h"


using namespace jfs::core;
using namespace jfs::fuzzingCommon;
using namespace jfs::transform;

namespace {
// FIXME: Should use an OptionCategory but
// we shouldn't pull in `jfs::cxxfb::cl::CommandLineCategory` because
// that defeats the purpose of having the separate libraries. So instead
// just hide the option by default. It's only meant for internal testing
// anyway.
llvm::cl::opt<bool> DebugStopAfterCompilation(
    "debug-stop-after-compile", llvm::cl::init(false),
    llvm::cl::desc("Stop CXXFuzzingSolver after clang compilation"),
    llvm::cl::Hidden);

llvm::cl::opt<bool> DebugStopAfterSeedGeneration(
    "debug-stop-after-seed-gen", llvm::cl::init(false),
    llvm::cl::desc("Stop CXXFuzzingSolver after seed generation"),
    llvm::cl::Hidden);
}

namespace jfs {
namespace cxxfb {

class CXXFuzzingSolverImpl;

class CXXFuzzingSolverResponse : public SolverResponse {
  std::vector<std::unique_ptr<FileSerializableModel>> models;
  std::vector<std::function<std::unique_ptr<FileSerializableModel>()>> lazyModels;
  size_t totalModels;

public:
  CXXFuzzingSolverResponse(SolverResponse::SolverSatisfiability sat, size_t totalModels)
      : SolverResponse(sat), totalModels(totalModels)  {}
  Model* getModel(size_t index) override { 
    std::unique_ptr<FileSerializableModel> m = lazyModels[index]();
    Model* res = m.get();
    models.push_back(std::move(m));
    return res;
  }
  size_t getModelCount() override { return lazyModels.size(); }
  friend class CXXFuzzingSolverImpl;

  size_t getTotalGeneratedModelsCount() override {
    assert(this->sat != SolverResponse::SolverSatisfiability::SAT || totalModels > 0);
    assert(this->sat != SolverResponse::SolverSatisfiability::SAT || totalModels >= getModelCount());
    return totalModels;
  }
};


static size_t readUnsignedIntFromFile(const std::string& filename) {
    std::ifstream inputFile(filename);
    assert(inputFile.is_open());
    size_t number = 0;
    inputFile >> number;
    assert(!inputFile.fail());
    inputFile.close();
    return number; 
}

static std::string GetCurrentTimestamp() {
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

class CXXFuzzingSolverImpl {
  std::mutex cancellablePassesMutex; // protects `cancellablePasses`
  std::unordered_set<jfs::transform::QueryPass*> cancellablePasses;
  std::atomic<bool> cancelled;
  JFSContext& ctx;
  // Raw pointer because we don't own the storage.
  CXXFuzzingSolverOptions* options;
  ClangInvocationManager cim;
  LibFuzzerInvocationManager lim;
  WorkingDirectoryManager* wdm;
  std::unique_ptr<jfs::fuzzingCommon::SeedManager> seedManager;

public:
  friend class CXXFuzzingSolver;
  CXXFuzzingSolverImpl(JFSContext& ctx, CXXFuzzingSolverOptions* options,
                       WorkingDirectoryManager* wdm)
      : cancelled(false), ctx(ctx), options(options), cim(ctx), lim(ctx),
        wdm(wdm) {
    assert(this->wdm != nullptr);
    assert(this->options != nullptr);
    // Check paths
    bool clangPathsOkay = options->getClangOptions()->checkPaths(ctx);
    if (!clangPathsOkay) {
      ctx.raiseFatalError("One or more Clang paths do not exist");
    }
  }
  ~CXXFuzzingSolverImpl() {}

  llvm::StringRef getName() { return "CXXFuzzingSolver"; }
  void cancel() {
    cancelled = true;
    // Cancel any active passes
    {
      std::lock_guard<std::mutex> lock(cancellablePassesMutex);
      for (const auto& pass : cancellablePasses) {
        pass->cancel();
      }
    }
    // Cancel active Clang invocation
    cim.cancel();
    // Cancel active LibFuzzer invocation
    lim.cancel();
    // Cancel active SeedManager invocation
    if (seedManager) {
      seedManager->cancel();
    }
  }

  // FIXME: Should be const Query.
  bool sortsAreSupported(Query& q) {
    JFSContext &ctx = q.getContext();
    auto p = std::make_shared<SortConformanceCheckPass>([&ctx](Z3SortHandle s) {
      switch (s.getKind()) {
      case Z3_BOOL_SORT: {
        return true;
      }
      case Z3_BV_SORT: {
        unsigned width = s.getBitVectorWidth();
        if (width <= 64) {
          return true;
        }
        // Too wide
        IF_VERB(ctx,
                ctx.getWarningStream()
                    << "(BitVector width " << width << " not supported)\n");
        return false;
      }
      case Z3_FLOATING_POINT_SORT: {
        unsigned ebits = s.getFloatingPointExponentBitWidth();
        unsigned sbits = s.getFloatingPointSignificandBitWidth();
        if (ebits == 8 && sbits == 24) {
          // Float32
          return true;
        } else if (ebits == 11 && sbits == 53) {
          // Float64
          return true;
        }
        IF_VERB(ctx, ctx.getWarningStream()
                         << "(FloatingPoint sort \"" << s.toStr()
                         << "\" not supported)\n");
        return false;
      }
      case Z3_ROUNDING_MODE_SORT:
        return true;
      default: {
        // Sort not supported
        IF_VERB(ctx,
                ctx.getWarningStream()
                    << "(Sort \"" << s.toStr() << "\" not supported)\n");
        return false;
      }
      }
    });

    QueryPassManager pm;
    {
      // Make the pass cancellable
      std::lock_guard<std::mutex> lock(cancellablePassesMutex);
      cancellablePasses.insert(p.get());
      pm.add(p);
    }

    Z3_context empty_ctx;
    pm.run(q, std::vector<std::pair<Z3_ast, std::string>>{}, empty_ctx);

    {
      // The pass is done remove it from set of cancellable passes
      std::lock_guard<std::mutex> lock(cancellablePassesMutex);
      cancellablePasses.erase(p.get());
    }
    return p->predicateAlwaysHeld();
  }

  std::unique_ptr<jfs::core::SolverResponse>
  fuzz(jfs::core::Query& q, bool produceModel,
       std::shared_ptr<FuzzingAnalysisInfo> info, const std::vector<std::pair<Z3_ast, std::string>> &pol, Z3_context &main_ctx,
       const std::unordered_map<std::string, std::vector<std::pair<int, int>>> &ASTMap) {
    assert(ctx == q.getContext());
#define CHECK_CANCELLED()                                                      \
  if (cancelled) {                                                             \
    IF_VERB(ctx, ctx.getDebugStream() << "(" << getName() << " cancelled)\n"); \
    return std::unique_ptr<SolverResponse>(                                    \
        new CXXFuzzingSolverResponse(SolverResponse::UNKNOWN, 0));                \
  }

    // Check types are supported
    if (!sortsAreSupported(q)) {
      IF_VERB(ctx, ctx.getDebugStream() << "(unsupported sorts)\n");
      return std::unique_ptr<SolverResponse>(
          new CXXFuzzingSolverResponse(SolverResponse::UNKNOWN, 0)); 
    }

    // Cancellation point
    CHECK_CANCELLED();

    // Generate program
    QueryPassManager pm;
    auto pbp = std::make_shared<CXXProgramBuilderPass>(
        info, options->getCXXProgramBuilderOptions(), ctx, pol, main_ctx);

    {
      // Make the pass cancellable
      std::lock_guard<std::mutex> lock(cancellablePassesMutex);
      cancellablePasses.insert(pbp.get());
      pm.add(pbp);
    }
    pm.run(q, pol, main_ctx);
    {
      // Pass is done. Remove from the set of cancellable passes
      std::lock_guard<std::mutex> lock(cancellablePassesMutex);
      cancellablePasses.insert(pbp.get());
    }

    // Cancellation point
    CHECK_CANCELLED();

    // Build program
    // FIXME: We should teach ClangInvocationManager to pipe the program
    // directly
    // to Clang so we don't need to write it disk and then immediatly read it
    // back.
    std::string outputFilePath;
    {
      JFS_SM_TIMER(compile, ctx);
      std::string sourceFilePath = wdm->getPathToFileInDirectory("program.cpp");
      outputFilePath = wdm->getPathToFileInDirectory("fuzzer");
      std::string clangStdOutFile;
      std::string clangStdErrFile;
      if (options->redirectClangOutput) {
        // When being quiet redirect to files
        clangStdOutFile = wdm->getPathToFileInDirectory("clang.stdout.txt");
        clangStdErrFile = wdm->getPathToFileInDirectory("clang.stderr.txt");
      }
      bool compileSuccess = cim.compile(
          /*program=*/pbp->getProgram().get(), /*sourceFile=*/sourceFilePath,
          /*outputFile=*/outputFilePath,
          /*clangOptions=*/options->getClangOptions(),
          /*stdOutFile=*/clangStdOutFile,
          /*stdErrFile=*/clangStdErrFile);
      if (!compileSuccess) {
        return std::unique_ptr<SolverResponse>(
            new CXXFuzzingSolverResponse(SolverResponse::UNKNOWN, 0)); 
      }
    }
    // Cancellation point
    CHECK_CANCELLED();

    if (DebugStopAfterCompilation) {
      // For debugging it can be useful to check that JFS can successfully
      // run and compile the fuzzing program without actually fuzzing.
      IF_VERB(ctx, ctx.getDebugStream() << "(DebugStopAfterCompilation)\n");
      return std::unique_ptr<SolverResponse>(
          new CXXFuzzingSolverResponse(SolverResponse::UNKNOWN, 0)); 
    }

    // Set LibFuzzer options
    LibFuzzerOptions* lfo = options->getLibFuzzerOptions();
    lfo->maxLength =
        info->freeVariableAssignment->bufferAssignment->getRequiredStoreBytes();
    lfo->targetBinary = outputFilePath;
    std::string corpusDir = wdm->makeNewDirectoryInDirectory("corpus");
    lfo->corpusDir = corpusDir;
    std::string artifactDir = wdm->makeNewDirectoryInDirectory("artifacts");
    lfo->artifactDir = artifactDir;
    std::string libFuzzerStdOutFile;
    std::string libFuzzerStdErrFile;
    lfo->useCmp = false;
    lfo->contextDir = wdm->makeNewDirectoryInDirectory("context");

    // FIXME: This is O(N). We should probably change sanitizerCoverageOptions
    // to be a set.
    if (std::find(options->getClangOptions()->sanitizerCoverageOptions.begin(),
                  options->getClangOptions()->sanitizerCoverageOptions.end(),
                  ClangOptions::SanitizerCoverageTy::TRACE_CMP) !=
        options->getClangOptions()->sanitizerCoverageOptions.end()) {
      lfo->useCmp = true;
    }
    // FIXME: The fact that our fuzzing target is `abort()` is really fragile.
    lfo->handleSIGABRT =
        true; // Our target is an `abort()` so we want to catch this.
    lfo->handleSIGBUS = false; // We don't want to confuse this with the target.
    lfo->handleSIGFPE = false; // We don't want to confuse this with the target.
    lfo->handleSIGILL = false; // We don't want to confuse this with the target.
    lfo->handleSIGINT =
        true; // This doesn't trigger LibFuzzer's error handler so this is fine.
    lfo->handleSIGSEGV =
        false; // We don't want to confuse this with the target.
    lfo->handleSIGTERM =
        true; // This doesn't trigger LibFuzzer's error handler so this is fine.
    lfo->handleSIGXFSZ =
        true; // This doesn't trigger LibFuzzer's error handler so this is fine.

    if (options->redirectLibFuzzerOutput) {
      // When being quiet redirect to files
      libFuzzerStdOutFile =
          wdm->getPathToFileInDirectory("libfuzzer.stdout.txt");
      libFuzzerStdErrFile =
          wdm->getPathToFileInDirectory("libfuzzer.stderr.txt");
    }

    if (pbp->getProgram()->getRecordsRuntimeStats()) {
      // Tell LibFuzzerInvocationManager that it needs to log runtime statistics
      lfo->jfsRuntimeLogFile =
          wdm->getPathToFileInDirectory("jfs_runtime_stats.yml");
    }

    // Create seeds
    seedManager.reset(
        new jfs::fuzzingCommon::SeedManager(/*seedDir=*/lfo->corpusDir, lfo->contextDir, ctx));
    seedManager->configureFrom(std::move(options->seedManagerOpt));
    seedManager->writeSeeds(info.get(), &q, ASTMap, main_ctx);

    // write context
    llvm::SmallString<256> filePath(lfo->contextDir);
    llvm::sys::path::append(filePath, "context.txt");

    std::error_code EC;
    llvm::raw_fd_ostream outFile(filePath, EC, /*flags=*/llvm::sys::fs::F_None);
    if (EC) {
        llvm::errs() << "Error opening file for writing: " << EC.message() << "\n";
        return nullptr;
    }
    
    if(ASTMap.find("0.0(seed)") != ASTMap.end()) {
        
	std::vector<std::pair<int,int>> vec_hyperparameter = ASTMap.at("0.0(hyperparameter)");
	// FuzzContextMaxLen, MustRatio
	// KeyProb, NotKeyProb
	int FuzzContextMaxLen = vec_hyperparameter[0].first;
	int MustRatio = vec_hyperparameter[0].second;
	int KeyProb = vec_hyperparameter[1].first;
	int NotKeyProb = vec_hyperparameter[1].second;

        BufferAssignment* ba =
            info->freeVariableAssignment->bufferAssignment.get();
        size_t currentBufferBit = 0, index = 0;
        
        int nowseed = ASTMap.at("0.0(seed)")[0].first;
        std::mt19937 ran(nowseed);
        std::vector<std::pair<std::pair<int,int>,int> > must, may;
        
        for (const auto& be : *ba) {
            unsigned storeBits = be.getStoreBitWidth();
            
            std::string name = be.getDecl().getName();
            
            if (ASTMap.find("0.0forcebit" + name) != ASTMap.end()) {
                auto it = ASTMap.find("0.0forcebit" + name);
                const auto& vec = it->second;
		std::cout << "forcebit: " << vec[0].first
			  << ' ' << vec[0].second << '\n';

                outFile << currentBufferBit + vec[0].first << ' '
                        << vec[0].second << " 100\n";
            }

            auto it = ASTMap.find(name);
            if (it == ASTMap.end())
                continue ;
            const auto& vec = it->second;
            assert(vec.size() == storeBits);
            
            for (unsigned i = 0; i < storeBits; i ++) {
            
                int p = vec[i].first, q = vec[i].second;
                int prob = KeyProb;
                if ((storeBits == 32 && i > 8) || (storeBits == 64 && i > 12))
                    prob = NotKeyProb;

                if (p == 0 || q == 0) {
                    int v = p == 0 ? 0 : 1;
                    must.emplace_back(std::make_pair(currentBufferBit, v), prob);
                    continue ;
                }
                if (p == q || (prob == KeyProb && ran() % 5))
                    continue ;
                
                int v = p > q ? 0 : 1;
                prob = (int) (1.0 * prob * ((p - q > 0) ? (p - q) : (q - p)) / (p + q) + 1e-3);
                may.emplace_back(std::make_pair(currentBufferBit, v), prob);
            }
            
            currentBufferBit += storeBits;
            index += 1;
        }

        int mx_bit_num = currentBufferBit / FuzzContextMaxLen;
        int must_num = std::min((int) (mx_bit_num * MustRatio / 100), (int) must.size());
        int may_num = std::min(mx_bit_num - must_num, (int) may.size());
        // shuffle: must
        std::shuffle(must.begin(), must.end(), ran);
        for (int i = 0; i < must_num; i ++) {
            outFile << must[i].first.first << ' '
                    << must[i].first.second << ' '
                    << must[i].second << '\n';

            /* std::cerr << must[i].first.first << ' '
                         << must[i].first.second << ' '
                         << must[i].second << '\n';*/
        }
        // shuffle: may
        std::shuffle(may.begin(), may.end(), ran);
        for (int i = 0; i < may_num; i ++) {
            outFile << may[i].first.first << ' '
                    << may[i].first.second << ' '
                    << may[i].second << '\n';

            /* std::cerr << may[i].first.first << ' '
                         << may[i].first.second << ' '
                         << may[i].second << '\n';*/
        }
    }
    outFile.close();


    if (DebugStopAfterSeedGeneration) {
      // For debugging it can be useful to check that JFS can successfully
      // run and compile the fuzzing program and generate seeds without actually
      // fuzzing.
      IF_VERB(ctx, ctx.getDebugStream() << "(DebugStopAfterSeedGeneration)\n");
      return std::unique_ptr<SolverResponse>(
          new CXXFuzzingSolverResponse(SolverResponse::UNKNOWN, 0)); 
    }

    // Fuzz
    JFS_SM_TIMER(fuzz, ctx);
    std::shared_ptr<LibFuzzerResponse> fuzzingResponse =
        std::move(lim.fuzz(lfo, libFuzzerStdOutFile, libFuzzerStdErrFile));

    // Get runtime stastics
    std::unique_ptr<JFSRuntimeFuzzingStat> rfs;
    if (lfo->jfsRuntimeLogFile.size() > 0) {
      rfs = JFSRuntimeFuzzingStat::LoadFromYAML(lfo->jfsRuntimeLogFile,
                                                "runtime_fuzzing_stats", ctx);
      if (rfs != nullptr && ctx.getStats() != nullptr) {
        ctx.getStats()->append(std::move(rfs));
      } else {
        ctx.getWarningStream()
            << "(warning Failed to retrive runtime fuzzing stats)\n";
      }
    }

    switch (fuzzingResponse->outcome) {
    case LibFuzzerResponse::ResponseTy::RUN_BOUND_REACHED:
    case LibFuzzerResponse::ResponseTy::UNKNOWN:
    case LibFuzzerResponse::ResponseTy::CANCELLED: {
      return std::unique_ptr<SolverResponse>(
          new CXXFuzzingSolverResponse(SolverResponse::UNKNOWN, 0)); 
    }
    case LibFuzzerResponse::ResponseTy::SINGLE_RUN_TARGET_NOT_FOUND: {
      // Special case where the fuzzer only does a single run due to
      // empty buffer.
      return std::unique_ptr<SolverResponse>(
          new CXXFuzzingSolverResponse(SolverResponse::UNSAT, 0));
    }
    case LibFuzzerResponse::ResponseTy::TARGET_FOUND: {
      auto modelsCountCSV =
          wdm->getPathToFileInDirectory("models-count.csv");
      bool fileExists = llvm::sys::fs::exists(modelsCountCSV);
      // Initialize it to one so it doesn't crash if libPureRandomFuzzer is used.
      // TODO: We should either make libPureRandomFuzzer generate the file or detect if it is being used.
      size_t totalModelsCount = fileExists ? readUnsignedIntFromFile(modelsCountCSV) : 1;
      if (!fileExists){
          ctx.getWarningStream() << "libFuzzer response did not generate models-count.csv! (ignore if using libPureRandomFuzzer)\n";
      }
      assert(totalModelsCount > 0); // If it is SAT, there must be a model!

      // Solution found
      std::unique_ptr<CXXFuzzingSolverResponse> resp(
          new CXXFuzzingSolverResponse(SolverResponse::SAT, totalModelsCount));

      if (produceModel) {
        ctx.getWarningStream() << GetCurrentTimestamp() << " Loading libFuzzer testcase files: " << fuzzingResponse->testCasesPaths.size() << "\n";
        uint64_t bufferAssignmentBytes = info->freeVariableAssignment->bufferAssignment->getRequiredStoreBytes();

        size_t testCasesNumber = fuzzingResponse->IsSingleTestCaseMode() ? fuzzingResponse->GetNumberOfTestCasesInSingleFile(bufferAssignmentBytes) : fuzzingResponse->GetNumberOfTestCaseFiles();
        ctx.getWarningStream() << GetCurrentTimestamp() << " Number of models generated by libFuzzer: " << testCasesNumber << "\n";
        for (size_t i = 0; i < testCasesNumber; i++){

          if (!fuzzingResponse->IsSingleTestCaseMode()){
            const std::string& testCasePath = fuzzingResponse->testCasesPaths[i];
            uint64_t fileSize;
            std::error_code ec = llvm::sys::fs::file_size(testCasePath, fileSize);
            if (ec){
              ctx.raiseFatalError("Failed to get model file's size");
            }

            if (bufferAssignmentBytes != fileSize){
              ctx.getWarningStream() << "Test case file for model has different (" << fileSize << ") size to buffer assignment ("<< bufferAssignmentBytes << "), test case ignored\n";
              continue;
            }
          }

          std::shared_ptr<BufferAssignment> sharedBufferAssignment = info->freeVariableAssignment->bufferAssignment;
          JFSContext* ctxPtr = &ctx;
          std::function<std::unique_ptr<FileSerializableModel>()> foo =  [sharedBufferAssignment, ctxPtr, fuzzingResponse, bufferAssignmentBytes, i]() 
          { 
            std::unique_ptr<llvm::MemoryBuffer> mb = fuzzingResponse->IsSingleTestCaseMode() ? fuzzingResponse->getInputForTargetFromSingleFile(i, bufferAssignmentBytes) : fuzzingResponse->getInputForTarget(i);
            assert(mb.get() != nullptr);

            size_t testCaseSize = mb->getBufferSize();
            assert(testCaseSize == bufferAssignmentBytes);

            return FileSerializableModel::loadFrom(
              mb.get(), sharedBufferAssignment.get(),
              *ctxPtr); 
          };
          resp->lazyModels.push_back(foo);
        }
        ctx.getWarningStream() << GetCurrentTimestamp() << " libFuzzer test cases loaded\n";
      }
      // Save model back to disk for testing if requested
      if (options->debugSaveModel) {
        BufferAssignment* ba =
            info->freeVariableAssignment->bufferAssignment.get();

        auto modelOutputPath =
          wdm->getPathToFileInDirectory("model-output");
        llvm::StringRef moduleOutputPathRef(modelOutputPath);
        auto expectedModelOutputBuffer = llvm::FileOutputBuffer::create(
            moduleOutputPathRef, ba->getRequiredStoreBytes());

        std::unique_ptr<llvm::FileOutputBuffer> modelOutputBuffer = nullptr;
        if (expectedModelOutputBuffer) {
          modelOutputBuffer = std::move(*expectedModelOutputBuffer);
        } else {
          // Failed
          ctx.getErrorStream()
              << "(error Failed to created FileOutputBuffer for model)\n";
        }

        static_cast<FileSerializableModel*>(resp->getModel(0))->saveTo(modelOutputBuffer.get(), ba, ctx);
      }
      return resp;
    }
    default:
      llvm_unreachable("Unhandled LibFuzzerResponse");
    }
    return nullptr;
  }
};

CXXFuzzingSolver::CXXFuzzingSolver(
    std::unique_ptr<CXXFuzzingSolverOptions> options,
    std::shared_ptr<WorkingDirectoryManager> wdm, JFSContext& ctx, const std::vector<std::pair<Z3_ast, std::string>> &pol, Z3_context &main_ctx)
    : jfs::fuzzingCommon::FuzzingSolver(std::move(options), std::move(wdm),
                                        ctx, pol, main_ctx),
      impl(new CXXFuzzingSolverImpl(
          ctx, static_cast<CXXFuzzingSolverOptions*>(this->options.get()),
          this->wdm.get())) {}

CXXFuzzingSolver::~CXXFuzzingSolver() {}

std::unique_ptr<jfs::core::SolverResponse>
CXXFuzzingSolver::fuzz(jfs::core::Query& q, bool produceModel,
                       std::shared_ptr<FuzzingAnalysisInfo> info, const std::vector<std::pair<Z3_ast, std::string>> &pol, Z3_context &main_ctx,
                       const std::unordered_map<std::string, std::vector<std::pair<int, int>>> &ASTMap) {
  return impl->fuzz(q, produceModel, info, pol, main_ctx, ASTMap);
}

llvm::StringRef CXXFuzzingSolver::getName() const { return "CXXFuzzingSolver"; }

void CXXFuzzingSolver::cancel() {
  // Call parent
  FuzzingSolver::cancel();
  // Notify implementation
  impl->cancel();
}
}
}
