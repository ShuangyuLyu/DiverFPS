; RUN: %jfs-smt2cxx -diversify-free-variables %s > %t-free-variables.cpp
; RUN: %cxx-rt-syntax %t-free-variables.cpp
; RUN: %FileCheck -input-file=%t-free-variables.cpp %s

(declare-fun a () Bool)
(declare-fun b () Bool)
(declare-fun c () Bool)
(declare-fun d () (_ BitVec 2))
(declare-fun e () (_ BitVec 19))
(declare-fun f () Float32)
(assert (or a b))
(assert (bvult d #b11))
(assert (bvult e #b1010101010101001011))
(assert (fp.eq f f))
(assert (or b c))
(check-sat)

; CHECK: DIVERSIFY_BOOL(a);
; CHECK: DIVERSIFY_BOOL(b);
; CHECK: DIVERSIFY_BV(d);
; CHECK: DIVERSIFY_BV(e);
; CHECK: DIVERSIFY_FLOAT(f);
; CHECK: DIVERSIFY_BOOL(c);
; CHECK: // Fuzzing target
; CHECK: raise(SIGABRT);