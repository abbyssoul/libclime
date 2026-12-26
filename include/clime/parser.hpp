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
 * libclime: Command line arguments parser
 *	@file		clime/parser.hpp
 *	@brief		Commandline arguments Parser
 ******************************************************************************/
#pragma once
#ifndef CLIME_PARSER_HPP
#define CLIME_PARSER_HPP

#include "clime/callback.hpp"

#include <solace/arrayView.hpp>
#include <solace/error.hpp>
#include <solace/optional.hpp>
#include <solace/result.hpp>
#include <solace/stringView.hpp>
#include <solace/utils.hpp>  // mv, fwd
#include <solace/version.hpp>

#include <array>
#include <concepts>
#include <initializer_list>
#include <iosfwd>
#include <ranges>
#include <type_traits>


namespace clime {

using Error = Solace::Error;

/**
 * Command line parser that never allocates memory.
 *
 * The parser converts command line arguments into values that the caller provides storage for: each option and
 * argument names a typed destination (`int32*`, `StringView*`, ...) or a callback. Parsing writes into those
 * destinations and allocates nothing. Values are views into `argv`, which outlives the program's use of them.
 * A callback may allocate, for example to collect values into a container: that allocation is under the caller's
 * control, not the parser's.
 *
 * Neither does configuring a parser allocate. The parser borrows the caller's arrays of options, arguments and
 * commands, so they must outlive the parser. A braced list is accepted only while building a temporary parser
 * in one expression, as in the example below: the list lives until the end of that expression.
 * Commands always take named arrays, because commands are often kept in arrays that outlive any expression.
 *
 * @example
 * \code{.cpp}
int main(int argc, char const* argv[]) {
	auto settings = Settings{};

	Parser::Option const doOptions[] = {
		{{"f", "force"}, "Do it anyway", &settings.force},
	};
	Parser::Argument const doArguments[] = {
		{"target", "What to do it to", &settings.target},
	};
	Parser::CommandEntry const commands[] = {
		{"do", {"Do something", doArguments, doSomething, doOptions}},
		Parser::printVersionCmd("my_app", AppVersion),
	};

	auto const maybeAction = Parser("My application")
			.options({
				Parser::printHelp(),
				Parser::printVersion("my_app", AppVersion),
				{{"s", "size"}, "Buffer size", &settings.bufferSize},
			})
			.commands(commands)
			.parse(argc, argv);

	if (!maybeAction) {
		...  // Report the error, or exit quietly after --help
	}

	return (*maybeAction)().isOk() ? EXIT_SUCCESS : EXIT_FAILURE;
}
 * \endcode
 */
class Parser {
public:
	struct CommandEntry;

	/**
	 * Parser context.
	 * This object represents the current state of parsing.
	 * It is designed to be used by a callback function to get access to the parameters and parser object itself.
	 */
	struct Context {
		using ArgVector = Solace::ArrayView<char const*>;
		using size_type = ArgVector::size_type;

		/// Individual command line arguments the parse method has been given.
		ArgVector const argv;

		/// Current parser offset into argv.
		size_type offset;

		/// Name of the option / argument being parsed.
		Solace::StringView const name;

		/// Reference to the instance of the parser that invokes the callback.
		Parser const& parser;

		/// True for parseDetailed(), which reports the original conversion error.
		bool const detailed;

		constexpr Context(ArgVector args, size_type inOffset, Solace::StringView inName, Parser const& self,
						  bool reportDetails = false) noexcept
			: argv{args}
			, offset{inOffset}
			, name{inName}
			, parser{self}
			, detailed{reportDetails} {}

		constexpr Context withOffsetAndName(size_type newOffset, Solace::StringView newName) const noexcept {
			return {argv, newOffset, newName, parser, detailed};
		}
	};

	/**
	 * Argument processing policy for custom callbacks
	 */
	enum class ArgumentValue {
		Optional,		//!< Argument is optional. It is not an error to have option with or without an argument.
		Required,		//!< Argument is required. It is an error if the option is given without an value.
		NotRequired		//!< Argument is not expected. It is an error to give an option with an argument value.
	};

