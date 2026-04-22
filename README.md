# *DiverFPS*: Generating Diverse Solutions for Floating-Point SMT Formulas

*DiverFPS* is a novel and effective SMT sampler for the floating-point theory.
Given SMT formulas in QF_FP or QF_BVFP logics, it generates solution sets that achieve the target AST-coverage while remaining as small as possible.

## How to Obtain *DiverFPS*

*DiverFPS* is [publicly available on Github](https://github.com/DiverFPS/DiverFPS). To obtain *DiverFPS*, a user may use `git clone` to get a local copy of the Github repository:

```sh
git clone https://github.com/DiverFPS/DiverFPS.git
```

## Instructions for Building *DiverFPS*

DiverFPS is built on top of [Z3](https://github.com/Z3Prover/z3), [JFSampler](https://github.com/srg-imperial/jfs-sampling), and [LibFuzzer](https://llvm.org/docs/LibFuzzer.html).
To build DiverFPS from source, please clone this repo and follow the following steps.

```sh
# note: you need to change the directory paths to your own paths
# build z3
export Z3_SRC_DIR=/home/user/z3/src
export Z3_BUILD_DIR=/home/user/z3/build
scripts/dist/build_z3.sh
# download LLVM 6.0
export LLVM_BUILD_DIR=/home/user/llvm
scripts/dist/download_llvm.sh
# install lit
pip install lit==0.5.0
# build DiverFPS
scripts/dist/build_diverfps.sh
```

Note that *DiverFPS* should be built on a 64-bit GNU/Linux operating system.

## Instructions for Running *DiverFPS*

After building *DiverFPS*, users may run it with the following command:
```sh
bash run.sh [SEED] [TIME_LIMIT] [INPUT_FILE] [OUTPUT_FILE] <optional_parameters> <hyper-parameter>
```

For the required parameters, we list them as follows.
| Parameter      | Allowed Values               | Description                                  |
| --- | --- | --- |
| SEED           | integer                      | Random seed for reproducibility              |
| TIME\_LIMIT    | integer                      | Maximum runtime in seconds                   |
| INPUT\_FILE    | file path                    | Input SMT formula (.smt2)                    |
| OUTPUT\_FILE   | file path                    | Output file to save results                  |


For the optional flags, we list them as follows.
| Flag                            | Description                                                                                                      |
| --- | --- |
| `-not-restart`                  | Disables solution-driven restart strategy                                                                        |
| `-not-use-context-aware-encode` | Disables context-aware encoding                                                                                  |
| `-just-remove`                  | Replaces coverage-driven pruning with a simple strategy that discards solutions not contributing to AST-coverage |
| `-binary-score`                 | Removes the scoring heuristics while retaining the coverage-driven pruning framework |

For the hyper-parameter:
| Hyper-parameter  | Allowed Values | Default | Description                                                                               |
| --- | --- | --- | --- |
| `-restart-lambda` | integer        | 100     | The hyper-parameter $\lambda$ |
| `-min-opt-time`   | integer        | 10      | The reserved time for pruning |

## Example Command for Running *DiverFPS*

```sh
bash run.sh 1 60 example.smt2 example_sample.txt
```

The command above runs *DiverFPS* on `example.smt2`.
The resulting solution set will be saved in `example_sample.txt`.

## Benchmarks

The `benchmarks/` directory contains two subdirectories of testing benchmarks.

+ The `benchmarks/QF_FP` subdirectory includes 160 QF_FP benchmarks.

+ The `benchmarks/QF_BVFP` subdirectory includes 702 QF_BVFP benchmarks.

All benchmarks we used are the same as those used in [JFSampler](https://github.com/srg-imperial/jfs-sampling).

## Experimental Results

The `experimental_results/` directory contains 7 subdirectories, each storing `.csv` files with experimental results:

+ `experimental_results/Results_of_DiverFPS_and_its_SOTA_competitors/`: Results of *DiverFPS* and its state-of-the-art competitors.

+ `experimental_results/Results_of_DiverFPS_and_its_alternative_versions/`: Results of *DiverFPS* and its alternative versions.

+ `experimental_results/Results_of_DiverFPS_with_different_cutoff_time_settings/`: Results of *DiverFPS* under different cutoff time settings.

+ `experimental_results/Results_of_DiverFPS_with_different_lambda_settings/`: Results of *DiverFPS* under different $\lambda$ settings.

+ `experimental_results/Results_of_significance_test_with_JFSampler/`: Statistical significance test results comparing *DiverFPS* with JFSampler.

+ `experimental_results/Results_of_significance_test_with_SMTSampler/`: Statistical significance test results comparing *DiverFPS* with SMTSampler.

+ `experimental_results/Results_on_real-world_embedded_software_testing/`: Results of *DiverFPS* and its state-of-the-art competitors on real-world embedded software testing.
