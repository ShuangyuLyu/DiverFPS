; REQUIRES: jfs-sampling && !LibPureRandomFuzzer

; COM: The test case must reach the number of samples.

; RUN: rm -rf %t-output-dir && %jfs -libfuzzer-save-artifacts-at-exit=1 -libfuzzer-single-crash-file -validate-model -max-time 60 -libfuzzer-max-samples 20 -libfuzzer-sampling -export-model -export-model-pct=10 -keep-output-dir -output-dir=%t-output-dir %s

; COM: The exported models should be unique
; COM: fdupes reports the duplicated files 
; RUN: fdupes %t-output-dir/exported-models --quiet | wc -l  | %FileCheck %s --check-prefix=CHECK-NO-DUPS
; COM: There should be 2 exported models
; RUN: python3 -c 'import os; import sys; sys.exit(0 if len(os.listdir("%t-output-dir/exported-models")) == 2 else 1)'
; COM: The generated test cases should be unique
; RUN: fdupes %t-output-dir/artifacts --quiet | wc -l  | %FileCheck %s --check-prefix=CHECK-NO-DUPS
; COM: fdupes reports the duplicated files 
; COM: There should be 1 test case file
; RUN: python3 -c 'import os; import sys; sys.exit(0 if len(os.listdir("%t-output-dir/artifacts")) == 1 else 1)'

; RUN: cat %t-output-dir/models-count.csv | %FileCheck %s --check-prefix=CHECK-MODELS-COUNT

; CHECK-NO-DUPS: 0
; CHECK-MODELS-COUNT: 20

(set-info :smt-lib-version 2.6)
(set-logic QF_FP)
(set-info :category "crafted")
(set-info :source |Alberto Griggio <griggio@fbk.eu>. These benchmarks were used for the evaluation in the following paper: L. Haller, A. Griggio, M. Brain, D. Kroening: Deciding floating-point logic with systematic abstraction. FMCAD 2012. Real-numbered literals have been automatically translated by MathSAT|)
(set-info :status unknown)
;; MathSAT API call trace
;; generated on 05/20/15 17:24:51

(declare-fun b20 () (_ FloatingPoint 8 24))
(declare-fun b11 () (_ FloatingPoint 8 24))
(declare-fun b10 () (_ FloatingPoint 8 24))
(declare-fun b17 () (_ FloatingPoint 8 24))
(declare-fun b14 () (_ FloatingPoint 8 24))
(define-fun _t_3 () RoundingMode RNE)
(define-fun _t_9 () (_ FloatingPoint 8 24) b11)
(define-fun _t_10 () (_ FloatingPoint 8 24) b10)
(define-fun _t_11 () Bool (fp.lt _t_9 _t_10))
(define-fun _t_12 () (_ FloatingPoint 8 24) (fp.div _t_3 _t_10 _t_9))
(define-fun _t_13 () (_ FloatingPoint 8 24) b14)
(define-fun _t_14 () (_ FloatingPoint 8 24) (fp.div _t_3 _t_12 _t_13))
(define-fun _t_15 () (_ FloatingPoint 8 24) b17)
(define-fun _t_16 () (_ FloatingPoint 8 24) (fp.div _t_3 _t_14 _t_15))
(define-fun _t_17 () (_ FloatingPoint 8 24) b20)
(define-fun _t_18 () Bool (fp.lt _t_16 _t_17))
(define-fun _t_19 () Bool (and _t_11 _t_18))
(define-fun _t_20 () Bool (fp.leq _t_17 _t_9))
(define-fun _t_21 () Bool (and _t_19 _t_20))
(define-fun _t_22 () Bool (fp.lt _t_13 _t_12))
(define-fun _t_23 () Bool (and _t_21 _t_22))
(define-fun _t_24 () Bool (fp.leq _t_17 _t_13))
(define-fun _t_25 () Bool (and _t_23 _t_24))
(define-fun _t_26 () Bool (fp.lt _t_15 _t_14))
(define-fun _t_27 () Bool (and _t_25 _t_26))
(define-fun _t_28 () Bool (fp.leq _t_17 _t_15))
(define-fun _t_29 () Bool (and _t_27 _t_28))
(assert _t_29)
(check-sat)
(exit)