	/// Callback invoked when an option is given. Returning an error stops parsing.
	using OptionCallback = Callback<Solace::Optional<Error> (Solace::Optional<Solace::StringView> const&,
															 Context const&)>;

	/// Callback invoked for a positional argument. Returning an error stops parsing.
	using ArgumentCallback = Callback<Solace::Optional<Error> (Solace::StringView, Context const&)>;


	/**
	 * An optional argument / flag object used by command line parser.
	 * An option is a small value: it is copied, not shared, and owns nothing.
	 */
	struct Option {
		/// The largest number of names, such as "v" and "verbose", an option can have.
		static constexpr Solace::uint32 MaxNames = 4;

		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::StringView* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::int8* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::uint8* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::int16* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::uint16* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::int32* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::uint32* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::int64* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::uint64* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::float32* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, Solace::float64* dest);
		Option(std::initializer_list<Solace::StringLiteral> names, Solace::StringLiteral desc, bool* dest);

		/**
		 * Common constructor.
		 * @param names Names of the option, at most MaxNames. Single-letter names are given as -x, others as --name.
		 * @param description Human readable description, used by help.
		 * @param expectsArgument Whether the option takes a value.
		 * @param callback Callable invoked with the value of the option, see Callback for the requirements.
		 */
		Option(std::initializer_list<Solace::StringLiteral> names,
			   Solace::StringLiteral description,
			   ArgumentValue expectsArgument,
			   OptionCallback callback);

		bool isMatch(Solace::StringView argName) const noexcept;

		Solace::Optional<Error>
		match(Solace::Optional<Solace::StringView> const& value, Context const& c) const;

		Solace::ArrayView<Solace::StringView const> names() const noexcept {
			return Solace::arrayView(_names.data(), _nNames);
		}

		Solace::StringView description() const noexcept { return _description; }

		ArgumentValue argumentExpectations() const noexcept { return _expectsArgument; }

	private:
		/// Names of the option, such as "v" and "verbose".
		std::array<Solace::StringView, MaxNames> _names{};
		Solace::uint32							 _nNames{0};

		/// Human-readable description of the option.
		Solace::StringView		_description;

		/// Whether this option expects a value.
		ArgumentValue			_expectsArgument;

		/// A callback to be called when this option is encountered in the input cmd line.
		OptionCallback			_callback;
	};


	/**
	 * Mandatory argument
	 * This class represent a mandatory argument to be expected by a parser.
	 * It is a parsing error if no mandatory arguments is provided.
	 * An argument named "*" takes all the remaining arguments, one call at a time.
	 */
	struct Argument {
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::StringView* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::int8* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::uint8* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::int16* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::uint16* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::int32* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::uint32* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::int64* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::uint64* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::float32* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, Solace::float64* dest);
		Argument(Solace::StringLiteral name, Solace::StringLiteral description, bool* dest);

		Argument(Solace::StringLiteral name, Solace::StringLiteral description, ArgumentCallback callback) noexcept
			: _name{name}
			, _description{description}
			, _callback{callback}
		{}

		Solace::StringView name() const noexcept { return _name; }

		Solace::StringView description() const noexcept { return _description; }

		bool isTrailing() const noexcept;

		Solace::Optional<Error>
		match(Solace::StringView value, Context const& c) const;

