/*
*  Copyright 2016 Ivan Ryabov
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
 * @file: clime/parser.cpp
 *
 *  Created by soultaker on 18/08/16.
*******************************************************************************/

#include "clime/parser.hpp"
#include "clime/utils.hpp"

#include "errorCategory.hpp"

#include <solace/posixErrorDomain.hpp>


using namespace Solace;
using namespace clime;


namespace /* anonymous */ {

Result<void, Error>
idleAction() noexcept {
	return Ok();
}


struct OptionToken {
	StringView name;
	Optional<StringView> value;
};


OptionToken
parseOption(StringView arg, char prefix, char valueSeparator) noexcept {
    StringView::size_type const startIndex = (arg.substring(1).startsWith(prefix)) ? 2 : 1;
    if (startIndex >= arg.length()) {
		return {StringView{}, none};
    }

    auto endIndex = startIndex;
    while ((endIndex < arg.length()) && arg[endIndex] != valueSeparator) {
        ++endIndex;
    }

	if (endIndex < arg.length()) {
		return {arg.substring(startIndex, endIndex), Optional<StringView>{arg.substring(endIndex + 1)}};
	}

	return {arg.substring(startIndex), none};
}


Result<Parser::Context::size_type, Error>
parseOptions(Parser::Context const& cntx,
             ArrayView<Parser::Option const> options,
             char prefix, char separator) {
    auto firstPositionalArgument = cntx.offset;

    // Parse array of strings until we error out or there is no more flags:
	for (decltype(firstPositionalArgument) i = firstPositionalArgument;
		 i < cntx.argv.size();
		 ++i, ++firstPositionalArgument) {

		if (!cntx.argv[i]) {
			return makeParserError(ParserError::InvalidInput, "null string as input");
        }

        auto const arg = StringView{cntx.argv[i]};

        // Check if the arg string starts with a prefix char
        if (!arg.startsWith(prefix)) {  // Nope, not a flag, stop processing options
            break;
        }

        auto [argName, argValue] = parseOption(arg, prefix, separator);
		auto const attachedValue = argValue;  // Given as --name=value
        auto consumeValue = false;

        if (argValue.isNone()) {  // No argument given in --opt=value format, need to examine next argv value
			if (i + 1 < cntx.argv.size()) {  // Check there are more arguments in the argv, so we expect a value
				auto nextArg = StringView{cntx.argv[i + 1]};
                if (!nextArg.startsWith(prefix)) {
					argValue = mv(nextArg);
                    consumeValue = true;
                }
            }
        }

        uint32 numberMatched = 0;

        auto const optCntx = cntx.withOffsetAndName(i, argName);

        for (auto& option : options) {
            if (option.isMatch(argName)) {
				if (argValue.isNone() && Parser::ArgumentValue::Required == option.argumentExpectations()) {
                    // Argument is required but none was given, error out!
					// Error message: "Option '{}' expects a value, but none were given", optCntx.name);
					return makeParserError(ParserError::ValueExpected, "No value given");
                }

				// Only an option that requires a value takes the next argument. An optional value, such as a flag's,
				// must be attached with '=': otherwise `--force target` would read "target" as the flag's value.
				if (consumeValue &&
					Parser::ArgumentValue::Required == option.argumentExpectations()) {
                    consumeValue = false;
                    // Adjust current index in the array
                    ++i;
                    ++firstPositionalArgument;
                }

                numberMatched += 1;

				auto const valueGiven = (Parser::ArgumentValue::Required == option.argumentExpectations())
						? argValue
						: attachedValue;
				auto r = option.match((Parser::ArgumentValue::NotRequired == option.argumentExpectations())
									  ? none
									  : valueGiven,
									  optCntx);
				if (r.isSome()) {
					return r.move();
                }
            }
        }

        if (numberMatched < 1) {
			return makeParserError(ParserError::UnexpectedValue, "Unexpected option");
        }
    }

    return Ok(firstPositionalArgument);
}


Result<Parser::Context::size_type, Error>
parseArguments(Parser::Context const& cntx,
               ArrayView<Parser::Argument const> arguments) {

	bool const expectsTrailingArgument = arguments.empty()
			? false
			: arguments[arguments.size() - 1].isTrailing();

    auto const nbPositionalArguments = cntx.argv.size() - cntx.offset;

    if (nbPositionalArguments < arguments.size() && !expectsTrailingArgument) {
		return makeParserError(ParserError::InvalidNumberOfArgs, "Not enough arguments");
    }

    if (!expectsTrailingArgument && nbPositionalArguments > arguments.size()) {
		return makeParserError(ParserError::InvalidNumberOfArgs, "Too many arguments");
    }

    auto positionalArgument = cntx.offset;

    // Parse array of strings until we error out or there is no more values to consume:
	for (decltype(positionalArgument) i = 0;
		 i < arguments.size() && positionalArgument < cntx.argv.size();
         ++positionalArgument) {

		// Check that we didn't hit the end of argv:
        if (!cntx.argv[positionalArgument]) {
			return makeParserError(ParserError::InvalidInput, "null string as input");
        }

		auto const& targetArg = arguments[i];
        auto const subCntx = cntx.withOffsetAndName(positionalArgument, targetArg.name());

        auto const arg = StringView {cntx.argv[positionalArgument]};
		if (auto maybeError = targetArg.match(arg, subCntx)) {
			return maybeError.move();
        }

		if (i + 1 < arguments.size() || !expectsTrailingArgument) {
            ++i;
        }
    }

    if (cntx.argv.size() == positionalArgument) {
        return Ok(positionalArgument);
    }

	return makeParserError(ParserError::InvalidNumberOfArgs, "Not enough arguments");
}


Result<Parser::ParseResult, Error>
parseCommand(Parser::Command const& cmd, Parser::Context const& cntx) {

    auto optionsParsingResult = parseOptions(cntx,
                                             cmd.options(),
                                             cntx.parser.optionPrefix(),
                                             cntx.parser.valueSeparator());

    if (!optionsParsingResult) {
		return optionsParsingResult.moveError();
    }

    auto const positionalArgument = optionsParsingResult.unwrap();

    // Positional arguments processing
    if (positionalArgument < cntx.argv.size()) {

        if (!cmd.commands().empty()) {
            auto const subcmdName = StringView {cntx.argv[positionalArgument]};
			auto const maybeEntry = cmd.findCommand(subcmdName);
			if (!maybeEntry) {
				return makeParserError(ParserError::UnexpectedValue, "Command not supported");
			}

			return parseCommand((*maybeEntry).command, cntx.withOffsetAndName(positionalArgument + 1, subcmdName));
        } else if (!cmd.arguments().empty()) {
            auto parseResult = parseArguments(cntx.withOffsetAndName(positionalArgument, {}), cmd.arguments());
            if (!parseResult) {
				return parseResult.moveError();
            }

			return Ok(cmd.action());
        } else {
			return makeParserError(ParserError::UnexpectedValue, "Unexpected arguments given");
        }

    } else {
		auto const& arguments = cmd.arguments();
		if ((arguments.empty() && cmd.commands().empty()) ||
			(!arguments.empty() && arguments[arguments.size() - 1].isTrailing())) {
			return Ok(cmd.action());
        }

		return makeParserError(ParserError::InvalidNumberOfArgs, "Not enough arguments");
    }
}


}  // anonymous namespace


Parser::Parser(StringView appDescription) noexcept
	: _prefix{DefaultPrefix}
	, _valueSeparator{DefaultValueSeparator}
	, _defaultAction{appDescription, idleAction}
{
}


Optional<Parser::CommandEntry>
Parser::Command::findCommand(StringView name) const noexcept {
	for (auto const& entry : _commands) {
		if (entry.name == name) {
			return Optional<CommandEntry>{entry};
		}
	}

	return none;
}


Result<Parser::ParseResult, Error>
Parser::parse(Solace::ArrayView<char const*> args) const {
    if (args.empty()) {
        if (_defaultAction.arguments().empty() && _defaultAction.commands().empty()) {
			return Ok(_defaultAction.action());
        }

		return makeParserError(ParserError::InvalidNumberOfArgs, "Not enough arguments");
    }

	return parseCommand(_defaultAction, {
							args,
							1,
							args[0],
							*this});
}


Result<Parser::ParseResult, Error>
Parser::parse(int argc, char const* argv[]) const {
	if (argc < 0) {
		return makeParserError(ParserError::InvalidNumberOfArgs, "Number of arguments can not be negative");
	}

	return parse(arrayView(argv, static_cast<size_t>(argc)));
}
