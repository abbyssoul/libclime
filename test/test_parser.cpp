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
 * libclime Unit Test Suit
 * @file: test/test_parser.cpp
 * @author: abbyssoul
*******************************************************************************/
#include <clime/parser.hpp>	 // Class being tested
#include <clime/utils.hpp>
#include <textparse/parse.hpp>

#include <solace/posixErrorDomain.hpp>
#include <solace/output_utils.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>  // std::ref
#include <sstream>
#include <type_traits>
#include <utility>


using namespace Solace;
using namespace clime;



struct MockCommand {
	Result<void, Error> operator() () noexcept{
		wasCalled = true;
		nCalls += 1;
		return Ok();
	}

	uint32	nCalls{0};
	bool	wasCalled{false};
};




class TestCommandlineParser: public ::testing::Test {

public:

    template<typename T>
    void testIntParsing(const char* strArg, T expectedValue, bool expectedToPass = true) {
        T parsedValue { 0 };

        const char* argv[] = {"prog", "-x", strArg, nullptr};
		auto const result = Parser{"something-awesome"}
				.options({
				{{"x", "xxx"}, "Something", &parsedValue}
			})
                .parse(countArgc(argv), argv);

        EXPECT_EQ(static_cast<T>(expectedValue), parsedValue);
        EXPECT_EQ(expectedToPass, result ? true : false);
    }

    template<typename T>
    void testIntOverflow(const char* strArg) {
        testIntParsing<T>(strArg, 0, false);
    }

    static int countArgc(const char* argv[]) {
        int count = 0;
        while (argv[count] != nullptr)
            ++count;

        return count;
    }
};


TEST_F(TestCommandlineParser, parseNullString) {
	EXPECT_TRUE(Parser("something-awesome")
                    .parse(0, nullptr)
                    .isOk());
}

TEST_F(TestCommandlineParser, parseEmptyString) {
    const char* argv[] = {""};

	EXPECT_TRUE(Parser("something-awesome")
                    .parse(0, argv)
                    .isOk());

	EXPECT_TRUE(Parser("something-awesome")
                    .parse(1, argv)
                    .isOk());
}

TEST_F(TestCommandlineParser, parseOneArgumentString) {
    const char* argv[] = {"blarg!"};

	EXPECT_TRUE(Parser("something-awesome")
                    .parse(1, argv)
                    .isOk());
}

TEST_F(TestCommandlineParser, parseNegativeNumberOfArgument) {
    const char* argv[] = {"blarg!"};

	EXPECT_TRUE(Parser("something-awesome")
                    .parse(-31, argv)
                    .isError());
}

TEST_F(TestCommandlineParser, parseInt8) {
    testIntParsing<int8>("120", 120);
}

TEST_F(TestCommandlineParser, parseInt8_Overflow) {
    testIntOverflow<int8>("32042");
}

TEST_F(TestCommandlineParser, parseUInt8) {
    testIntParsing<uint8>("240", 240);
}

TEST_F(TestCommandlineParser, parseUInt8_Overflow) {
    testIntOverflow<uint8>("429883");
}

TEST_F(TestCommandlineParser, parseUInt8_NegativeArgument) {
    testIntParsing<uint8>("-32", 0, false);
}

TEST_F(TestCommandlineParser, parseUInt8_NegativeOverflow) {
    testIntParsing<uint8>("-739834887", 0, false);
}

TEST_F(TestCommandlineParser, parseInt16) {
    testIntParsing<int16>("321", 321);
}

TEST_F(TestCommandlineParser, parseInt16_Overflow) {
    testIntOverflow<int16>("68535");
}

TEST_F(TestCommandlineParser, parseUInt16) {
    testIntParsing<uint16>("9883", 9883);
}

TEST_F(TestCommandlineParser, parseUInt16_Overflow) {
    testIntOverflow<uint16>("429883");
}

TEST_F(TestCommandlineParser, parseUInt16_NegativeArgument) {
    testIntParsing<uint16>("-73", 0, false);
}

TEST_F(TestCommandlineParser, parseUInt16_NegativeOverflow) {
    testIntParsing<uint16>("-739834887", 0, false);
}

TEST_F(TestCommandlineParser, parseInt32) {
    testIntParsing<int32>("717321", 717321);
}

TEST_F(TestCommandlineParser, parseInt32_Overflow) {
    testIntOverflow<int32>("9898847598475");
}

TEST_F(TestCommandlineParser, parseUInt32) {
    testIntParsing<uint32>("19587446", 19587446);
}

TEST_F(TestCommandlineParser, parseUInt32_Overflow) {
    testIntOverflow<uint32>("4298833432");
}

TEST_F(TestCommandlineParser, parseUInt32_NegativeArgument) {
    testIntParsing<uint32>("-19587446", 0, false);
}

TEST_F(TestCommandlineParser, parseUInt32_NegativeOverflow) {
    testIntParsing<uint32>("-9898847598475", 0, false);
}

TEST_F(TestCommandlineParser, parseInt64) {
    testIntParsing<int64>("717321", 717321);
}

TEST_F(TestCommandlineParser, parseInt64_Overflow) {
    testIntOverflow<int64>("9898847598475978947899839987438957");
    testIntOverflow<int64>("922337203685477580742111");
}

TEST_F(TestCommandlineParser, parseUInt64) {
    testIntParsing<uint64>("19587446", 19587446);
}

TEST_F(TestCommandlineParser, parseUInt64_Overflow) {
    testIntOverflow<uint64>("9898847598475978947899839987438957");
    testIntOverflow<uint64>("92233720368547758072");
}

TEST_F(TestCommandlineParser, parseUInt64_NegativeArgument) {
    testIntParsing<uint64>("-19587446", 0, false);
}

TEST_F(TestCommandlineParser, parseUInt64_NegativeOverflow) {
    testIntParsing<uint64>("-922337203685477580712", 0, false);
}