	private:
		Solace::StringView		_name;
		Solace::StringView		_description;
		ArgumentCallback		_callback;
	};


	/**
	 * A command, such as `git commit`: its own options, arguments, sub-commands and the action it selects.
	 * A command borrows its arrays of options, arguments and sub-commands: pass named arrays that outlive it.
	 * Temporary lists are rejected at compile time, because they would be destroyed while the command is in use.
	 */
	class Command {
	public:
		/// The action a successful parse selects. Invoke it to run the command.
		using Action = Callback<Solace::Result<void, Error>()>;

		Command(Solace::StringView description, Action action) noexcept
			: _description{description}
			, _action{action}
		{}

		template <std::size_t N>
		Command(Solace::StringView description, Action action, Option const (&options)[N]) noexcept
			: _description{description}
			, _action{action}
			, _options{options}
		{}

		template <std::size_t N>
		Command(Solace::StringView description, Argument const (&arguments)[N], Action action) noexcept
			: _description{description}
			, _action{action}
			, _arguments{arguments}
		{}

		template <std::size_t N, std::size_t M>
		Command(Solace::StringView description,
				Argument const (&arguments)[N],
				Action action,
				Option const (&options)[M]) noexcept
			: _description{description}
			, _action{action}
			, _options{options}
			, _arguments{arguments}
		{}

		// A temporary list would be destroyed at the end of the expression that creates the command: name the array.
		template <std::size_t N>
		Command(Solace::StringView, Action, Option const (&&)[N]) = delete;
		template <std::size_t N>
		Command(Solace::StringView, Argument const (&&)[N], Action) = delete;
		template <std::size_t N, std::size_t M>
		Command(Solace::StringView, Argument const (&&)[N], Action, Option const (&)[M]) = delete;
		template <std::size_t N, std::size_t M>
		Command(Solace::StringView, Argument const (&)[N], Action, Option const (&&)[M]) = delete;

		Solace::StringView description() const noexcept { return _description; }
		Command& description(Solace::StringView value) noexcept {
			_description = value;

			return *this;
		}

		Action const& action() const noexcept { return _action; }
		Command& action(Action value) noexcept {
			_action = value;

			return *this;
		}

		Solace::ArrayView<Option const> options() const noexcept { return _options; }
		Command& options(Solace::ArrayView<Option const> value) noexcept {
			_options = value;

			return *this;
		}

		Solace::ArrayView<Argument const> arguments() const noexcept { return _arguments; }
		Command& arguments(Solace::ArrayView<Argument const> value) noexcept {
			_arguments = value;

			return *this;
		}

		Solace::ArrayView<CommandEntry const> commands() const noexcept { return _commands; }
		Command& commands(Solace::ArrayView<CommandEntry const> value) noexcept {
			_commands = value;

			return *this;
		}

		/// Find a sub-command by its name. Entries are small values, so the entry is returned by copy.
		Solace::Optional<CommandEntry> findCommand(Solace::StringView name) const noexcept;

	private:
		/// Human readable description of the command.
		Solace::StringView						_description;

		/// Action to execute when the command is selected.
		Action									_action;

		/// Options / flags that the command accepts.
		Solace::ArrayView<Option const>			_options;

		/// Positional arguments of the command.
		Solace::ArrayView<Argument const>		_arguments;

		/// Sub-commands
		Solace::ArrayView<CommandEntry const>	_commands;
	};

	/// A command and the name that selects it.
	struct CommandEntry {
		Solace::StringView	name;
		Command				command;
	};

	/// The action is copied. Its referenced objects must remain alive through invocation.
	using ParseResult = Command::Action;

	/// A failing token and the original error, including conversion errors from libtextparse.
	/// Index is zero-based in argv, or argv.size() for missing input. Name may borrow from argv.
	struct Diagnostic {
		Context::size_type index;
		Solace::StringView name;
		Error			   cause;
	};

	//!< Default prefix for flags and options
	static constexpr char DefaultPrefix = '-';

	//!< Default value separator
	static constexpr char DefaultValueSeparator = '=';

	/**
	 * An option to print the application version.
	 * @param appName Application name. Keep the backing bytes and version alive through invocation.
	 * @param appVersion Application version to be printed. Must outlive the option.
	 * @return A parser option that when given by a user will result in a printing of the version info.
	 */
	static Option printVersion(Solace::StringView appName, Solace::Version const& appVersion);
	static Option printVersion(Solace::StringView, Solace::Version const&&) = delete;

	/**
	 * A command to print the application version.
	 * @param appName Application name. Keep the backing bytes and version alive through invocation.
	 * @param appVersion Application version to be printed. Must outlive the command.
	 * @return A command that prints the version info.
	 */
	static CommandEntry printVersionCmd(Solace::StringView appName, Solace::Version const& appVersion);
	static CommandEntry printVersionCmd(Solace::StringView, Solace::Version const&&) = delete;

	/**
	 * An option to print help summary.
	 * @return A parser option that when given by a user will result in a printing of short options summary.
	 */
	static Option printHelp();

	/// Print the named parser's help when invoked. The name, parser, tables and stream must outlive the action.
	static CommandEntry printHelpCmd(Solace::StringView name, Parser const& parser, std::ostream& output);
	static CommandEntry printHelpCmd(Solace::StringView, Parser const&&, std::ostream&) = delete;

