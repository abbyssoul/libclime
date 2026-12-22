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
 * libclime Unit Test Suit
 * @file: test/extras/test_multivalueParser.cpp
 * @author: abbyssoul
*******************************************************************************/
#include <clime/extras/multivalueParser.hpp>

#include <solace/output_utils.hpp>

#include <gtest/gtest.h>


using namespace Solace;
using namespace clime;


TEST(TestMultivalueParser, emptyParserHasNoValues) {
	auto parser = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};
	EXPECT_FALSE(parser.hasValues());
}

TEST(TestMultivalueParser, parseValidValueList) {
	AtomValue expectedProtocols[] = { kProtocolTCP, kProtocolUnix, kProtocolTCP };

	auto parser = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};
	auto result = parser.parseValueList("tcp:localhost:1,unix:localhost:2,tcp:localhost:3");
	EXPECT_TRUE(result.isOk());

	auto& values = *result;
	EXPECT_EQ(3U, values.size());

	for (Parser::Context::size_type i = 0; i < 3; ++i) {
		EXPECT_EQ(expectedProtocols[i], values[i].protocol);
	}
}


TEST(TestMultivalueParser, parseValueListWithInvalidValue) {
	auto parser = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};
	auto result = parser.parseValueList("tcp:localhost:1,ipCrazyAtom:knowhere,tcp:localhost:3");
	EXPECT_TRUE(result.isError());
}


TEST(TestMultivalueParser, parseEmptyListIsOk) {
	auto parser = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};
	auto result = parser.parseValueList("");
	EXPECT_TRUE(result.isOk());
	EXPECT_EQ(0U, result.unwrap().size());
}


TEST(TestMultivalueParser, parseList) {
	auto parser = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};

	AtomValue expectedProtocols[] = { kProtocolTCP, kProtocolUDP, kProtocolUnix, kProtocolTCP };
	const char* argv[] = { "tcp:localhost:1,udp:10.0.0.3:123", "unix:localhost:2", "tcp:localhost:3"};

	auto cliParser = Parser{"test_app"};
	auto context = Parser::Context{ arrayView(argv), 0, "option", cliParser };

	for (Parser::Context::size_type i = 0; i < context.argv.size(); ++i) {
		context.offset = i;

		auto maybeError = parser(argv[i], context);
		ASSERT_TRUE(maybeError.isNone());
	}

	EXPECT_TRUE(parser.hasValues());
	EXPECT_EQ(4U, parser.values.size());

	for (Parser::Context::size_type i = 0; i < 4; ++i) {
		EXPECT_EQ(expectedProtocols[i], parser.values[i].protocol);
	}
}

TEST(TestMultivalueParser, parseRepeatedOption) {
	auto parser = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};

	AtomValue expectedProtocols[] = { kProtocolTCP, kProtocolUDP, kProtocolUnix, kProtocolTCP };
	const char* argv[] = {"test",
		"-H", "tcp:localhost:1,udp:10.0.0.3:123",
		"-o",
		"-H", "unix:localhost:2",
		"--host", "tcp:localhost:3"
	};

	bool phonyOption;
	auto cliParse = Parser("test_app")
			.options({
				{{"o"}, "phony option", &phonyOption},
				{{"H", "host"}, "repeatable option", clime::Parser::ArgumentValue::Required, std::ref(parser)}
			})
			.parse(arrayView(argv));

	if (!cliParse) {
		FAIL() << cliParse.getError();
	}
	ASSERT_TRUE(cliParse.isOk());

	EXPECT_TRUE(parser.hasValues());

	ASSERT_EQ(4U, parser.values.size());
	for (Parser::Context::size_type i = 0; i < 4; ++i) {
		EXPECT_EQ(expectedProtocols[i], parser.values[i].protocol);
	}
}


TEST(TestMultivalueParser, allocatingCollectorRollsBackMalformedListAndRejectsAbsentValue) {
	auto collector = extras::MultivalueParser<DialString, decltype(&tryParseDialString)>{&tryParseDialString};
	Parser::Option const options[] = {{{"H"}, "Hosts", Parser::ArgumentValue::Optional, std::ref(collector)}};
	auto				 parser	   = Parser{"app"};
	parser.options(options);
	char const* argv[] = {"app", "-H=tcp:localhost:1", "-H=unix:localhost:2,ipCrazyAtom:knowhere"};
	EXPECT_TRUE(parser.parse(arrayView(argv)).isError());
	char const* absent[] = {"app", "-H"};
	EXPECT_TRUE(parser.parse(arrayView(absent)).isError());
	ASSERT_EQ(1U, collector.values.size());
	EXPECT_EQ(kProtocolTCP, collector.values.front().protocol);
}
