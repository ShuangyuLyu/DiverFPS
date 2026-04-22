; COM: This test case checks that the pre-processing passes are applied to the genereated models in sampling mode.
; COM: The models are validated and if the passes are not applied, then the validation fails as a crash.

; RUN: rm -rf %t-output-dir && %jfs -validate-model -max-time 60 -libfuzzer-max-samples 20 -libfuzzer-sampling -export-model -export-model-n=20 -keep-output-dir -output-dir=%t-output-dir %s
; RUN: rm -rf %t-output-dir && %jfs -validate-model -disable-equality-extraction -max-time 60 -libfuzzer-max-samples 20 -libfuzzer-sampling -export-model -export-model-n=20 -keep-output-dir -output-dir=%t-output-dir %s

; benchmark generated from python API
(set-info :status unknown)
(declare-fun k!10 () Bool)
(declare-fun k!110 () Bool)
(declare-fun k!120 () Bool)
(declare-fun k!80 () Bool)
(declare-fun k!200 () Bool)
(declare-fun k!410 () Bool)
(declare-fun k!420 () Bool)
(declare-fun k!250 () Bool)
(declare-fun k!20 () Bool)
(declare-fun k!30 () Bool)
(declare-fun k!40 () Bool)
(declare-fun k!430 () Bool)
(declare-fun k!50 () Bool)
(declare-fun k!400 () Bool)
(declare-fun k!60 () Bool)
(declare-fun k!70 () Bool)
(declare-fun k!380 () Bool)
(declare-fun k!90 () Bool)
(declare-fun k!100 () Bool)
(declare-fun k!450 () Bool)
(declare-fun k!130 () Bool)
(declare-fun k!140 () Bool)
(declare-fun k!260 () Bool)
(declare-fun k!270 () Bool)
(declare-fun k!150 () Bool)
(declare-fun k!160 () Bool)
(declare-fun k!170 () Bool)
(declare-fun k!210 () Bool)
(declare-fun k!220 () Bool)
(declare-fun k!230 () Bool)
(declare-fun k!240 () Bool)
(declare-fun k!280 () Bool)
(declare-fun k!350 () Bool)
(declare-fun k!290 () Bool)
(declare-fun k!300 () Bool)
(declare-fun k!310 () Bool)
(declare-fun k!320 () Bool)
(declare-fun k!330 () Bool)
(declare-fun k!340 () Bool)
(declare-fun k!370 () Bool)
(declare-fun k!360 () Bool)
(declare-fun k!390 () Bool)
(declare-fun k!440 () Bool)
(assert
 k!10)
(assert
 k!110)
(assert
 k!120)
(assert
 k!80)
(assert
 k!200)
(assert
 k!410)
(assert
 k!420)
(assert
 (let (($x71 (not k!20)))
 (or $x71 k!250)))
(assert
 (let (($x72 (not k!30)))
 (or k!20 $x72)))
(assert
 (let (($x73 (not k!40)))
 (or k!20 $x73)))
(assert
 (let (($x73 (not k!40)))
 (let (($x72 (not k!30)))
 (or $x72 $x73))))
(assert
 (let (($x112 (not k!430)))
 (let (($x74 (not k!50)))
 (or $x74 $x112))))
(assert
 (let (($x74 (not k!50)))
 (or $x74 (not k!400))))
(assert
 (let (($x75 (not k!60)))
 (or k!50 $x75)))
(assert
 (let (($x76 (not k!70)))
 (or k!50 $x76)))
(assert
 (or k!50 k!430))
(assert
 (or k!50 k!400))
(assert
 (let (($x76 (not k!70)))
 (let (($x75 (not k!60)))
 (or $x75 $x76))))
(assert
 (let (($x76 (not k!70)))
 (or $x76 k!380)))
(assert
 (let (($x78 (not k!90)))
 (or k!80 $x78)))
(assert
 (let (($x79 (not k!100)))
 (or k!80 $x79)))
(assert
 (let (($x79 (not k!100)))
 (let (($x78 (not k!90)))
 (or $x78 $x79))))
(assert
 (let (($x82 (not k!130)))
 (or $x82 k!450)))
(assert
 (let (($x94 (not k!250)))
 (or k!140 $x94)))
(assert
 (let (($x95 (not k!260)))
 (or k!140 $x95)))
(assert
 (let (($x96 (not k!270)))
 (or k!140 $x96)))
(assert
 (let (($x84 (not k!150)))
 (or $x84 k!430)))
(assert
 (let (($x85 (not k!160)))
 (or $x85 k!430)))
(assert
 (let (($x86 (not k!170)))
 (or $x86 k!430)))
(assert
 (let (($x90 (not k!210)))
 (or $x90 k!250)))
(assert
 (let (($x91 (not k!220)))
 (or k!210 $x91)))
(assert
 (let (($x92 (not k!230)))
 (or k!210 $x92)))
(assert
 (let (($x93 (not k!240)))
 (or k!210 $x93)))
(assert
 (let (($x94 (not k!250)))
 (or k!210 $x94)))
