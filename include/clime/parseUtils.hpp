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
 * libclime: Text parsing utils
 *	@file		parseUtils.hpp
 *	@brief		Various text parsing utils that has not found a better home yet.
 ******************************************************************************/
#pragma once
#ifndef CLIME_PARSEUTILS_HPP
#define CLIME_PARSEUTILS_HPP

#include <textparse/parse.hpp>

#include <solace/types.hpp>
#include <solace/stringView.hpp>
#include <solace/result.hpp>
#include <solace/error.hpp>


namespace clime {

// Prefer textparse::parse<T>() from libtextparse, which these functions forward to.

[[deprecated("Use textparse::parseBool")]]
Solace::Result<bool, Solace::Error> tryParseBoolean(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseInt8")]]
Solace::Result<Solace::int8, Solace::Error> tryParseInt8(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseInt16")]]
Solace::Result<Solace::int16, Solace::Error> tryParseInt16(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseInt32")]]
Solace::Result<Solace::int32, Solace::Error> tryParseInt32(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseInt64")]]
Solace::Result<Solace::int64, Solace::Error> tryParseInt64(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseUInt8")]]
Solace::Result<Solace::uint8, Solace::Error> tryParseUInt8(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseUInt16")]]
Solace::Result<Solace::uint16, Solace::Error> tryParseUInt16(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseUInt32")]]
Solace::Result<Solace::uint32, Solace::Error> tryParseUInt32(Solace::StringView value) noexcept;

[[deprecated("Use textparse::parseUInt64")]]
Solace::Result<Solace::uint64, Solace::Error> tryParseUInt64(Solace::StringView value) noexcept;


/// Compatibility wrapper. New code should call textparse::parse<T> directly.
template <typename T>
[[deprecated("Use textparse::parse<T>")]]
Solace::Result<T, Solace::Error>
tryParse(Solace::StringView value) noexcept {
	return textparse::parse<T>(value);
}

}  // End of namespace clime
#endif  // CLIME_PARSEUTILS_HPP