TEST_F(TestCommandlineParser, testBoolWithNoArgument) {
    bool parsedSuccessully = false;

    bool xValue = false;
    int vValue = 0;

    const char* argv[] = {"prog", "--xxx", "-V", "321", nullptr};
	Parser::Option options[] = {
		{{"x", "xxx"}, "Something", &xValue},
		{{"V", "vvv"}, "Something else", &vValue}
	};

	Parser{"something-awesome"}
		.options(options)
		.parse(countArgc(argv), argv)
	.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
	.orElse([&parsedSuccessully](Error&& e) {
		parsedSuccessully = false;

		FAIL() << e;
	});

	EXPECT_TRUE(parsedSuccessully);
    EXPECT_EQ(true, xValue);
    EXPECT_EQ(321, vValue);
}

TEST_F(TestCommandlineParser, testUnrecognizedArgument) {
    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "--xxx", "756", "--unknown", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
			.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
            .parse(countArgc(argv), argv)
            .then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
            .orElse([&parsedSuccessully](Error&&){parsedSuccessully = false;});


    EXPECT_TRUE(!parsedSuccessully);
    EXPECT_EQ(756, xValue);
}

TEST_F(TestCommandlineParser, testOptionalValueAndUnrecognizedArgument) {
    bool parsedSuccessully = false;
    bool xValue = false;

    const char* argv[] = {"prog", "-v", "--unknown", "blah!", nullptr};
	const char* appDesc = "something-awesome";
	Parser(appDesc)
			.options({
				{{"v", "vvv"}, "Something", &xValue}
			})
            .parse(countArgc(argv), argv)
            .then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
            .orElse([&parsedSuccessully](Error&&) {parsedSuccessully = false;});


    EXPECT_TRUE(!parsedSuccessully);
    EXPECT_EQ(true, xValue);
}

TEST_F(TestCommandlineParser, testNoShortValue) {
    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "-x", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&&) {parsedSuccessully = false;});


    EXPECT_TRUE(!parsedSuccessully);
    EXPECT_EQ(0, xValue);
}

TEST_F(TestCommandlineParser, testNoLongValue) {

    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "--xxx", nullptr};
	const char* appDesc = "something-awesome";
	Parser(appDesc)
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&&){parsedSuccessully = false;});


    EXPECT_TRUE(!parsedSuccessully);
    EXPECT_EQ(0, xValue);
}

TEST_F(TestCommandlineParser, testInvalidValueType) {

    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "--xxx", "BHAL!", nullptr};
	const char* appDesc = "something-awesome";
	Parser(appDesc)
			.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
            .parse(countArgc(argv), argv)
            .then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
            .orElse([&parsedSuccessully](Error&&){parsedSuccessully = false;});


    EXPECT_TRUE(!parsedSuccessully);
    EXPECT_EQ(0, xValue);
}

TEST_F(TestCommandlineParser, testEmptyName) {
    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "", "-xy", "32", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&&){parsedSuccessully = false;});

    EXPECT_EQ(0, xValue);
    EXPECT_TRUE(!parsedSuccessully);
}

TEST_F(TestCommandlineParser, testSinglePrefix) {
    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "-", "32", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&&){parsedSuccessully = false;});


    EXPECT_EQ(0, xValue);
    EXPECT_TRUE(!parsedSuccessully);
}

TEST_F(TestCommandlineParser, testDoublePrefix) {
    bool parsedSuccessully = false;
    int xValue = 0;

    const char* argv[] = {"prog", "--", "BHAL!", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&&){parsedSuccessully = false;});

    EXPECT_EQ(0, xValue);
    EXPECT_TRUE(!parsedSuccessully);
}

TEST_F(TestCommandlineParser, testCustomHandlerLong) {
    bool parsedSuccessully = false;
    bool customCalled = false;
    int xValue = 0;
    StringView zValue;
    const StringView zExpValue("somethin");

    const char* argv[] = {"prog", "--xxx", "756", "--zva", "somethin", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue},
				{{"z", "zva"}, "Custom arg", Parser::ArgumentValue::Required,
						   [&customCalled, &zValue](const Optional<StringView>& value, const Parser::Context&) {
							   customCalled = true;
							   zValue = value.get();
							   return none;
						   }}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&&) { parsedSuccessully = false; });


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_TRUE(customCalled);
    EXPECT_EQ(756, xValue);
    EXPECT_EQ(zExpValue, zValue);
}

TEST_F(TestCommandlineParser, testCustomHandlerShort) {
    bool parsedSuccessully = false;
    bool customCalled = false;
    int xValue = 0;
    StringView zValue;
    const StringView zExpValue("somethin2");

    const char* argv[] = {"prog", "--xxx", "756", "-z", "somethin2", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue},
				{{"z", "zve"}, "Custom arg", Parser::ArgumentValue::Required,
                    [&customCalled, &zValue](const Optional<StringView>& value, const Parser::Context&) {
                        customCalled = true;
                        zValue = value.get();

                        return none;
					}
				}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error){parsedSuccessully = false;});


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_TRUE(customCalled);
    EXPECT_EQ(756, xValue);
    EXPECT_EQ(zExpValue, zValue);
}

TEST_F(TestCommandlineParser, testCustomNoValue) {
    bool customCalled = false;
    int xValue = 0;
    StringView zValue;

    const char* argv[] = {"prog", "--xxx", "756", "-z", nullptr};
	const char* appDesc = "something-awesome";
	auto const result = Parser{appDesc}
			.options({
				{{"x", "xxx"}, "Something", &xValue},
				{{"z", "zve"}, "Custom arg", Parser::ArgumentValue::Required,
							   [&customCalled, &zValue](const Optional<StringView>& value, const Parser::Context&) {
								   customCalled = true;
								   zValue = value.get();

								   return none;
							   }}
			})
			.parse(countArgc(argv), argv);


    EXPECT_TRUE(!result);
    EXPECT_TRUE(!customCalled);
    EXPECT_EQ(756, xValue);
}

