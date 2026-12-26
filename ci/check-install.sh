#!/usr/bin/env bash
# Build both README consumers outside the source and installation trees.
set -euo pipefail
work=$(mktemp -d)
./configure --enable-pkgconfig --prefix="$work/stage"
make install CONAN_FLAGS="-g PkgConfigDeps ${CONAN_FLAGS:-}"
mv "$work/stage" "$work/moved"
deps="$PWD/build/Release/generators"
export PKG_CONFIG_PATH="$work/moved/lib/pkgconfig:$deps"
version=$(conan inspect . --format=json | python3 -c 'import json,sys; print(json.load(sys.stdin)["version"])')
test "$(pkg-config --modversion libclime)" = "$version"
# shellcheck disable=SC2016
sed -n '/^```cpp$/,/^```$/p' README.md | sed '1d;$d' > "$work/example.cpp"
# shellcheck disable=SC2016
sed -n '/^```cmake$/,/^```$/p' README.md | sed '1d;$d' > "$work/CMakeLists.txt"
cd "$work"
# shellcheck disable=SC2046
c++ -std=c++23 example.cpp $(pkg-config --cflags --libs --static libclime) -o greet
test "$(./greet --name Ada)" = "Hello 'Ada'"
cmake -S . -B consumer -DCMAKE_PREFIX_PATH="$work/moved;$deps" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_STANDARD=14
cmake --build consumer
test "$(./consumer/greet --version)" = "cli_single 1.0.0"
if ./consumer/greet --bad 2>error; then exit 1; fi
grep -qx 'Invalid argument at index 1' error
