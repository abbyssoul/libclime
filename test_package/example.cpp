#include <clime/parser.hpp>
#include <solace/output_utils.hpp>

#include <cstdlib>	 // EXIT_SUCCESS/EXIT_FAILURE
#include <iostream>	 // std::cerr

using namespace clime;

int
main(int argc, char const* argv[]) {
	auto const version = Solace::Version{1, 0, 1};
	auto const res	   = Parser("clime cli single action example")
							 .options({Parser::printHelp(), Parser::printVersion("Package test", version)})
							 .parse(argc, argv);

	if (!res && res.getError()) {
		std::cerr << res.getError();
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