TEST_F(TestCommandlineParser, testCustomNoValueExpected) {
    bool parsedSuccessully = false;
    bool customCalled = false;
    int xValue = 0;

    const char* argv[] = {"prog", "--xxx", "756", "-z", nullptr};
	const char* appDesc = "something-awesome";
	Parser{appDesc}
		.options({
				{{"x", "xxx"}, "Something", &xValue},
				{{"z", "zve"}, "Custom arg", Parser::ArgumentValue::NotRequired,
			 [&customCalled](const Optional<StringView>&, const Parser::Context&) {
				customCalled = true;

				return none;
			} }
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error) { parsedSuccessully = false; });


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_TRUE(customCalled);
    EXPECT_EQ(756, xValue);
}

TEST_F(TestCommandlineParser, testCustomNoValueExpectedButGiven) {
    bool parsedSuccessully = false;
    bool customCalled = false;
    int xValue = 0;
    bool zVal;
    StringView argStr;

    const char* argv[] = {"prog", "--xxx", "756", "--zve", "Val", nullptr};
	Parser{"something-awesome"}
		.options({
				{{"x", "xxx"}, "Something", &xValue},
				{{"z", "zve"}, "Custom arg", Parser::ArgumentValue::NotRequired,
						   [&customCalled, &zVal](const Optional<StringView>& val, const Parser::Context&) {
							   customCalled = true;
							   zVal = val.isSome();

							   return none;
						   } }
			})
		.arguments({{"arg", "arg sink", &argStr}})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error) { parsedSuccessully = false; });


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_TRUE(customCalled);
    EXPECT_EQ(756, xValue);
    EXPECT_EQ(false, zVal);
    EXPECT_EQ(StringView("Val"), argStr);
}

TEST_F(TestCommandlineParser, testInlineValues) {
    bool parsedSuccessully = false;

    bool xValue = false;
    int vValue = 0;
    StringView sValue;

    const char* argv[] = {"prog", "--bool=1", "-V=321", "--string=blah!", nullptr};
	Parser{"something-awesome"}
		.options({
				{{"b", "bool"}, "BooleanValue", &xValue},
				{{"V", "vvv"}, "IntValue", &vValue},
				{{"s", "string"}, "String value", &sValue}
			})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&& e) {
				parsedSuccessully = false;
				FAIL() << e;
		});

    EXPECT_TRUE(parsedSuccessully);
    EXPECT_EQ(true, xValue);
    EXPECT_EQ(321, vValue);
    EXPECT_EQ(sValue, "blah!");
}

TEST_F(TestCommandlineParser, testInlineValuesTypeMismatch) {
    int vValue = 0;
    StringView sValue;

    const char* argv[] = {"prog", "--intValue=Hello", nullptr};
	auto const result = Parser{"something-awesome"}
			.options({
				{{"intValue"}, "Int Value", &vValue},
				{{"s", "string"}, "String value", &sValue}
			})
			.parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isError());
}

TEST_F(TestCommandlineParser, testRepeatingOptions_Int) {
    int vValue = 0;
    bool unusedValue;
    bool parsedSuccessully = false;

    const char* argv[] = {"prog",
                            "--intValue=32",
                            "-i", "17",
                            "-v",
                            "--intValue", "918",
                            nullptr};

	Parser{"something-awesome"}
			.options({
				{{"i", "intValue"}, "Int Value", &vValue},
				{{"v"}, "Useless value", &unusedValue}
			})
            .parse(countArgc(argv), argv)
            .then([&parsedSuccessully](Parser::ParseResult&&) {parsedSuccessully = true; })
            .orElse([&parsedSuccessully](Error&& e) {
                    parsedSuccessully = false;

                    FAIL() << e;
                });

    EXPECT_TRUE(parsedSuccessully);
    EXPECT_EQ(918, vValue);
}

TEST_F(TestCommandlineParser, testRepeatingOptionsCustomHandler) {
    int vValue = 0;
    bool unusedValue;
    bool parsedSuccessully = false;

    const char* argv[] = {"prog",
                            "--intValue=32",
                            "-i", "17",
                            "-v",
                            "--intValue", "918",
                            nullptr};

	Parser("something-awesome")
		.options({{{"i", "intValue"},
				   "Value",
				   Parser::ArgumentValue::Required,
				   [&vValue](const Optional<StringView>& value, const Parser::Context&) -> Optional<Error> {
					   auto res = textparse::parse<int>(value.get());
					   if (res) {
						   vValue += res.unwrap();
						   return none;
					   } else {
						   return Optional<Error>(res.moveError());
					   }
				   }},
				  {{"v"}, "Useless value", &unusedValue}})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error&& e) {
			parsedSuccessully = false;

			FAIL() << e;
		});

	EXPECT_TRUE(parsedSuccessully);
	EXPECT_EQ(918 + 32 + 17, vValue);
}

TEST_F(TestCommandlineParser, testRepeatingOptionsWithDifferentType) {
    int vValue = 0;
    bool unusedValue;

    const char* argv[] = {"prog",
                            "--intValue=32",
                            "-i", "Info",
                            "-v",
                            "--intValue", "918",
                            nullptr};

	auto const result = Parser{"something-awesome"}
			.options({
				{{"i", "intValue"}, "Int Value", &vValue},
				{{"v"}, "Useless value", &unusedValue}
			})
			.parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isError());
}

TEST_F(TestCommandlineParser, testMandatoryArgument) {
    bool parsedSuccessully = false;
    int xValue = 0;
    int mandatoryArg = 0;

    const char* argv[] = {"prog", "-x", "756", "98765", nullptr};
	Parser{"something-awesome"}
			.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
            .arguments({
                {"manarg", "Mandatory argument", &mandatoryArg}
            })
            .parse(countArgc(argv), argv)
            .then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
            .orElse([&parsedSuccessully](Error) { parsedSuccessully = false;});


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_EQ(756, xValue);
    EXPECT_EQ(98765, mandatoryArg);
}