public:

	/**
	 * Construct a command line parser.
	 * The parser can neither be copied nor moved: it borrows arrays that are valid only where it was built.
	 * @param appDescription Human readable application description to be used by 'help'-type commands.
	 */
	explicit Parser(Solace::StringView appDescription) noexcept;

	Parser(Parser const& rhs) = delete;
	Parser& operator= (Parser const& rhs) = delete;

	/// Get prefix used to identify flags and options.
	char optionPrefix() const noexcept { return _prefix; }

	/// Set prefix used to identify flags and options.
	Parser& optionPrefix(char prefixChar) & noexcept {
		_prefix = prefixChar;

		return *this;
	}
	Parser&& optionPrefix(char prefixChar) && noexcept { return Solace::mv(optionPrefix(prefixChar)); }

	/// Get the character that separates an option name from its value, as in --name=value.
	char valueSeparator() const noexcept { return _valueSeparator; }

	/// Set the character that separates an option name from its value, as in --name=value.
	Parser& valueSeparator(char value) & noexcept {
		_valueSeparator = value;

		return *this;
	}
	Parser&& valueSeparator(char value) && noexcept { return Solace::mv(valueSeparator(value)); }

	/// Get human readable description of the application, displayed by help and version commands.
	Solace::StringView description() const noexcept { return _defaultAction.description(); }

	/// Set human-readable application description, to be displayed by 'help' and 'version' commands.
	Parser& description(Solace::StringView desc) & noexcept {
		_defaultAction.description(desc);

		return *this;
	}
	Parser&& description(Solace::StringView desc) && noexcept { return Solace::mv(description(desc)); }

	/// Options the application accepts before any command.
	Solace::ArrayView<Option const> options() const noexcept { return _defaultAction.options(); }

	Parser& options(Solace::ArrayView<Option const> value) & noexcept {
		_defaultAction.options(value);

		return *this;
	}
	Parser&& options(Solace::ArrayView<Option const> value) && noexcept { return Solace::mv(options(value)); }
	template <std::size_t N>
	Parser& options(Option const (&value)[N]) & noexcept { return options(Solace::ArrayView<Option const>{value}); }
	template <std::size_t N>
	Parser&& options(Option const (&value)[N]) && noexcept { return Solace::mv(options(value)); }
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, Option> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<Option const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser& options(R const& value) & noexcept {
		return options(Solace::arrayView(std::ranges::data(value), std::ranges::size(value)));
	}
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, Option> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<Option const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser& options(R const&&) & = delete;
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, Option> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<Option const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser&& options(R const& value) && noexcept {
		return Solace::mv(options(Solace::arrayView(std::ranges::data(value), std::ranges::size(value))));
	}
	/// A braced list is only valid till the end of the expression: use it to build a temporary parser.
	Parser&& options(std::initializer_list<Option> value) && noexcept {
		return Solace::mv(options(Solace::arrayView(value.begin(), value.end())));
	}
	Parser& options(std::initializer_list<Option> value) & = delete;

	/// Positional arguments of the application.
	Solace::ArrayView<Argument const> arguments() const noexcept { return _defaultAction.arguments(); }

	Parser& arguments(Solace::ArrayView<Argument const> value) & noexcept {
		_defaultAction.arguments(value);

		return *this;
	}
	Parser&& arguments(Solace::ArrayView<Argument const> value) && noexcept { return Solace::mv(arguments(value)); }
	template <std::size_t N>
	Parser& arguments(Argument const (&value)[N]) & noexcept {
		return arguments(Solace::ArrayView<Argument const>{value});
	}
	template <std::size_t N>
	Parser&& arguments(Argument const (&value)[N]) && noexcept { return Solace::mv(arguments(value)); }
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, Argument> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<Argument const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser& arguments(R const& value) & noexcept {
		return arguments(Solace::arrayView(std::ranges::data(value), std::ranges::size(value)));
	}
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, Argument> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<Argument const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser& arguments(R const&&) & = delete;
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, Argument> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<Argument const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser&& arguments(R const& value) && noexcept {
		return Solace::mv(arguments(Solace::arrayView(std::ranges::data(value), std::ranges::size(value))));
	}
	/// A braced list is only valid till the end of the expression: use it to build a temporary parser.
	Parser&& arguments(std::initializer_list<Argument> value) && noexcept {
		return Solace::mv(arguments(Solace::arrayView(value.begin(), value.end())));
	}
	Parser& arguments(std::initializer_list<Argument> value) & = delete;

	/// Commands of the application.
	Solace::ArrayView<CommandEntry const> commands() const noexcept { return _defaultAction.commands(); }

	Parser& commands(Solace::ArrayView<CommandEntry const> value) & noexcept {
		_defaultAction.commands(value);

		return *this;
	}
	Parser&& commands(Solace::ArrayView<CommandEntry const> value) && noexcept { return Solace::mv(commands(value)); }
	template <std::size_t N>
	Parser& commands(CommandEntry const (&value)[N]) & noexcept {
		return commands(Solace::ArrayView<CommandEntry const>{value});
	}
	template <std::size_t N>
	Parser&& commands(CommandEntry const (&value)[N]) && noexcept { return Solace::mv(commands(value)); }
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, CommandEntry> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<CommandEntry const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser& commands(R const& value) & noexcept {
		return commands(Solace::arrayView(std::ranges::data(value), std::ranges::size(value)));
	}
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, CommandEntry> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<CommandEntry const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser& commands(R const&&) & = delete;
	template <std::ranges::contiguous_range R>
		requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<R>>, CommandEntry> &&
				 (!std::same_as<std::remove_cvref_t<R>, Solace::ArrayView<CommandEntry const>>) &&
				 (!std::is_array_v<std::remove_reference_t<R>>)
	Parser&& commands(R const& value) && noexcept {
		return Solace::mv(commands(Solace::arrayView(std::ranges::data(value), std::ranges::size(value))));
	}
	/// A braced list is only valid till the end of the expression: use it to build a temporary parser.
	Parser&& commands(std::initializer_list<CommandEntry> value) && noexcept {
		return Solace::mv(commands(Solace::arrayView(value.begin(), value.end())));
	}
	Parser& commands(std::initializer_list<CommandEntry> value) & = delete;

	/// The command that applies when no sub-command is given: the application itself.
	Command const& defaultAction() const noexcept { return _defaultAction; }

	/// Set the action to run when no sub-command is given.
	Parser& defaultAction(Command::Action action) & noexcept {
		_defaultAction.action(action);

		return *this;
	}
	Parser&& defaultAction(Command::Action action) && noexcept { return Solace::mv(defaultAction(action)); }

	/**
	 * Parse command line arguments, writing values to the destinations of the options and arguments.
	 * Parsing allocates no memory. Earlier writes survive a later error. Keep argv storage alive for
	 * any borrowed views. An alias matching multiple options is rejected before invoking either callback.
	 * @param argc Number of command line arguments including name of the program at argv[0]
	 * @param argv An array of string that represent command line argument tokens.
	 * @return The action of the selected command, or an error. `--help` and `--version` return an error with
	 * the ParserError::NoError code, after printing.
	 */
	Solace::Result<ParseResult, Error>
	parse(int argc, char const* argv[]) const;

	/**
	 * Parse command line arguments, writing values to the destinations of the options and arguments.
	 * @param args Command line argument tokens, starting with the name of the program.
	 * @return The action of the selected command, or an error.
	 */
	Solace::Result<ParseResult, Error>
	parse(Solace::ArrayView<char const*> args) const;

	/// Like parse(), with the token index, name and original cause on failure.
	Solace::Result<ParseResult, Diagnostic> parseDetailed(Context::ArgVector args) const;
	Solace::Result<ParseResult, Diagnostic> parseDetailed(int argc, char const* argv[]) const;

private:

	/// Option prefix, like '-'
	char			_prefix;

	/// Value separator, key=value
	char			_valueSeparator;

	/// Default action to be produced when no other commands specified.
	Command			_defaultAction;
};

}  // End of namespace clime
#endif  // CLIME_PARSER_HPP
