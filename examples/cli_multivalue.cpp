/*
*  Copyright 2020 Ivan Ryabov
*
*  Licensed under the Apache License, Version 2.0 (the "License");
*  you may not use this file except in compliance with the License.
*  You may obtain a copy of the License at
*
*      http://www.apache.org/licenses/LICENSE-2.0
*
*  Unless required by applicable law or agreed to in writing, software
*  distributed under the License is distributed on an "AS IS" BASIS,
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
*  See the License for the specific language governing permissions and
*  limitations under the License.
*/
#include <clime/parser.hpp>
#include <clime/extras/multivalueParser.hpp>

#include <solace/output_utils.hpp>

#include <iostream>


using namespace Solace;
using namespace clime;


static constexpr StringLiteral      kAppName = "cli_multivalue";
static const Version                kAppVersion = Version{0, 0, 1, "dev"};

/**
 * An example of a command line argument parser accepting repeated value option.
 * @example
 * \code
 ./cli_multivalue -H tcp:1:2,udp:321:xyz --bind "unix:unknown" --bind "unix:known" blagh1 blagh2 blagh3
 * \endcode
 *
 * Note the option -H given a list and --bind being repeated 2 times.
 * This example also demostrates usage of trailing arguments.
*/
int main(int argc, const char **argv) {
	auto files = std::vector<StringView>{};
	auto bindList = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};

	auto const res = Parser(kAppName)
			.options({
				Parser::printHelp(),
				Parser::printVersion(kAppName, kAppVersion),
				{{"H", "bind"}, "example repeatable option",
					 clime::Parser::ArgumentValue::Required, std::ref(bindList)}
			})
			.arguments({
			   {"*", "List of files", [&files](StringView arg, Parser::Context const&) -> Optional<Error> {
					files.emplace_back(arg);
					return none;
				}}
			})
			.parse(argc, argv);

	if (!res) {
		auto& error = res.getError();
		if (error) {
			std::cerr << res.getError() << '\n';
			return EXIT_FAILURE;
		}

		return EXIT_SUCCESS;
	}

	if (bindList.hasValues()) {
		std::cout << "Custom binding points:\n";
		for (auto const& bind : bindList.values) {
			std::cout << "  -" << bind << '\n';
		}
	}

	std::cout << "Trailing arguments:\n";
	for (auto const& trail : files) {
		std::cout << "  -" << trail << '\n';
	}

	return EXIT_SUCCESS;
}