TEST_F(TestCommandlineParser, testMandatoryArgumentOnly) {
    bool parsedSuccessully = false;
    StringView mandatoryArg;

    const char* argv[] = {"prog", "awesome-value", nullptr};
	Parser("something-awesome")
            .arguments({
                {"manarg", "Mandatory argument", &mandatoryArg}
            })
            .parse(countArgc(argv), argv)
            .then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
            .orElse([&parsedSuccessully](Error) { parsedSuccessully = false; });


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_EQ(StringView("awesome-value"), mandatoryArg);
}

TEST_F(TestCommandlineParser, testMandatoryArgumentWithoutGivenFlags) {
    bool parsedSuccessully = false;
    int xValue = 0;
    StringView mandatoryArg;

    const char* argv[] = {"prog", "awesome-value", nullptr};
	Parser{"something-awesome"}
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.arguments({
			{"manarg", "Mandatory argument", &mandatoryArg}
		})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error) { parsedSuccessully = false; });


    EXPECT_TRUE(parsedSuccessully);
    EXPECT_EQ(0, xValue);
    EXPECT_EQ(StringView("awesome-value"), mandatoryArg);
}

TEST_F(TestCommandlineParser, testMandatoryArgumentMissing) {
    bool parsedSuccessully = false;
    int xValue = 0;
    int mandatoryArg = 0;

    const char* argv[] = {"prog", "-x", "756", nullptr};
	Parser{"something-awesome"}
		.options({
				{{"x", "xxx"}, "Something", &xValue}
			})
		.arguments({
			{"manarg", "Mandatory argument", &mandatoryArg}
		})
		.parse(countArgc(argv), argv)
		.then([&parsedSuccessully](Parser::ParseResult&&) { parsedSuccessully = true; })
		.orElse([&parsedSuccessully](Error) { parsedSuccessully = false; });

    EXPECT_TRUE(!parsedSuccessully);
    EXPECT_EQ(0, mandatoryArg);
    EXPECT_EQ(756, xValue);
}

TEST_F(TestCommandlineParser, testMandatoryArgumentNotEnough) {
    StringView mandatoryArgStr;
    int mandatoryArgInt = 0;
    int mandatoryArgInt2 = 0;

    const char* argv[] = {"prog", "do", "321", nullptr};
	EXPECT_TRUE(Parser("something-awesome")
            .arguments({
                {"manarg1", "Mandatory argument", &mandatoryArgStr},
                {"manarg2", "Mandatory argument", &mandatoryArgInt},
                {"manarg3", "Mandatory argument", &mandatoryArgInt2}
            })
            .parse(countArgc(argv), argv)
            .isError());
}

TEST_F(TestCommandlineParser, testMandatoryArgumentTooMany) {
    StringView mandatoryArgStr;
    int mandatoryArgInt = 0;

    const char* argv[] = {"prog", "some", "756", "other", nullptr};
	EXPECT_TRUE(Parser("something-awesome")
            .arguments({
                {"manarg1", "Mandatory argument", &mandatoryArgStr},
                {"manarg2", "Mandatory argument", &mandatoryArgInt}
            })
            .parse(countArgc(argv), argv)
            .isError());
}

TEST_F(TestCommandlineParser, testTrailingArgumentsWithRegular) {
    int nbTimesInvoked = 0;
    StringView mandatoryArgStr;
    StringView lastTrailingArg;

    const char* argv[] = {"prog", "some", "756", "other", nullptr};
	auto const result = Parser("something-awesome")
            .arguments({
                {"manarg1", "Mandatory argument", &mandatoryArgStr},
                {"*", "Input",
                [&nbTimesInvoked, &lastTrailingArg](StringView v, const Parser::Context&) -> Optional<Error>
                {
                    nbTimesInvoked += 1;
                    lastTrailingArg = v;

                    return none;
                }}
            })
            .parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isOk());
    EXPECT_EQ(StringView("some"), mandatoryArgStr);
    EXPECT_EQ(2, nbTimesInvoked);
    EXPECT_EQ(StringView("other"), lastTrailingArg);
}

TEST_F(TestCommandlineParser, testTrailingArguments) {
    int nbTimesInvoked = 0;

    const char* argv[] = {"prog", "some", "756", "other", nullptr};
	auto const result = Parser("something-awesome")
            .arguments({
                {"*", "Input",
                 [&nbTimesInvoked](StringView, const Parser::Context&) -> Optional<Error> {
                    nbTimesInvoked += 1;
                    return none;
                }}
            })
            .parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isOk());
    EXPECT_EQ(3, nbTimesInvoked);
}

TEST_F(TestCommandlineParser, testTrailingNoArguments) {
    int nbTimesInvoked = 0;

    const char* argv[] = {"prog", nullptr};
	auto const result = Parser("something-awesome")
            .arguments({
				{"*", "Input", [&nbTimesInvoked](StringView, const Parser::Context&) -> Optional<Error> {
                    nbTimesInvoked += 1;
                    return none;
                }}
            })
            .parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isOk());
    EXPECT_EQ(0, nbTimesInvoked);
}

TEST_F(TestCommandlineParser, testTrailingNoArgumentsLeft) {
    int nbTimesInvoked = 0;

    StringView mandatoryArgStr1;
    StringView mandatoryArgStr2;

    const char* argv[] = {"prog", "man1", "man2", nullptr};
	auto const result = Parser("something-awesome")
            .arguments({
                {"manarg1", "Mandatory argument", &mandatoryArgStr1},
                {"manarg2", "Mandatory argument", &mandatoryArgStr2},
                {"*", "Input", [&nbTimesInvoked](StringView, const Parser::Context&) -> Optional<Error>
                {
                    nbTimesInvoked += 1;
                    return none;
                }}
            })
            .parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isOk());
    EXPECT_EQ(StringView("man1"), mandatoryArgStr1);
    EXPECT_EQ(StringView("man2"), mandatoryArgStr2);
    EXPECT_EQ(0, nbTimesInvoked);
}