(assert
 (let (($x92 (not k!230)))
 (let (($x91 (not k!220)))
 (or $x91 $x92))))
(assert
 (let (($x93 (not k!240)))
 (let (($x91 (not k!220)))
 (or $x91 $x93))))
(assert
 (let (($x93 (not k!240)))
 (let (($x92 (not k!230)))
 (or $x92 $x93))))
(assert
 (let (($x95 (not k!260)))
 (let (($x94 (not k!250)))
 (or $x94 $x95))))
(assert
 (let (($x96 (not k!270)))
 (let (($x94 (not k!250)))
 (or $x94 $x96))))
(assert
 (let (($x94 (not k!250)))
 (or $x94 k!280)))
(assert
 (let (($x97 (not k!280)))
 (or k!250 $x97)))
(assert
 (or k!250 (not k!350)))
(assert
 (let (($x96 (not k!270)))
 (let (($x95 (not k!260)))
 (or $x95 $x96))))
(assert
 (let (($x98 (not k!290)))
 (or k!280 $x98)))
(assert
 (let (($x99 (not k!300)))
 (or k!280 $x99)))
(assert
 (let (($x100 (not k!310)))
 (or k!280 $x100)))
(assert
 (let (($x101 (not k!320)))
 (or k!280 $x101)))
(assert
 (let (($x99 (not k!300)))
 (let (($x98 (not k!290)))
 (or $x98 $x99))))
(assert
 (let (($x100 (not k!310)))
 (let (($x98 (not k!290)))
 (or $x98 $x100))))
(assert
 (let (($x101 (not k!320)))
 (let (($x98 (not k!290)))
 (or $x98 $x101))))
(assert
 (let (($x102 (not k!330)))
 (or k!290 $x102)))
(assert
 (let (($x103 (not k!340)))
 (or k!290 $x103)))
(assert
 (let (($x100 (not k!310)))
 (let (($x99 (not k!300)))
 (or $x99 $x100))))
(assert
 (let (($x101 (not k!320)))
 (let (($x99 (not k!300)))
 (or $x99 $x101))))
(assert
 (let (($x101 (not k!320)))
 (let (($x100 (not k!310)))
 (or $x100 $x101))))
(assert
 (let (($x103 (not k!340)))
 (let (($x102 (not k!330)))
 (or $x102 $x103))))
(assert
 (let (($x106 (not k!370)))
 (let (($x105 (not k!360)))
 (or $x105 $x106))))
(assert
 (let (($x107 (not k!380)))
 (let (($x105 (not k!360)))
 (or $x105 $x107))))
(assert
 (let (($x108 (not k!390)))
 (let (($x105 (not k!360)))
 (or $x105 $x108))))
(assert
 (let (($x107 (not k!380)))
 (let (($x106 (not k!370)))
 (or $x106 $x107))))
(assert
 (let (($x108 (not k!390)))
 (let (($x106 (not k!370)))
 (or $x106 $x108))))
(assert
 (let (($x108 (not k!390)))
 (let (($x107 (not k!380)))
 (or $x107 $x108))))
(assert
 (let (($x113 (not k!440)))
 (or k!430 $x113)))
(assert
 (let (($x114 (not k!450)))
 (or k!430 $x114)))
(assert
 (let (($x114 (not k!450)))
 (let (($x113 (not k!440)))
 (or $x113 $x114))))
(assert
 (let (($x71 (not k!20)))
 (or $x71 k!30 k!40)))
(assert
 (let (($x74 (not k!50)))
 (or $x74 k!60 k!70)))
(assert
 (let (($x77 (not k!80)))
 (or $x77 k!90 k!100)))
(assert
 (let (($x90 (not k!210)))
 (or $x90 k!220 k!230 k!240)))
(assert
 (let (($x83 (not k!140)))
 (or $x83 k!250 k!260 k!270)))
(assert
 (let (($x97 (not k!280)))
 (or $x97 k!290 k!300 k!310 k!320)))
(assert
 (let (($x98 (not k!290)))
 (or $x98 k!330 k!340)))
(assert
 (or k!360 k!370 k!380 k!390))
(assert
 (let (($x112 (not k!430)))
 (or $x112 k!440 k!450)))
(assert
 (let (($x106 (not k!370)))
 (or k!60 k!130 k!250 k!270 $x106)))
(assert
 (let (($x82 (not k!130)))
 (or $x82 k!360 k!390)))
(assert
 (let (($x82 (not k!130)))
 (or $x82 k!250 k!270)))
(assert
 (or k!60 k!130 k!250 k!260 k!270 k!370))
(assert
 (let (($x91 (not k!220)))
 (or $x91 k!290 k!320)))
(assert
 (let (($x75 (not k!60)))
 (or $x75 k!380 k!390)))
(assert
 (let (($x113 (not k!440)))
 (or k!380 k!390 $x113)))
(assert
 (let (($x114 (not k!450)))
 (or k!360 k!370 k!390 $x114)))
(assert
 (let (($x92 (not k!230)))
 (or $x92 k!290 k!310)))
(assert
 (let (($x93 (not k!240)))
 (or $x93 k!290 k!300)))
(check-sat)

