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
#ifndef JFS_TRANSFORM_TRUE_CONSTRAINT_ELIMINATION_PASS_H
#define JFS_TRANSFORM_TRUE_CONSTRAINT_ELIMINATION_PASS_H
#include "jfs/Core/Query.h"
#include "jfs/Transform/QueryPass.h"

namespace jfs {
namespace transform {
class TrueConstraintEliminationPass : public QueryPass {
public:
  TrueConstraintEliminationPass() {}
  ~TrueConstraintEliminationPass() {}
  bool run(jfs::core::Query& q, const std::vector<std::pair<Z3_ast, std::string>> &pol, Z3_context &main_ctx) override;
  virtual llvm::StringRef getName() override;
  virtual bool convertModel(jfs::core::Model* m) override;
};
}
}

#endif
