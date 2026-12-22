/*
*  Copyright 2018 Ivan Ryabov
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

/**
 * An example of command line argument parser for a single action CLI.
*/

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
