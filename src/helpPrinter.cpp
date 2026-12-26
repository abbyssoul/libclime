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
/*******************************************************************************
 * @file: clime/helpPrinter.cpp
 *
*******************************************************************************/

#include "clime/parser.hpp"
#include "clime/utils.hpp"

#include "errorCategory.hpp"

#include <solace/posixErrorDomain.hpp>
#include <solace/output_utils.hpp>

#include <iostream>


using namespace Solace;
using namespace clime;


namespace /* anonymous */ {

/// Write `count` spaces, so that columns line up without formatting into a temporary string.
void pad(std::ostream& output, size_t count) {
	for (size_t i = 0; i < count; ++i) {
		output.put(' ');
	}
}


void formatOption(std::ostream& output, char prefixChar, Parser::Option const& option) {
	constexpr size_t NamesColumnWidth = 26;

	output << "  ";
	size_t namesWidth = 0;
	bool chained = false;
	for (auto const& optName : option.names()) {
		if (chained) {
			output << ", ";
			namesWidth += 2;
		}

		output << prefixChar;
		namesWidth += 1;
		if (optName.length() != 1) {
			output << prefixChar;
			namesWidth += 1;
		}
		output << optName;
		namesWidth += optName.length();

		chained = true;
	}

	pad(output, (namesWidth < NamesColumnWidth) ? NamesColumnWidth - namesWidth : 1);
	output << option.description() << '\n';
}


void formatCommand(std::ostream& output, StringView name, Parser::Command const& cmd) {
	constexpr size_t NameColumnWidth = 16;

	output << "  " << name;
	pad(output, (name.size() < NameColumnWidth) ? NameColumnWidth - name.size() : 1);
	output << cmd.description() << '\n';
}

}  // namespace


Result<void, Error>
HelpFormatter::operator() (std::ostream& output, StringView progname, Parser::Command const& cmd) const {
	output << "Usage: " << progname;  // Path::parse(c.argv[0]).getBasename();

    if (!cmd.options().empty()) {
        output << " [options]";
    }

    if (!cmd.arguments().empty()) {
        for (auto const& arg : cmd.arguments()) {
            output << " [" << arg.name() <<"]";
        }
    }


    if (!cmd.commands().empty()) {
        output << " <command>";
    }

	output << '\n';
	output << cmd.description() << '\n';

    if (!cmd.options().empty()) {
		output << "Options:\n";

        for (auto const& opt : cmd.options()) {
            formatOption(output, _optionsPrefix, opt);
        }
    }

    if (!cmd.commands().empty()) {
		output << "Commands:\n";

        for (auto const& subcmd : cmd.commands()) {
            formatCommand(output, subcmd.name, subcmd.command);
        }
    }

	if (!output) {
		return makeError(GenericError::IO, "HelpFormatter");
	}

	return Ok();
}



Result<void, Error>
VersionPrinter::operator() (std::ostream& output) const {
	output << _canonicalAppName << " " << _version << std::endl;
	if (!output) {
		return makeError(GenericError::IO, "VersionPrinter");
	}

	return Ok();
}



Parser::Option
Parser::printVersion(StringView appName, Version const& appVersion) {
    return {{"v", "version"}, "Print version", Parser::ArgumentValue::NotRequired,
            [appName, &appVersion] (Optional<StringView> const&, Context const&) -> Optional<Error> {
				VersionPrinter{appName, appVersion}
                    (std::cout);

				return makeParserError(ParserError::NoError, "version");
			}};
}


Parser::Option
Parser::printHelp() {
	return {{"h", "help"}, "Print help", Parser::ArgumentValue::Optional,
			[](Optional<StringView> const& value, Context const& cntx) -> Optional<Error> {
				auto printer = HelpFormatter{cntx.parser.optionPrefix()};

				if (value) {
					auto const maybeEntry = cntx.parser.defaultAction().findCommand(value.get());
					if (!maybeEntry) {
						return makeError(BasicError::InvalidInput, "help");
					}

					auto const& entry = *maybeEntry;
					printer(std::cout, entry.name, entry.command);
                } else {
					printer(std::cout,
							cntx.argv[0],
							cntx.parser.defaultAction());
				}

				return makeParserError(ParserError::NoError, "help");
			}};
}


Parser::CommandEntry
Parser::printVersionCmd(StringView appName, Version const& appVersion) {
	return {
		StringView{"version"},
		Parser::Command{"Print version", [appName, &appVersion]() -> Result<void, Error> {
			return VersionPrinter{appName, appVersion}(std::cout);
		}}
	};
}


Parser::CommandEntry
Parser::printHelpCmd(StringView name, Parser const& parser, std::ostream& output) {
	return {"help", {"Print help", [name, &parser, &output]() {
						 return HelpFormatter{parser.optionPrefix()}(output, name, parser.defaultAction());
					 }}};
}
