#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
CXX=${CXX:-c++}
# Intentional word splitting for caller-provided compiler flags.
FLAGS="-std=c++11 -Wall -Wextra -Wpedantic -Werror -O2 ${CXXFLAGS:-}"
$CXX $FLAGS -Iinclude src/irie.cpp tests/test_irie.cpp -o build/irie_tests
$CXX $FLAGS -Iinclude src/irie.cpp src/target/null/main.cpp -o build/irie_null
./build/irie_tests
./build/irie_null
