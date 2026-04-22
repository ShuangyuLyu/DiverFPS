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
#ifndef JFS_FUZZING_COMMON_LIBFUZZER_INVOCATION_MANAGER_H
#define JFS_FUZZING_COMMON_LIBFUZZER_INVOCATION_MANAGER_H
#include "jfs/Core/JFSContext.h"
#include "jfs/FuzzingCommon/LibFuzzerOptions.h"
#include "jfs/Support/ICancellable.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/FileSystem.h"
#include <memory>
#include <string>
#include <vector>

namespace jfs {
namespace fuzzingCommon {

static bool endsWith(const std::string& str, const std::string& suffix) {
    if (str.size() < suffix.size()) {
        return false;
    }
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

struct LibFuzzerResponse {
  enum class ResponseTy {
    TARGET_FOUND,
    SINGLE_RUN_TARGET_NOT_FOUND,
    RUN_BOUND_REACHED,
    CANCELLED,
    UNKNOWN,
  };
  ResponseTy outcome;
  LibFuzzerResponse();
  ~LibFuzzerResponse();
  std::unique_ptr<llvm::MemoryBuffer> getInputForTarget(size_t testCaseIndex) const;
  std::unique_ptr<llvm::MemoryBuffer> getInputForTargetFromSingleFile(size_t testCaseIndex, uint64_t testCaseSize) const;
  std::vector<std::string> testCasesPaths;

  size_t GetNumberOfTestCasesInSingleFile(uint64_t testCaseBytes) const{
    assert(IsSingleTestCaseMode());
    uint64_t fileSize;
    std::error_code ec = llvm::sys::fs::file_size(testCasesPaths[0], fileSize);
    assert(!ec && "Error retrieving file size");
    assert(fileSize % testCaseBytes == 0 && "Uneven number of bytes");
    return fileSize / testCaseBytes;
  }

  size_t GetNumberOfTestCaseFiles() const {
    return testCasesPaths.size();
  }

  bool IsSingleTestCaseMode() const {
    return testCasesPaths.size() == 1 && endsWith(testCasesPaths[0], "crash-all");
  }
};

class LibFuzzerInvocationManagerImpl;

class LibFuzzerInvocationManager : public jfs::support::ICancellable {
private:
  const std::unique_ptr<LibFuzzerInvocationManagerImpl> impl;

public:
  LibFuzzerInvocationManager(jfs::core::JFSContext& ctx);
  ~LibFuzzerInvocationManager();
  void cancel();
  std::unique_ptr<LibFuzzerResponse> fuzz(const LibFuzzerOptions* options,
                                          llvm::StringRef stdOutFile,
                                          llvm::StringRef stdErrFile);
};
}
}

#endif