TEST_F(TestCommandlineParser, testTrailingArgumentsWithOptions) {
    int nbTimesInvoked = 0;
    int optValue = 0;
    StringView lastTrailingArg;

    const char* argv[] = {"prog", "--opt", "756", "maybe_not", nullptr};
	auto const result = Parser("something-awesome")
			.options({
				{{"opt"}, "Option", &optValue}
			})
            .arguments({
                {"*", "Input",
                [&nbTimesInvoked, &lastTrailingArg](StringView v, const Parser::Context&) -> Optional<Error>
                {
                    nbTimesInvoked += 1;
                    lastTrailingArg = v;

                    return none;
                }}
            })
            .parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isOk());
    EXPECT_EQ(756, optValue);
    EXPECT_EQ(1, nbTimesInvoked);
    EXPECT_EQ(StringView("maybe_not"), lastTrailingArg);
}


TEST_F(TestCommandlineParser, testCommandGivenButNotExpected) {
    bool givenOpt = false;

    const char* argv[] = {"prog", "command", nullptr};
	auto const result = Parser{"something-awesome"}
			.options({
				{{"b", "bsome"}, "Some option", &givenOpt}
			})
            .parse(countArgc(argv), argv);

    EXPECT_TRUE(result.isError());
}

TEST_F(TestCommandlineParser, testMandatoryCommandNotGiven) {
	auto mockCommand = MockCommand{};

    const char* argv[] = {"prog", nullptr};
	auto const result = Parser("something-awesome")
			.commands({
				{"doThings", {"Mandatory command", std::ref(mockCommand)}}
			})
            .parse(countArgc(argv), argv);

	EXPECT_TRUE(!mockCommand.wasCalled);
    EXPECT_TRUE(result.isError());
}

TEST_F(TestCommandlineParser, testMandatoryCommandWithNoArgumentsSuccess) {
	auto mockCommand = MockCommand{};

    const char* argv[] = {"prog", "doIt", nullptr};
	auto const result = Parser{"something-awesome"}
			.commands({
				{"doIt", {"Pass the test", std::ref(mockCommand)}}
			})
			.parse(countArgc(argv), argv);

    if (!result) {
        FAIL() << result.getError();
    } else {
        EXPECT_TRUE(result.unwrap()().isOk());
    }

	EXPECT_TRUE(mockCommand.wasCalled);
}

TEST_F(TestCommandlineParser, testInvalidCommand) {
	auto mockCommand = MockCommand{};

    const char* argv[] = {"prog", "somethingElse", nullptr};
	EXPECT_TRUE(Parser("something-awesome")
				.commands({
				{"doIt", {"Pass the test", std::ref(mockCommand)}}
			})
				.parse(countArgc(argv), argv)
				.isError());

	EXPECT_TRUE(!mockCommand.wasCalled);
}

TEST_F(TestCommandlineParser, testInvalidArgumentsForCommand) {
	auto mockCommand = MockCommand{};

	struct CmdCntx { bool all; } cmdCntx;

	Parser::Option const doItOptions[] = {
		{{"a", "all"}, "Do something everywhere", &cmdCntx.all}
	};

    const char* argv[] = {"prog", "doIt", "b", "blah!", nullptr};
	EXPECT_TRUE(Parser("something-awesome")
				.commands({
					{"doIt", {"Pass the test", std::ref(mockCommand), doItOptions}}
				})
				.parse(countArgc(argv), argv)
				.isError());

	EXPECT_TRUE(!mockCommand.wasCalled);
}

TEST_F(TestCommandlineParser, testUnexpectedArgumentsForCommand) {
	auto mockCommand = MockCommand{};

    struct CmdCntx {
        bool all;
    } cmdCntx;

	Parser::Option const doItOptions[] = {
		{{"a", "all"}, "Do something everywhere", &cmdCntx.all}
	};

    const char* argv[] = {"prog", "doIt", "-a", "-b", "blah!", nullptr};
	EXPECT_TRUE(Parser("something-awesome")
				.commands({
					{"doIt", {"Pass the test", std::ref(mockCommand), doItOptions}}
				})
				.parse(countArgc(argv), argv)
				.isError());

	EXPECT_TRUE(!mockCommand.wasCalled);
}

TEST_F(TestCommandlineParser, multipleCommandSelection) {
	MockCommand executed[2];

    const char* argv[] = {"prog", "comm-1", nullptr};
	auto parseResult = Parser("something-awesome")
			.commands({
				{"comm-1", {"Run 1st command", std::ref(executed[0])}},
				{"comm-2", {"Run 2nd command", std::ref(executed[1])}}
			})
            .parse(countArgc(argv), argv);

    if (!parseResult) {
        FAIL() << parseResult.getError();
    } else {
        EXPECT_TRUE(parseResult.unwrap()().isOk());
    }

	EXPECT_TRUE(executed[0].wasCalled);
	EXPECT_TRUE(!executed[1].wasCalled);
}

