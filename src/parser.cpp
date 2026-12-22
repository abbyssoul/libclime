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

#include "errorCategory.hpp"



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


using Index			 = Parser::Context::size_type;
using Diagnostic	 = Parser::Diagnostic;
using DetailedResult = Result<Parser::ParseResult, Diagnostic>;


Result<StringView, Diagnostic>
tokenAt(Parser::Context::ArgVector args, Index index) {
	if (!args[index]) {
		return Diagnostic{index, {}, makeParserError(ParserError::InvalidInput, "null string as input")};
	}
	auto token = makeStringView(args[index]);
	if (!token) {
		return Diagnostic{index, {}, token.moveError()};
	}

	return Ok(*token);
}


Result<Index, Diagnostic>
parseOptions(Parser::Context const& context, ArrayView<Parser::Option const> options) {
	auto const prefix = context.parser.optionPrefix();
	auto	   i	  = context.offset;
	for (; i < context.argv.size(); ++i) {
		auto token = tokenAt(context.argv, i);
		if (!token) {
			return token.moveError();
		}
		if (!(*token).startsWith(prefix)) {
			break;
		}

		auto [name, value]			= parseOption(*token, prefix, context.parser.valueSeparator());
		Parser::Option const* match = nullptr;
		for (auto const& option : options) {
			if (option.isMatch(name)) {
				if (match) {
					return Diagnostic{i, name, makeParserError(ParserError::InvalidInput, "Ambiguous option")};
				}
				match = &option;
			}
		}
		if (!match) {
			return Diagnostic{i, name, makeParserError(ParserError::UnexpectedValue, "Unexpected option")};
		}

		auto const optionContext = context.withOffsetAndName(i, name);
		auto const policy		 = match->argumentExpectations();
		if (policy == Parser::ArgumentValue::NotRequired && value) {
			return Diagnostic{i, name, makeParserError(ParserError::UnexpectedValue, "Option takes no value")};
		}

		// Only a required value consumes a separate token. Optional values must be attached.
		if (policy == Parser::ArgumentValue::Required && !value) {
			if (i + 1 == context.argv.size()) {
				return Diagnostic{i, name, makeParserError(ParserError::ValueExpected, "No value given")};
			}
			auto next = tokenAt(context.argv, i + 1);
			if (!next) {
				return Diagnostic{i + 1, name, next.getError().cause};
			}
			if ((*next).startsWith(prefix)) {
				return Diagnostic{i, name, makeParserError(ParserError::ValueExpected, "No value given")};
			}
			value = next.moveResult();
			++i;
		}

		if (auto error = match->match(value, optionContext)) {
			return Diagnostic{i, name, error.move()};
		}
	}

	return Ok(i);
}


DetailedResult
parseCommand(Parser::Command const& command, Parser::Context const& context) {
	auto position = parseOptions(context, command.options());
	if (!position) {
		return position.moveError();
	}

	auto const first = *position;
	auto const end	 = context.argv.size();
	if (!command.commands().empty()) {
		if (first == end) {
			return Diagnostic{end, {}, makeParserError(ParserError::InvalidNumberOfArgs, "Missing command")};
		}

		// parseOptions already checked the first positional token.
		auto const name	 = StringView{context.argv[first]};
		auto const entry = command.findCommand(name);
		if (!entry) {
			return Diagnostic{first, name, makeParserError(ParserError::UnexpectedValue, "Command not supported")};
		}
		return parseCommand((*entry).command, context.withOffsetAndName(first + 1, name));
	}

	auto const arguments = command.arguments();
	auto const trailing	 = !arguments.empty() && arguments[arguments.size() - 1].isTrailing();
	auto const minimum	 = arguments.size() - (trailing ? 1 : 0);
	auto const count	 = end - first;
	if (count < minimum) {
		return Diagnostic{end, arguments[count].name(),
						  makeParserError(ParserError::InvalidNumberOfArgs, "Not enough arguments")};
	}
	if (!trailing && count > minimum) {
		auto const code = arguments.empty() ? ParserError::UnexpectedValue : ParserError::InvalidNumberOfArgs;
		return Diagnostic{first + minimum, {}, makeParserError(code, "Too many arguments")};
	}

	for (Index i = 0; i < count; ++i) {
		auto const& target = arguments[i < minimum ? i : minimum];
		auto const	name   = target.name();
		auto		token  = tokenAt(context.argv, first + i);
		if (!token) {
			return Diagnostic{first + i, name, token.getError().cause};
		}
		if (auto error = target.match(*token, context.withOffsetAndName(first + i, name))) {
			return Diagnostic{first + i, name, error.move()};
		}
	}

	return Ok(command.action());
}


Result<Parser::ParseResult, Error>
compactResult(DetailedResult result) {
	if (result) {
		return Ok(result.moveResult());
	}

	return result.moveError().cause;
}


DetailedResult
parseInput(Parser const& parser, Parser::Context::ArgVector args, bool detailed) {
	if (args.empty()) {
		return parseCommand(parser.defaultAction(), {args, 0, {}, parser, detailed});
	}

	auto name = tokenAt(args, 0);
	if (!name) {
		return name.moveError();
	}
	return parseCommand(parser.defaultAction(), {args, 1, *name, parser, detailed});
}


DetailedResult
parseInput(Parser const& parser, int argc, char const* argv[], bool detailed) {
	if (argc < 0) {
		return Diagnostic{0, {}, makeParserError(ParserError::InvalidNumberOfArgs, "Negative argument count")};
	}
	if (argc && !argv) {
		return Diagnostic{0, {}, makeParserError(ParserError::InvalidInput, "Null argument vector")};
	}

	return parseInput(parser, arrayView(argv, static_cast<size_t>(argc)), detailed);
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


DetailedResult
Parser::parseDetailed(Context::ArgVector args) const {
	return parseInput(*this, args, true);
}


DetailedResult
Parser::parseDetailed(int argc, char const* argv[]) const {
	return parseInput(*this, argc, argv, true);
}


Result<Parser::ParseResult, Error>
Parser::parse(Context::ArgVector args) const {
	return compactResult(parseInput(*this, args, false));
}


Result<Parser::ParseResult, Error>
Parser::parse(int argc, char const* argv[]) const {
	return compactResult(parseInput(*this, argc, argv, false));
}
