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
 * libclime: Command line parser utilities
 *	@file		clime/utils.hpp
 *	@brief		Command line parser helpers
 ******************************************************************************/
#pragma once
#ifndef CLIME_UTILS_HPP
#define CLIME_UTILS_HPP

#include "clime/parser.hpp"

#include <solace/stringView.hpp>
#include <solace/version.hpp>


#include <ostream>


namespace clime {

/**
 * A helper class to print application version string into an output stream.
 * This helper follows GNU '--version' effect description minus copyright string.
 * See https://www.gnu.org/prep/standards/standards.html#g_t_002d_002dversion for more details.
 *
 * The handler is intended to respond to '--version' option to print name and version to standard output and then exit.
 * Following options will be ignored after this handler has been invoked.
 *
 * The output line is meant to be easy to parse and contains the canonical name for of the program:
 *   my_app 1.3.21-release
 *
 * The program’s name should be provided to the constructor and it is not recommended to use argv[0] as
 * it is possible for the same program to be called via different file names / links.
 *
 * GNU standards also recommend that if a program is a part of a package, mention the package name in parentheses:
 *   my_app (My Package) 1.4.32-release
 *
 */
class VersionPrinter {
public:

	constexpr VersionPrinter(Solace::StringView canonicalAppName, Solace::Version const& version) noexcept
		: _canonicalAppName{Solace::mv(canonicalAppName)}
		, _version{version}
    {
    }

	VersionPrinter(Solace::StringView, Solace::Version const&&) = delete;

	Solace::Result<void, Solace::Error> operator() (std::ostream& dest) const;

private:
    Solace::StringView const    _canonicalAppName;
    Solace::Version const&      _version;
};


/**
 * A helper class to print application help info into an output stream.
 * This helper follows GNU '--help' effect description.
 *
 * The handler is intended to respond to '--help' option to print usage info to standard output and then exit.
 * Following options will be ignored after this handler has been invoked.
 */
class HelpFormatter {
public:

	constexpr HelpFormatter(char optionsPrefix = Parser::DefaultPrefix) noexcept
		: _optionsPrefix{optionsPrefix}
    {}

	Solace::Result<void, Solace::Error>
	operator() (std::ostream& output, Solace::StringView name, Parser::Command const& command) const;

private:

    const char _optionsPrefix;
};


}  // End of namespace clime
#endif  // CLIME_UTILS_HPP