TEST_F(TestCommandlineParser, multipleCommandWithSimilarOptions) {
	MockCommand executed[3];

    struct Cmd2Options {
        int commonFlag{};
        int value{};
        float32 otherValue;
    } cmd2Options;

    struct Cmd1Options {
        int commonFlag{};
        StringView value;
    } cmd1Options;


	Parser::Option const comm1Options[] = {
		{{"c", "commonOption"}, "Common option", &cmd1Options.commonFlag},
		{{"o", "uniqueOption"}, "Some unique option", &cmd1Options.value},
	};
	Parser::Option const comm2Options[] = {
		{{"c", "commonOption"}, "Common option", &cmd2Options.commonFlag},
		{{"o", "uniqueOption"}, "Some unique option", &cmd2Options.value},
		{{"o", "uniqueOption"}, "Some unique option", &cmd2Options.otherValue}
	};

    const char* argv[] = {"prog", "comm-2", "--commonOption", "321", nullptr};
	auto const result = Parser{"something-awesome"}
			.commands({
				{"comm-1", {"Run 1st command", std::ref(executed[0]), comm1Options}},
				{"comm-2", {"Run 2nd command", std::ref(executed[1]), comm2Options}},
				{"comm-3", {"Run 3rd command", std::ref(executed[2])}}
			})
            .parse(countArgc(argv), argv);

    if (!result) {
        FAIL() << result.getError();
    } else {
        EXPECT_TRUE(result.unwrap()().isOk());
    }

	EXPECT_TRUE(!executed[0].wasCalled);
	EXPECT_TRUE(executed[1].wasCalled);
    EXPECT_EQ(321, cmd2Options.commonFlag);
	EXPECT_TRUE(!executed[2].wasCalled);
}

TEST_F(TestCommandlineParser, commandExecutionFails) {
	MockCommand executed[2];

    const char* argv[] = {"prog", "comm-f", nullptr};
	auto const result = Parser{"something-awesome"}
			.commands({
				{"comm-s", {"Run 1st command", std::ref(executed[0])}},
				{"comm-f", {"Run 2nd command", [&]() -> Result<void, Error> { executed[1].wasCalled = true;
															return Error{SystemCategory, 0, "commandExecutionFails"};
							}}}
			})
            .parse(countArgc(argv), argv);

    if (!result) {
        FAIL() << result.getError();
    } else {
        EXPECT_TRUE(result.unwrap()().isError());
    }

	EXPECT_TRUE(!executed[0].wasCalled);
	EXPECT_TRUE(executed[1].wasCalled);
}

TEST_F(TestCommandlineParser, multipleCommandWithOptionsAndArguments) {
	MockCommand executed[3];

    bool verbose = false;
    int globalInt = 0;

    struct Cmd2Options {
        int commonFlag{};
        int value{};
        float32 otherValue;

        StringView arg1;
        StringView arg2;
    } cmd2Options;

    struct Cmd1Options {
        int commonFlag{};
        StringView value;
    } cmd1Options;


	Parser::Option const comm1Options[] = {
		{{"c", "commonOption"}, "Common option", &cmd1Options.commonFlag},
		{{"o", "uniqueOption"}, "Some unique option", &cmd1Options.value},
	};
	Parser::Argument const comm2Arguments[] = {
		{"arg1", "Arg value1", &cmd2Options.arg1},
		{"arg2", "Arg value2", &cmd2Options.arg2}
	};
	Parser::Option const comm2Options[] = {
		{{"c", "commonOption"}, "Common option", &cmd2Options.commonFlag},
		{{"o", "uniqueOption"}, "Some unique option", &cmd2Options.value}
	};

    const char* argv[] = {"prog", "-v", "--intValue", "42", "comm-2", "-o", "11", "ArgValue1", "arg2", nullptr};
	auto const result = Parser{"something-awesome"}
			.options({
				{{"v", "verbose"}, "Verbose output", &verbose},
				{{"i", "intValue"}, "Global int", &globalInt}
			})
			.commands({
				{"comm-1", {"Run 1st command", std::ref(executed[0]), comm1Options}},
				{"comm-2", {"Run 2nd command", comm2Arguments, std::ref(executed[1]), comm2Options}},
				{"comm-3", {"Run 3rd command", std::ref(executed[2])}}
			})
			.parse(countArgc(argv), argv);

    if (!result) {
        FAIL() << result.getError();
    } else {
        EXPECT_TRUE(result.unwrap()().isOk());
    }

	EXPECT_TRUE(!executed[0].wasCalled);
	EXPECT_TRUE(executed[1].wasCalled);
	EXPECT_TRUE(!executed[2].wasCalled);


    EXPECT_EQ(true, verbose);
    EXPECT_EQ(42, globalInt);

    EXPECT_EQ(11, cmd2Options.value);
    EXPECT_EQ(StringView("ArgValue1"), cmd2Options.arg1);
    EXPECT_EQ(StringView("arg2"), cmd2Options.arg2);
}




TEST_F(TestCommandlineParser, multipleCommandWithOptionsAndArguments_arraySyntax) {
	MockCommand executed[3];

	bool verbose = false;
	int globalInt = 0;

	struct Cmd2Options {
		int commonFlag{};
		int value{};
		float32 otherValue;

		StringView arg1;
		StringView arg2;
	} cmd2Options;

	struct Cmd1Options {
		int commonFlag{};
		StringView value;
	} cmd1Options;


	Parser::Option generalOptions[] = {
		{{"v", "verbose"},  "Verbose output", &verbose},
		{{"i", "intValue"}, "Global int",	 &globalInt}
	};

	Parser::Option const comm1Options[] = {
		{{"c", "commonOption"}, "Common option", &cmd1Options.commonFlag},
		{{"o", "uniqueOption"}, "Some unique option", &cmd1Options.value},
	};
	Parser::Argument const comm2Arguments[] = {
		{"arg1", "Arg value1", &cmd2Options.arg1},
		{"arg2", "Arg value2", &cmd2Options.arg2}
	};
	Parser::Option const comm2Options[] = {
		{{"c", "commonOption"}, "Common option", &cmd2Options.commonFlag},
		{{"o", "uniqueOption"}, "Some unique option", &cmd2Options.value}
	};

	Parser::CommandEntry const commands[] = {
		{"comm-1", {"Run 1st command", std::ref(executed[0]), comm1Options}},
		{"comm-2", {"Run 2nd command", comm2Arguments, std::ref(executed[1]), comm2Options}},
		{"comm-3", {"Run 3rd command", std::ref(executed[2])}}
	};

	const char* argv[] = {"prog", "-v", "--intValue", "42", "comm-2", "-o", "11", "ArgValue1", "arg2", nullptr};
	auto const result = Parser{"something-awesome"}
			.options(generalOptions)
			.commands(commands)
			.parse(countArgc(argv), argv);

	if (!result) {
		FAIL() << result.getError();
	} else {
		EXPECT_TRUE(result.unwrap()().isOk());
	}

	EXPECT_TRUE(!executed[0].wasCalled);
	EXPECT_TRUE(executed[1].wasCalled);
	EXPECT_TRUE(!executed[2].wasCalled);


	EXPECT_EQ(true, verbose);
	EXPECT_EQ(42, globalInt);

	EXPECT_EQ(11, cmd2Options.value);
	EXPECT_EQ(StringView("ArgValue1"), cmd2Options.arg1);
	EXPECT_EQ(StringView("arg2"), cmd2Options.arg2);
}


