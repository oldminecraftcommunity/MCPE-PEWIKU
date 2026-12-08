add_library(doctest INTERFACE)
# Users include it as <doctest/doctest.h>.
target_include_directories(doctest SYSTEM INTERFACE "${PROJECT_SOURCE_DIR}/third_party")
