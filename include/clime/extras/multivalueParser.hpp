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
/*******************************************************************************
 * libclime: Command line arguments parser
 *	@file		clime/extras/multivalueParser.hpp
 *	@brief		Parser for multivalue option.
 ******************************************************************************/
#pragma once
#ifndef CLIME_EXTRAS_MULTIVALUEPARSER_HPP
#define CLIME_EXTRAS_MULTIVALUEPARSER_HPP

#include "clime/parser.hpp"

#include <solace/posixErrorDomain.hpp>

#include <concepts>
#include <vector>  // Opt-in growing destination


namespace clime::extras {

namespace detail {

template <typename R>
concept EmplaceErrorResult = requires(R r) {
	static_cast<bool>(r);
	r.moveError();
};  // NOLINT(readability/braces)

/// Commit one occurrence at a time. A failed list leaves all previous occurrences intact.
template <typename Container, typename F>
Solace::Optional<Error>
appendList(Container& dest, F& parse, Solace::StringView text) {
	using namespace Solace;
	if (text.empty()) {
		return none;
	}

	auto const checkpoint = dest.size();
	auto	   rollback	  = [&dest, checkpoint](Error error) -> Optional<Error> {
		while (dest.size() > checkpoint) {
			dest.pop_back();
		}
		return error;
	};

	for (;;) {
		auto const comma = text.indexOf(',');
		auto	   item	 = parse(comma ? text.substring(0, *comma) : text);
		if (!item) {
			return rollback(item.moveError());
		}
		if constexpr (EmplaceErrorResult<decltype(dest.emplace_back(item.moveResult()))>) {
			auto added = dest.emplace_back(item.moveResult());
			if (!added) {
				return rollback(added.moveError());
			}
		} else {
			dest.emplace_back(item.moveResult());
		}
		if (!comma) {
			return none;
		}
		text = text.substring(*comma + 1);
	}
}

}  // namespace detail


/// An allocating collector for repeated comma-separated options. Register with std::ref.
template <typename ValueType, typename F>
struct MultivalueParser {
	using Value	   = ValueType;
	using ValueSet = std::vector<Value>;

	template <typename U>
	explicit MultivalueParser(U&& parser)
		: _parseValue{Solace::fwd<U>(parser)} {}

	Solace::Result<ValueSet, Error> parseValueList(Solace::StringView value) {
		auto result = ValueSet{};
		if (auto error = detail::appendList(result, _parseValue, value)) {
			return error.move();
		}
		return Solace::Ok(Solace::mv(result));
	}

	Solace::Optional<Error> operator() (Solace::Optional<Solace::StringView> const& value, Parser::Context const&) {
		if (!value) {
			return Solace::makeError(Solace::BasicError::InvalidInput, "Missing list");
		}
		return detail::appendList(values, _parseValue, *value);
	}

	bool hasValues() const noexcept { return !values.empty(); }

	ValueSet values;

private:
	F _parseValue;
};


/// A non-allocating collector for Solace::InplaceVector, Solace::Vector, or any container with size/pop_back.
/// The caller supplies storage and keeps it alive through parsing.
template <typename Container, typename F>
	requires requires(Container& c) { c.size(); c.pop_back(); }
struct FixedMultivalueParser {
	FixedMultivalueParser(Container& dest, F parser)
		: _dest{dest}
		, _parseValue{Solace::mv(parser)} {}

	Solace::Optional<Error> operator() (Solace::Optional<Solace::StringView> const& value,
										Parser::Context const&) const {
		if (!value) {
			return Solace::makeError(Solace::BasicError::InvalidInput, "Missing list");
		}
		return detail::appendList(_dest, _parseValue, *value);
	}

private:
	Container& _dest;
	F		   _parseValue;
};

}  // End of namespace clime::extras
#endif  // CLIME_EXTRAS_MULTIVALUEPARSER_HPP
