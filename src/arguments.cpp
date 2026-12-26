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
 * @file: clime/arguments.cpp
 *
 *  Created by soultaker on 18/08/16.
*******************************************************************************/
#include "clime/parser.hpp"

#include "errorCategory.hpp"

#include <textparse/parse.hpp>

#include <algorithm>


using namespace Solace;
using namespace clime;


namespace /* anonymous */ {

/// Parse a value into the caller's destination. Holds only a pointer, so options stay small and copyable.
template <typename T>
struct ValueParser {
	T* dest;

	Optional<Error> parse(StringView value, Parser::Context const& context) const noexcept {
		auto maybeValue = textparse::parse<T>(value);
		if (!maybeValue) {
			return context.detailed ? maybeValue.moveError()
									: makeParserError(ParserError::OptionParsing, context.name);
		}

		*dest = *maybeValue;

		return none;
	}

	/// Called as an option callback.
	Optional<Error> operator() (Optional<StringView> const& value, Parser::Context const& context) const noexcept {
		if (!value) {
			return makeParserError(ParserError::ValueExpected, context.name);
		}

		return parse(*value, context);
	}

	/// Called as an argument callback.
	Optional<Error> operator() (StringView value, Parser::Context const& context) const noexcept {
		return parse(value, context);
	}
};


/// A flag: given alone it means true, otherwise its value is parsed as a boolean, as in --flag=no.
struct FlagParser {
	bool* dest;

	Optional<Error> operator() (Optional<StringView> const& value, Parser::Context const& context) const noexcept {
		if (!value) {
			*dest = true;

			return none;
		}

		return ValueParser<bool>{dest}.parse(*value, context);
	}
};


struct StringViewWriter {
	StringView* dest;

	Optional<Error> operator() (Optional<StringView> const& value, Parser::Context const& context) const noexcept {
		if (!value) {
			return makeParserError(ParserError::ValueExpected, context.name);
		}

		*dest = *value;

		return none;
	}

	Optional<Error> operator() (StringView value, Parser::Context const&) const noexcept {
		*dest = value;

		return none;
	}
};

}  // anonymous namespace


Parser::Option::Option(std::initializer_list<StringLiteral> names,
					   StringLiteral description,
					   ArgumentValue expectsArgument,
					   OptionCallback callback)
	: _description{description}
	, _expectsArgument{expectsArgument}
	, _callback{callback}
{
	assertTrue(names.size() <= MaxNames, "Parser::Option: too many names");
	for (auto const& name : names) {
		_names[_nNames] = name;
		_nNames += 1;
	}
}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, StringView* dest)
	: Option{names, desc, ArgumentValue::Required, StringViewWriter{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, int8* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<int8>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, uint8* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<uint8>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, int16* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<int16>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, uint16* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<uint16>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, int32* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<int32>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, uint32* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<uint32>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, int64* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<int64>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, uint64* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<uint64>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, float32* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<float32>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, float64* dest)
	: Option{names, desc, ArgumentValue::Required, ValueParser<float64>{assertNotNull(dest)}}
{}

Parser::Option::Option(std::initializer_list<StringLiteral> names, StringLiteral desc, bool* dest)
	: Option{names, desc, ArgumentValue::Optional, FlagParser{assertNotNull(dest)}}
{}


Parser::Argument::Argument(StringLiteral name, StringLiteral description, StringView* dest)
	: Argument{name, description, StringViewWriter{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, int8* dest)
	: Argument{name, description, ValueParser<int8>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, uint8* dest)
	: Argument{name, description, ValueParser<uint8>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, int16* dest)
	: Argument{name, description, ValueParser<int16>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, uint16* dest)
	: Argument{name, description, ValueParser<uint16>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, int32* dest)
	: Argument{name, description, ValueParser<int32>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, uint32* dest)
	: Argument{name, description, ValueParser<uint32>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, int64* dest)
	: Argument{name, description, ValueParser<int64>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, uint64* dest)
	: Argument{name, description, ValueParser<uint64>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, float32* dest)
	: Argument{name, description, ValueParser<float32>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, float64* dest)
	: Argument{name, description, ValueParser<float64>{assertNotNull(dest)}}
{}

Parser::Argument::Argument(StringLiteral name, StringLiteral description, bool* dest)
	: Argument{name, description, ValueParser<bool>{assertNotNull(dest)}}
{}


bool
Parser::Argument::isTrailing() const noexcept {
	return name().equals("*");
}


bool
Parser::Option::isMatch(StringView name) const noexcept {
	return std::ranges::any_of(names(), [name](StringView optName) noexcept { return optName == name; });
}


Optional<Error>
Parser::Option::match(Optional<StringView> const& value, Context const& cntx) const {
	return _callback(value, cntx);
}


Optional<Error>
Parser::Argument::match(StringView value, Context const& cntx) const {
	return _callback(value, cntx);
}
