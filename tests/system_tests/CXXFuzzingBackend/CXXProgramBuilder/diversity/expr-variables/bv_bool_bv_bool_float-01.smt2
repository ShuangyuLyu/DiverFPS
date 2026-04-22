; RUN: %jfs-smt2cxx -diversify-expr-variables %s > %t-expr-variables.cpp
; RUN: %cxx-rt-syntax %t-expr-variables.cpp
; RUN: %FileCheck -input-file=%t-expr-variables.cpp %s

(declare-fun a () Bool)
(declare-fun b () Bool)
(declare-fun c () Bool)
(declare-fun g () Bool)
(declare-fun d () (_ BitVec 2))
(declare-fun e () (_ BitVec 19))
(declare-fun f () Float32)
(assert (or a b))
(assert (= a g))
(assert (bvult d #b11))
(assert (bvult e #b1010101010101001011))
(assert (fp.eq f f))
(assert (or b c))
(check-sat)

; CHECK-NOT: DIVERSIFY_BOOL(g);
; CHECK: DIVERSIFY_BOOL(jfs_ssa_0);
; CHECK: DIVERSIFY_BOOL(jfs_ssa_2);
; CHECK: DIVERSIFY_BOOL(jfs_ssa_4);
; CHECK: DIVERSIFY_BOOL(jfs_ssa_5);
; CHECK: DIVERSIFY_BOOL(jfs_ssa_6);
; CHECK: // Fuzzing target
; CHECK: raise(SIGABRT);