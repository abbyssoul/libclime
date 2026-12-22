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
 * @file: parseUtils.cpp
 *
 *  Created by soultaker on 18/08/16.
*******************************************************************************/

#include "clime/parseUtils.hpp"

#include <textparse/parse.hpp>


using namespace Solace;
using namespace clime;

// These functions predate libtextparse and forward to it: the whole value must be valid, as in "12" but not "12abc".

Result<bool, Error> clime::tryParseBoolean(StringView value) noexcept { return textparse::parseBool(value); }

Result<int8, Error> clime::tryParseInt8(StringView value) noexcept { return textparse::parseInt8(value); }
Result<int16, Error> clime::tryParseInt16(StringView value) noexcept { return textparse::parseInt16(value); }
Result<int32, Error> clime::tryParseInt32(StringView value) noexcept { return textparse::parseInt32(value); }
Result<int64, Error> clime::tryParseInt64(StringView value) noexcept { return textparse::parseInt64(value); }

Result<uint8, Error> clime::tryParseUInt8(StringView value) noexcept { return textparse::parseUInt8(value); }
Result<uint16, Error> clime::tryParseUInt16(StringView value) noexcept { return textparse::parseUInt16(value); }
Result<uint32, Error> clime::tryParseUInt32(StringView value) noexcept { return textparse::parseUInt32(value); }
Result<uint64, Error> clime::tryParseUInt64(StringView value) noexcept { return textparse::parseUInt64(value); }