TEST_F(TestCommandlineParser, flagDoesNotTakeTheNextArgument) {
	bool force = false;
	auto target = StringView{};

	const char* argv[] = {"prog", "--force", "everything", nullptr};
	auto const result = Parser{"something-awesome"}
			.options({
				{{"f", "force"}, "Force it", &force}
			})
			.arguments({
				{"target", "Target", &target}
			})
			.parse(countArgc(argv), argv);

	ASSERT_TRUE(result.isOk());
	EXPECT_TRUE(force);
	EXPECT_EQ(StringView{"everything"}, target);
}

TEST_F(TestCommandlineParser, flagTakesAnAttachedValue) {
	bool force = true;

	const char* argv[] = {"prog", "--force=no", nullptr};
	auto const result = Parser{"something-awesome"}
			.options({
				{{"f", "force"}, "Force it", &force}
			})
			.parse(countArgc(argv), argv);

	ASSERT_TRUE(result.isOk());
	EXPECT_FALSE(force);
}

TEST_F(TestCommandlineParser, valueWithTrailingCharactersIsAnError) {
	int32 value = 0;
	float32 ratio = 0;

	const char* intArgv[] = {"prog", "--value", "12abc", nullptr};
	EXPECT_TRUE(Parser{"something-awesome"}
				.options({{{"value"}, "Value", &value}})
				.parse(countArgc(intArgv), intArgv)
				.isError());

	const char* floatArgv[] = {"prog", "--ratio", "1.5x", nullptr};
	EXPECT_TRUE(Parser{"something-awesome"}
				.options({{{"ratio"}, "Ratio", &ratio}})
				.parse(countArgc(floatArgv), floatArgv)
				.isError());
}


TEST_F(TestCommandlineParser, trailingRequiresAllFixedArgumentsBeforeWriting) {
	auto					   first	  = StringView{};
	auto					   second	  = StringView{};
	auto					   last		  = StringView{};
	Parser::Argument const	   args[]	  = {{"a", "First", &first}, {"b", "Second", &second}, {"*", "Rest", &last}};
	Parser::CommandEntry const commands[] = {{"run", {"Run", args, []() -> Result<void, Error> { return Ok(); }}}};
	char const*				   argv[]	  = {"app", "run", "one", "two", "three"};
	for (int count = 0; count <= 3; ++count) {
		EXPECT_EQ(count >= 2, Parser{"app"}.arguments(args).parse(count + 1, argv + 1).isOk());
		EXPECT_EQ(count >= 2, Parser{"app"}.commands(commands).parse(count + 2, argv).isOk());
		if (count < 2) {
			EXPECT_TRUE(first.empty());
		}
		EXPECT_EQ(count == 3, !last.empty());
	}
	EXPECT_EQ(StringView{"one"}, first);
	EXPECT_EQ(StringView{"two"}, second);
	EXPECT_EQ(StringView{"three"}, last);
	EXPECT_TRUE(Parser{"app"}.arguments({{"*", "Rest", &last}}).parse(0, nullptr).isOk());
}


TEST_F(TestCommandlineParser, forbiddenAttachedValuesNeverInvokeCallback) {
	auto				 calls	   = 0;
	Parser::Option const options[] = {{{"g", "go"},
									   "Go",
									   Parser::ArgumentValue::NotRequired,
									   [&calls](Optional<StringView> const&, Parser::Context const&) {
										   ++calls;
										   return none;
									   }}};
	for (auto const token : {"--go=abc", "--go=", "-g="}) {
		char const* argv[] = {"app", token};
		EXPECT_TRUE(Parser{"app"}.options(options).parse(arrayView(argv)).isError());
	}
	EXPECT_EQ(0, calls);
}


TEST_F(TestCommandlineParser, ambiguousAliasHasNoSideEffects) {
	auto		first  = false;
	auto		second = false;
	char const* argv[] = {"app", "-x"};
	auto const	result =
		Parser{"app"}.options({{{"x", "one"}, "One", &first}, {{"x", "two"}, "Two", &second}}).parse(arrayView(argv));
	EXPECT_TRUE(result.isError());
	EXPECT_FALSE(first);
	EXPECT_FALSE(second);
}


TEST_F(TestCommandlineParser, rejectsMalformedAndOversizedTokens) {
	static char oversized[StringView::MaxSize + 2];
	std::fill_n(oversized, StringView::MaxSize + 1, 'x');
	int32				   count	 = 0;
	auto				   target	 = StringView{};
	Parser::Option const   options[] = {{{"count"}, "Count", &count}};
	Parser::Argument const args[]	 = {{"file", "File", &target}};
	auto				   parser	 = Parser{"app"};
	parser.options(options).arguments(args);
	EXPECT_TRUE(parser.parse(1, nullptr).isError());
	for (auto const bad : {static_cast<char const*>(nullptr), static_cast<char const*>(oversized)}) {
		char const* argv[] = {bad, "--count", bad, bad};
		EXPECT_TRUE(parser.parse(1, argv).isError());
		argv[0] = "app";
		EXPECT_TRUE(parser.parse(3, argv).isError());
		argv[2] = "1";
		EXPECT_TRUE(parser.parse(4, argv).isError());
	}
	oversized[StringView::MaxSize] = '\0';
	char const* valid[]			   = {"app", oversized};
	EXPECT_TRUE(parser.parse(arrayView(valid)).isOk());
	EXPECT_EQ(StringView::MaxSize, target.size());
}


