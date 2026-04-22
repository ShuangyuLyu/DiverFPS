#===------------------------------------------------------------------------===#
#
#                                      JFS
#
# Copyright 2017-2018 Daniel Liew
#
# This file is distributed under the MIT license.
# See LICENSE.txt for details.
#
#===------------------------------------------------------------------------===#
add_executable(DiverFPS
  main.cpp
)

# Needed for command line support
jfs_get_llvm_components(llvm_components support)

target_link_libraries(
  DiverFPS
  PRIVATE
  ${llvm_components}
  JFSSupport
  JFSCore
  JFSTransform
  JFSFuzzingCommon
  JFSFuzzingCommonCmdLine
  JFSZ3Backend
  JFSCXXFuzzingBackend
  JFSCXXFuzzingBackendCmdLine
  gmp
)

# Rename output binary to avoid conflict
set_property(TARGET DiverFPS PROPERTY OUTPUT_NAME diverfps)
