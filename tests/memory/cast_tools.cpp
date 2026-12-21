#include <gtest/gtest.h>
#include "mint/memory/cast_tools.h"
#include "mint/memory/function_tools.h"
#include "mint/memory/builtin/iterator.h"
#include "mint/scheduler/scheduler.h"
#include "mint/system/mint_runtime_error.h"

#include <stdexcept>

TEST(cast_tools, to_number) {

	auto scheduler = mint::Scheduler();
	const auto process = scheduler.enable_testing();

	EXPECT_EQ(7357, mint::to_number(process->cursor(), mint::create_number(7357)));

	EXPECT_EQ(1, mint::to_number(process->cursor(), mint::create_boolean(true)));
	EXPECT_EQ(0, mint::to_number(process->cursor(), mint::create_boolean(false)));

	EXPECT_EQ(7357, mint::to_number(process->cursor(), mint::create_string(scheduler.program(), "7357")));
	EXPECT_EQ(0x7E57, mint::to_number(process->cursor(), mint::create_string(scheduler.program(), "0x7E57")));
	EXPECT_EQ(07357, mint::to_number(process->cursor(), mint::create_string(scheduler.program(), "0o7357")));
	EXPECT_EQ(0b1010, mint::to_number(process->cursor(), mint::create_string(scheduler.program(), "0b1010")));
	EXPECT_THROW(mint::to_number(process->cursor(), mint::create_string(scheduler.program(), "test")),
	    mint::MintRuntimeError);

	const auto it = mint::create_iterator_from(process->cursor(), mint::create_number(7357), mint::create_number(7356));

	EXPECT_EQ(7357, to_number(process->cursor(), it));
	EXPECT_EQ(7357, to_number(process->cursor(), *iterator_next(process->cursor(), it.data<mint::Iterator>())));
	EXPECT_EQ(7356, to_number(process->cursor(), it));
}

TEST(cast_tools, to_unsigned_number_from_string) {

	EXPECT_DOUBLE_EQ(10, mint::to_unsigned_number("0b1010"));
	EXPECT_DOUBLE_EQ(493, mint::to_unsigned_number("0o755"));
	EXPECT_DOUBLE_EQ(32343, mint::to_unsigned_number("0x7E57"));
	EXPECT_DOUBLE_EQ(73.57, mint::to_unsigned_number("73.57"));
	EXPECT_DOUBLE_EQ(7357, mint::to_unsigned_number("7.357e+3"));

	EXPECT_THROW(mint::to_unsigned_number("0b102"), std::invalid_argument);
	EXPECT_THROW(mint::to_unsigned_number("1.2.3"), std::invalid_argument);
	EXPECT_THROW(mint::to_unsigned_number("1e+2e3"), std::invalid_argument);
}

TEST(cast_tools, to_unsigned_integer_from_string) {

	EXPECT_EQ(7357, mint::to_unsigned_integer("7357"));
	EXPECT_EQ(10, mint::to_unsigned_integer("0b1010"));
	EXPECT_EQ(493, mint::to_unsigned_integer("0o755"));
	EXPECT_EQ(32343, mint::to_unsigned_integer("0x7E57"));
	EXPECT_EQ(32343, mint::to_unsigned_integer("0x7e57"));

	EXPECT_THROW(mint::to_unsigned_integer("12.3"), std::invalid_argument);
	EXPECT_THROW(mint::to_unsigned_integer("0o8"), std::invalid_argument);
	EXPECT_THROW(mint::to_unsigned_integer("0xg"), std::invalid_argument);
}

TEST(cast_tools, to_boolean) {

	auto scheduler = mint::Scheduler();
	const auto process = scheduler.enable_testing();

	EXPECT_EQ(true, to_boolean(mint::create_number(7357)));
	EXPECT_EQ(false, to_boolean(mint::create_number(0)));

	EXPECT_EQ(true, to_boolean(mint::create_boolean(true)));
	EXPECT_EQ(false, to_boolean(mint::create_boolean(false)));

	EXPECT_EQ(true, to_boolean(mint::create_iterator_from(process->cursor(), mint::create_none())));
	EXPECT_EQ(false, to_boolean(mint::create_iterator_from(process->cursor())));
}

TEST(cast_tools, to_char) {

	auto scheduler = mint::Scheduler();
	const auto process = scheduler.enable_testing();

	EXPECT_EQ("", to_char(mint::create_none()));
	EXPECT_EQ("", to_char(mint::create_null()));

	EXPECT_EQ("\x37", to_char(mint::create_number(0x37)));

	EXPECT_EQ("n", to_char(mint::create_boolean(false)));
	EXPECT_EQ("y", to_char(mint::create_boolean(true)));

	EXPECT_EQ("t", to_char(mint::create_string(scheduler.program(), "test")));
}

TEST(cast_tools, to_string) {

	auto scheduler = mint::Scheduler();
	const auto process = scheduler.enable_testing();

	EXPECT_EQ("", to_string(mint::create_none()));
	EXPECT_EQ("(null)", to_string(mint::create_null()));
	EXPECT_EQ("(function)", to_string(mint::create_function()));

	EXPECT_EQ("7357", to_string(mint::create_number(7357)));
	EXPECT_EQ("73.57", to_string(mint::create_number(73.57)));

	EXPECT_EQ("false", to_string(mint::create_boolean(false)));
	EXPECT_EQ("true", to_string(mint::create_boolean(true)));

	EXPECT_EQ("test", to_string(mint::create_string(scheduler.program(), "test")));

	EXPECT_EQ("[test1, test2]",
	    to_string(mint::create_array(scheduler.program(), {
	                                                          mint::create_string(scheduler.program(), "test1"),
	                                                          mint::create_string(scheduler.program(), "test2"),
	                                                      })));

	EXPECT_EQ("{key1 : value1}",
	    to_string(mint::create_hash(scheduler.program(),
	        {
	            {mint::create_string(scheduler.program(), "key1"), mint::create_string(scheduler.program(), "value1")},
	        })));

	const auto it = mint::create_iterator_from(process->cursor(), mint::create_string(scheduler.program(), "test1"),
	    mint::create_string(scheduler.program(), "test2"));
	EXPECT_EQ("test1", to_string(it));
	EXPECT_EQ("test1", to_string(*iterator_next(process->cursor(), it.data<mint::Iterator>())));
	EXPECT_EQ("test2", to_string(it));
}

TEST(cast_tools, to_regex) {
	/// \todo
}

TEST(cast_tools, to_array) {
	/// \todo
}

TEST(cast_tools, to_hash) {
	/// \todo
}