namespace {

template <typename T, typename = void>
constexpr bool CanPrintVersion = false;

template <typename T>
constexpr bool CanPrintVersion<T, std::void_t<decltype(Parser::printVersion("app", std::declval<T>()))>> = true;

template <typename T, typename = void>
constexpr bool CanPrintVersionCmd = false;

template <typename T>
constexpr bool CanPrintVersionCmd<T, std::void_t<decltype(Parser::printVersionCmd("app", std::declval<T>()))>> = true;

static_assert(CanPrintVersion<Version const&> && CanPrintVersionCmd<Version const&>);
static_assert(!CanPrintVersion<Version> && !CanPrintVersionCmd<Version>);
static_assert(!CanPrintVersion<Version const> && !CanPrintVersionCmd<Version const>);
static_assert(!std::is_constructible_v<VersionPrinter, StringView, Version&&>);

}  // namespace


TEST_F(TestCommandlineParser, helpCommandWritesToSelectedStreamOnInvocation) {
	auto					   output	  = std::ostringstream{};
	auto					   parser	  = Parser{"App description"};
	Parser::CommandEntry const commands[] = {Parser::printHelpCmd("demo", parser, output)};
	char const*				   argv[]	  = {"app", "help"};
	auto const				   action	  = parser.commands(commands).parse(arrayView(argv));
	ASSERT_TRUE(action.isOk());
	EXPECT_TRUE(output.str().empty());
	ASSERT_TRUE((*action)().isOk());
	EXPECT_EQ(0U, output.str().find("Usage: demo <command>\nApp description\nCommands:\n"));
	EXPECT_NE(std::string::npos, output.str().find("Print help"));
}


TEST_F(TestCommandlineParser, diagnosticsPreserveNameValueIndexAndCause) {
	uint8				   count	 = 0;
	auto				   verbose	 = false;
	Parser::Option const   options[] = {{{"n"}, "Count", &count}, {{"v"}, "Verbose", &verbose}};
	Parser::Argument const args[]	 = {{"port", "Port", &count}};
	auto				   parser	 = Parser{"app"};
	parser.options(options).arguments(args);
	char const* separate[] = {"app", "-v", "-n", "256"};
	auto const	overflow   = parser.parseDetailed(arrayView(separate));
	ASSERT_TRUE(overflow.isError());
	EXPECT_TRUE(verbose);
	EXPECT_EQ(3U, overflow.getError().index);
	EXPECT_EQ(StringView{"n"}, overflow.getError().name);
	EXPECT_EQ(textparse::parseUInt8("256").getError(), overflow.getError().cause);
	EXPECT_EQ(StringView{"n"}, parser.parse(arrayView(separate)).getError().tag());

	char const* attached[] = {"app", "-n=bad"};
	auto const	invalid	   = parser.parseDetailed(2, attached);
	ASSERT_TRUE(invalid.isError());
	EXPECT_EQ(1U, invalid.getError().index);
	EXPECT_EQ(textparse::parseUInt8("bad").getError(), invalid.getError().cause);

	char const* positional[] = {"app", ""};
	auto const	empty		 = parser.parseDetailed(arrayView(positional));
	ASSERT_TRUE(empty.isError());
	EXPECT_EQ(1U, empty.getError().index);
	EXPECT_EQ(StringView{"port"}, empty.getError().name);
	EXPECT_EQ(textparse::parseUInt8("").getError(), empty.getError().cause);
	EXPECT_EQ(0U, count);
}


TEST_F(TestCommandlineParser, customConversionErrorsPassThroughBothInterfaces) {
	Parser::Option const options[] = {
		{{"n"},
		 "Count",
		 Parser::ArgumentValue::Required,
		 [](Optional<StringView> const& value, Parser::Context const&) -> Optional<Error> {
			 auto parsed = textparse::parseUInt8(*value);
			 if (!parsed) {
				 return parsed.moveError();
			 }
			 return none;
		 }}};
	auto parser = Parser{"app"};
	parser.options(options);
	char const* argv[]	 = {"app", "-n=256"};
	auto const	expected = textparse::parseUInt8("256").getError();
	EXPECT_EQ(expected, parser.parse(arrayView(argv)).getError());
	EXPECT_EQ(expected, parser.parseDetailed(arrayView(argv)).getError().cause);
}


TEST_F(TestCommandlineParser, longCommandNameStillHasSpaceBeforeDescription) {
	auto					   output	  = std::ostringstream{};
	auto					   parser	  = Parser{"App description"};
	Parser::CommandEntry const commands[] = {
		{"very_long_command", {"Does something", []() -> Result<void, Error> { return Ok(); }}},
		Parser::printHelpCmd("demo", parser, output),
	};
	char const* argv[] = {"app", "help"};
	auto const	action = parser.commands(commands).parse(arrayView(argv));
	ASSERT_TRUE(action.isOk());
	ASSERT_TRUE((*action)().isOk());
	EXPECT_NE(std::string::npos, output.str().find("  very_long_command Does something\n"));
}


TEST_F(TestCommandlineParser, nullDestinationThrowsContractViolation) {
	int32* nullInt = nullptr;
	EXPECT_THROW((Parser::Option{{"n"}, "Count", nullInt}), std::exception);
	EXPECT_THROW((Parser::Argument{"count", "Count", nullInt}), std::exception);
}
