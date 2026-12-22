libclime
==================
[![CI][ci-shield]][ci-link]
[![License][license-shield]][license-link]

[ci-shield]: https://github.com/abbyssoul/libclime/actions/workflows/ci.yml/badge.svg
[ci-link]: https://github.com/abbyssoul/libclime/actions/workflows/ci.yml
[license-shield]: https://img.shields.io/badge/License-Apache%202.0-blue.svg
[license-link]: https://opensource.org/licenses/Apache-2.0

A command line parser for modern C++ that never allocates memory.

The caller declares options, arguments and commands, each with a typed destination: a variable, a container or a
callback. The parser reads `argv` and writes each value into its destination. It borrows the caller's tables
rather than copying them, and stores callbacks in place, so configuring and running it allocates nothing. Only a
destination the caller chooses may allocate, such as a `std::vector` that collects repeated values.

- **Typed destinations.** `bool`, the integer types, `float32`/`float64` and `StringView`. Values are converted
  with [libtextparse](https://github.com/abbyssoul/libtextparse): the whole value must match, so `--count=12abc`
  is an error rather than 12.
- **Borrowed tables.** `Parser::options()`, `arguments()` and `commands()` take a braced list, a C array or an
  `ArrayView`. A braced list may only configure a temporary parser that is used in the same expression, so a
  table can not dangle. A parser that outlives its statement takes named arrays.
- **In-place callbacks.** `Callback` stores a small const-callable object without allocating. Pass `std::ref` to
  use a larger or stateful one.
- **Errors are values.** `parse()` returns `Result<Action, Error>`: the action selected on the command line, or
  why the arguments were rejected. Printing help or the version is reported as an empty error, so that the
  program can exit successfully.


# Using this library

```cpp
#include <clime/parser.hpp>
...
int main(int argc, char const* argv[]) {
	int intValue = 0;
	auto floatValue = 0.0f;
	auto userName = StringView{getenv("USER")};

	auto const res = Parser("clime: single action example")
			.options({
				Parser::printHelp(),
				Parser::printVersion(kAppName, kAppVersion),
				{{"i", "intOption"},	"useless int parameter for the demo", &intValue},
				{{"fOption"},			"floating point value for the demo", &floatValue},
				{{"u", "name"},			"user name to greet", &userName}
			})
			.parse(argc, argv);

	if (!res) {
		auto& error = res.getError();
		if (error) {
			std::cerr << error << '\n';
			return EXIT_FAILURE;
		}

		return EXIT_SUCCESS;  // Help or version was printed
	}

	std::cout << "Hello '" << userName << "'" << std::endl;

	return EXIT_SUCCESS;
}
```

A value is given as `--name value` or `--name=value`. A flag (an option whose value is optional) takes a value
only when it is attached with `=`, as in `--verbose=no`, so `--verbose file` leaves `file` as an argument.
A negative number must be attached too: `--offset=-7`.

See [examples](examples/) for commands and repeated values.


## Dependencies
This library depends on [libsolace](https://github.com/abbyssoul/libsolace) for its views, `Result` and `Optional`,
and on [libtextparse](https://github.com/abbyssoul/libtextparse) to convert text into values. Both are resolved
by Conan; see [CONTRIBUTING.md](CONTRIBUTING.md).

## Contributing changes
The framework is work in progress and contributions are very welcomed.
Please see  [`CONTRIBUTING.md`](CONTRIBUTING.md) for details on how to contribute to
this project.

Please note that in order to maintain code quality a set of static code analysis tools is used as part of the build process.
Thus all contributions must be verified by this tools before PR can be accepted.


# Building

### Build tool dependencies
In order to build this project following tools must be present in the system:
* git (to check out project and it’s external modules, see dependencies section)
* doxygen (for documentation)
* cppcheck (static code analysis, latest version from git is used as part of the 'codecheck' step)
* cpplint (for static code analysis in addition to cppcheck)
* valgrind (for runtime code quality verification)

The code builds as C++17 through C++23. [CI](.github/workflows/ci.yml) builds and tests it on Linux (x86_64 and
arm64, GCC and Clang), macOS (arm64 and x86_64) and Windows (MSVC, experimental), like libsolace.
To install build tools on Debian based Linux distribution:
```shell
sudo apt-get update -qq
sudo apt-get install git doxygen python-pip valgrind ggcov
sudo pip install cpplint
```

The library has one external dependency: [libsolace](https://github.com/abbyssoul/libsolace) which is managed via conan.
Please make sure [conan is installed](https://docs.conan.io/2/installation.html) on your system if you want to build this project.

The build uses [Conan 2](https://docs.conan.io/2/installation.html). libsolace are not on ConanCenter in their
current form, so export their recipes into the Conan cache once before the first build:
```shell
bash ci/export-deps.sh                 # clones the dependencies into build/deps
DEPS_SOURCE=.. bash ci/export-deps.sh  # or uses sibling checkouts
```
To build and test the Conan package itself: `conan create . --build=missing`.


## Building the project
```shell
# In the project check-out directory:
# To build debug version with sanitizer enabled (recommended for development)
./configure --enable-debug --enable-sanitizer

# To build the library it self
make

# To build and run unit tests:
make test

# To run valgrind on test suit:
# Note: `valgrind` doesn’t work with ./configure --enable-sanitize option
make verify

# To build API documentation using doxygen:
make doc
```

To install locally for testing:
```shell
make --prefix=/user/home/<username>/test/lib install
```
To install system wide (as root):
```shell
make install
```
To run code quality check before submission of a patch:
```shell
# Verify code quality before submission
make codecheck
```


## License
Please see LICENSE file for details


## Authors
Please see AUTHORS file for the list of contributors
