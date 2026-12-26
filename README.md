libclime
==================
[![CI][ci-shield]][ci-link]
[![License][license-shield]][license-link]

[ci-shield]: https://github.com/abbyssoul/libclime/actions/workflows/ci.yml/badge.svg
[ci-link]: https://github.com/abbyssoul/libclime/actions/workflows/ci.yml
[license-shield]: https://img.shields.io/badge/License-Apache%202.0-blue.svg
[license-link]: https://opensource.org/licenses/Apache-2.0

libclime is a C++23 command line parser for typed options, positional arguments and subcommands.
It borrows the caller's tables and writes values directly into caller-owned storage. Configuring and parsing
use no heap allocations. Callbacks, printing and growing containers can allocate.

## Try it

Use Git, a C++23 compiler, CMake, Ninja, Make and Conan 2. Run `conan profile detect` once if you
have no default profile. The build uses [libsolace](https://github.com/abbyssoul/libsolace) 0.5.2 or
newer for storage and results, and [libtextparse](https://github.com/abbyssoul/libtextparse) for conversions.

```sh
bash ci/export-deps.sh
./configure
make test examples
cd build/Release/bin
./cli_single --name Ada    # stdout "Hello 'Ada'" and exit 0
./cli_single --version     # stdout "cli_single 1.0.0" and exit 0
./cli_single --bad         # stderr "Invalid argument at index 1" and exit 1
./cli_multi help           # usage and commands on stdout, exit 0
./cli_multi add 2 3        # stdout "2 + 3 = 5" and exit 0
```

The [single-command example](examples/cli_single.cpp) handles help and version requests as successful exits.

```cpp
#include <clime/parser.hpp>
#include <solace/output_utils.hpp>

#include <cstdlib>
#include <iostream>

int
main(int argc, char const* argv[]) {
	using clime::Parser;
	auto const version = Solace::Version{1, 0, 0};
	auto	   name	   = Solace::StringView{"world"};
	auto const action  = Parser{"Greet someone"}
							 .options({
								 Parser::printHelp(),
								 Parser::printVersion("cli_single", version),
								 {{"n", "name"}, "Who to greet", &name},
							 })
							 .parseDetailed(argc, argv);
	if (!action) {
		auto const& error = action.getError();
		if (!error.cause) {
			return EXIT_SUCCESS;
		}
		std::cerr << "Invalid argument at index " << error.index << '\n';
		return EXIT_FAILURE;
	}

	std::cout << "Hello '" << name << "'\n";
	return EXIT_SUCCESS;
}
```

## Parsing rules

- Options precede positional arguments. Use `--name Ada` or `--name=Ada`. Attach negative option values
  with `=`, for example `--offset=-7`. Conversions consume the entire value, so `--count=12abc` fails.
- A boolean flag accepts an attached value such as `--verbose=no`. With `--verbose file`, the flag is true
  and `file` remains positional. A `NotRequired` callback rejects any attached value, including an empty one.
- Repeating an option runs its callback for each occurrence. An alias matching multiple options in one table
  is ambiguous and fails before either callback runs.
- Only a final argument named `*` consumes zero or more remaining values, one callback per value.
  With `source destination *`, both named arguments are mandatory.
- `parse()` returns the selected action or an error. Call the action to run a [command](examples/cli_multi.cpp).
  `parseDetailed()` also reports the original error in `cause`, the name, and the zero-based index into `argv`.
  A separate option value has its own index. A missing positional uses `argc`. Help and version options
  print immediately and stop parsing with a zero error code.
- Earlier destinations may already have changed when a later token fails. For all-or-nothing settings,
  parse into a temporary settings object and commit it on success. Defer external effects until then.

## Storage and lifetimes

Use named arrays for a retained parser or command. A braced list is safe only on a temporary parser
used within that expression. Keep the tables, destinations and referenced callbacks alive through parsing.
Keep `argv` bytes alive while using borrowed values or diagnostics. Each token can contain at most 65,535 bytes.

The returned action is a copy. Its captures still borrow their referents. Keep the application name's bytes
and a named `Solace::Version` alive through version printing, including a later `version` action.
The `help` command now takes `Parser::printHelpCmd(name, parser, output)`. Keep all three alive until invocation.

For repeated comma-separated options, pass `clime::extras::FixedMultivalueParser{values, textparse::parseInt32}`
as a required option callback. Supply a `Solace::InplaceVector<Solace::int32, N>` (stack-allocated, no
`MemoryManager`) or a preallocated `Solace::Vector<Solace::int32>` named `values`.
The [allocating collector](examples/cli_multivalue.cpp) uses `std::vector` and is registered with `std::ref`.
Both collectors roll back the current list on conversion failure. The fixed collector also rolls back on capacity
exhaustion. An empty list adds nothing. New code can use `textparse::parse<T>` directly in custom callbacks.

## Build and install

Run these commands from the checkout. Use `DEPS_SOURCE=.. bash ci/export-deps.sh` to export your local
siblings in place of the pinned commits. Re-export a sibling after editing it. Each Make invocation refreshes
the dependency graph. CI exercises C++23 on Linux, with additional macOS and experimental Windows builds.

```sh
conan create . --build=missing
./configure --enable-debug --enable-sanitizer
make test
make codecheck  # cpplint 1.6.1 and Cppcheck 2.23.0
make doc        # Doxygen
./configure --enable-pkgconfig --prefix="$HOME/.local"
make install
```

A CMake consumer can use the Conan toolchain or installed packages for all three libraries.
For the latter, set `CMAKE_PREFIX_PATH` to the installation prefixes. With pkg-config use
`pkg-config --cflags --libs --static libclime` with all three package descriptors on `PKG_CONFIG_PATH`.

```cmake
cmake_minimum_required(VERSION 3.15)
project(greeting LANGUAGES CXX)
find_package(libclime CONFIG REQUIRED)
add_executable(greet example.cpp)
target_link_libraries(greet PRIVATE libclime::libclime)
```

See [CONTRIBUTING.md](CONTRIBUTING.md), [AUTHORS](AUTHORS) and [LICENSE](LICENSE).
