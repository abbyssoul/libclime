/*
*  Copyright 2026 Ivan Ryabov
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
#include <clime/extras/multivalueParser.hpp>
#include <clime/parser.hpp>	 // Class being tested
#include <textparse/parse.hpp>

#include <solace/output_utils.hpp>
#include <solace/vector.hpp>
#if __has_include(<solace/inplaceVector.hpp>)
#include <solace/inplaceVector.hpp>
#endif

#include <gtest/gtest.h>

#include <array>
#include <cstdlib>  // malloc, free
#include <functional>  // std::ref
#include <new>
#include <type_traits>


using namespace Solace;
using namespace clime;


// Count every allocation in the test binary, so that a test can check that a block of code made none.
namespace {
std::size_t allocationCount = 0;
}  // anonymous namespace

namespace {

void* countedAllocate(std::size_t size) noexcept {
	allocationCount += 1;

	return std::malloc(size ? size : 1);
}

}  // anonymous namespace

// Replace every non-aligned form, so that memory is always freed by the matching function.
void* operator new(std::size_t size) {
	if (void* p = countedAllocate(size)) {
		return p;
	}

	throw std::bad_alloc{};
}
void* operator new[](std::size_t size) { return operator new(size); }
void* operator new(std::size_t size, std::nothrow_t const&) noexcept { return countedAllocate(size); }
void* operator new[](std::size_t size, std::nothrow_t const&) noexcept { return countedAllocate(size); }

void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
void operator delete(void* p, std::nothrow_t const&) noexcept { std::free(p); }
void operator delete[](void* p, std::nothrow_t const&) noexcept { std::free(p); }


namespace {

struct Counter {
	Result<void, Error> operator() () const noexcept {
		calls += 1;

		return Ok();
	}

	int& calls;
};

struct MutatingCommand {
	Result<void, Error> operator() () noexcept { return Ok(); }  // Not const: a callback would mutate a copy
};

}  // anonymous namespace


// Options, arguments and commands are small values that live in caller-owned arrays.
static_assert(std::is_trivially_copyable_v<Parser::Option>);
static_assert(std::is_trivially_copyable_v<Parser::Argument>);
static_assert(std::is_trivially_copyable_v<Parser::Command>);
static_assert(std::is_trivially_copyable_v<Parser::CommandEntry>);
static_assert(std::is_trivially_copyable_v<Parser::ParseResult>);

// A parser borrows arrays that may be temporaries: it must not escape the scope that built it.
static_assert(!std::is_copy_constructible_v<Parser>);
static_assert(!std::is_move_constructible_v<Parser>);

// A callable whose call mutates it is rejected: the callback would mutate a copy, not the caller's object.
static_assert(!std::is_constructible_v<Parser::Command::Action, MutatingCommand>);
static_assert(std::is_constructible_v<Parser::Command::Action,
									  decltype(std::ref(std::declval<MutatingCommand&>()))>);


TEST(TestNoAllocation, configuringAndParsingDoNotAllocate) {
	int verbose = 0;
	auto name = StringView{};
	int32 count = 0;
	float64 ratio = 0;
	bool force = false;
	auto target = StringView{};
	int calls = 0;

	auto const before = allocationCount;
	{
		Parser::Option const runOptions[] = {
			{{"f", "force"}, "Force it", &force},
		};
		Parser::Argument const runArguments[] = {
			{"target", "Target to run", &target},
		};
		Parser::CommandEntry const commands[] = {
			{"run", {"Run the target", runArguments, Counter{calls}, runOptions}},
		};
		Parser::Option const options[] = {
			{{"v", "verbose"}, "Verbosity level", &verbose},
			{{"n", "name"}, "Name", &name},
			{{"c", "count"}, "Count", &count},
			{{"r", "ratio"}, "Ratio", &ratio},
		};

		// A negative value must be attached with "=": a separate "-7" would read as an option.
		char const* argv[] = {"prog", "-v", "2", "--name=clime", "--count=-7", "--ratio", "0.5",
							  "run", "--force", "everything"};
		auto const maybeAction = Parser{"Test application"}
				.options(options)
				.commands(commands)
				.parse(arrayView(argv));
		ASSERT_TRUE(maybeAction.isOk()) << "failed at: " << maybeAction.getError().tag();
		ASSERT_TRUE((*maybeAction)().isOk());
	}
	auto const after = allocationCount;

	EXPECT_EQ(before, after);
	EXPECT_EQ(2, verbose);
	EXPECT_EQ(StringView{"clime"}, name);
	EXPECT_EQ(-7, count);
	EXPECT_DOUBLE_EQ(0.5, ratio);
	EXPECT_TRUE(force);
	EXPECT_EQ(StringView{"everything"}, target);
	EXPECT_EQ(1, calls);
}


TEST(TestNoAllocation, parseErrorsDoNotAllocate) {
	int32 count = 0;

	auto const before = allocationCount;
	char const* argv[] = {"prog", "--count", "12abc"};
	auto const maybeAction = Parser{"Test application"}
			.options({
				{{"c", "count"}, "Count", &count},
			})
			.parse(arrayView(argv));
	auto const after = allocationCount;

	EXPECT_TRUE(maybeAction.isError());
	EXPECT_EQ(before, after);
	EXPECT_EQ(0, count);  // A value with trailing characters is rejected, not truncated to 12
}


TEST(TestNoAllocation, fixedListRollsBackOnlyTheFailedOccurrence) {
	auto storage = makeVector<int32>(getSystemHeapMemoryManager(), 3);
	ASSERT_TRUE(storage.isOk());
	auto&				 values	   = *storage;
	auto const			 before	   = allocationCount;
	auto const			 sink	   = extras::FixedMultivalueParser{values, textparse::parseInt32};
	Parser::Option const options[] = {{{"n"}, "Numbers", Parser::ArgumentValue::Required, sink}};
	auto				 parser	   = Parser{"app"};
	parser.options(options);
	char const* bad[]	  = {"app", "-n=1", "-n=2,bad"};
	char const* full[]	  = {"app", "-n=2,3,4"};
	char const* good[]	  = {"app", "-n=", "-n=5,6"};
	auto const	invalid	  = parser.parseDetailed(arrayView(bad));
	auto const	overflow  = parser.parseDetailed(arrayView(full));
	auto const	remaining = values.size();
	auto const	success	  = parser.parse(arrayView(good));
	auto const	after	  = allocationCount;

	EXPECT_EQ(before, after);
	ASSERT_TRUE(invalid.isError());
	EXPECT_EQ(textparse::parseInt32("bad").getError(), invalid.getError().cause);
	EXPECT_EQ(2U, invalid.getError().index);
	EXPECT_TRUE(overflow.isError());
	EXPECT_EQ(1U, remaining);
	ASSERT_TRUE(success.isOk());
	ASSERT_EQ(3U, values.size());
	EXPECT_EQ(1, values[0]);
	EXPECT_EQ(5, values[1]);
	EXPECT_EQ(6, values[2]);
}


TEST(TestNoAllocation, contiguousRangeOptionsDoNotAllocate) {
	int32	   count  = 0;
	auto const before = allocationCount;
	auto const opts	  = std::array<Parser::Option, 1>{{{{"n"}, "Count", &count}}};
	auto	   parser = Parser{"app"};
	parser.options(opts);
	char const* argv[] = {"app", "-n", "42"};
	auto const	res	   = parser.parse(arrayView(argv));
	auto const	after  = allocationCount;

	EXPECT_EQ(before, after);
	ASSERT_TRUE(res.isOk());
	EXPECT_EQ(42, count);
}


#if __has_include(<solace/inplaceVector.hpp>)
TEST(TestNoAllocation, inplaceVectorCollectorNeedsNoMemoryManager) {
	auto const before = allocationCount;
	auto	   values = InplaceVector<int32, 3>{};
	auto const sink	  = extras::FixedMultivalueParser{values, textparse::parseInt32};

	auto options = InplaceVector<Parser::Option, 1>{};
	ASSERT_TRUE(options.emplace_back(std::initializer_list<StringLiteral>{"n"}, "Numbers",
									 Parser::ArgumentValue::Required, sink)
					.isOk());

	auto parser = Parser{"app"};
	parser.options(options);

	char const* bad[]	  = {"app", "-n=1", "-n=2,bad"};
	char const* full[]	  = {"app", "-n=2,3,4"};
	char const* good[]	  = {"app", "-n=", "-n=5,6"};
	auto const	invalid	  = parser.parseDetailed(arrayView(bad));
	auto const	overflow  = parser.parseDetailed(arrayView(full));
	auto const	remaining = values.size();
	auto const	success	  = parser.parse(arrayView(good));
	auto const	after	  = allocationCount;

	EXPECT_EQ(before, after);
	ASSERT_TRUE(invalid.isError());
	EXPECT_EQ(textparse::parseInt32("bad").getError(), invalid.getError().cause);
	EXPECT_EQ(2U, invalid.getError().index);
	EXPECT_TRUE(overflow.isError());
	EXPECT_EQ(1U, remaining);
	ASSERT_TRUE(success.isOk());
	ASSERT_EQ(3U, values.size());
	EXPECT_EQ(1, values[0]);
	EXPECT_EQ(5, values[1]);
	EXPECT_EQ(6, values[2]);
}
#endif
