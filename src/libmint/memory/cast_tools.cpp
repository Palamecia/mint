/**
 * Copyright (c) 2026 Gauvain CHÉRY.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "mint/memory/cast_tools.h"
#include "mint/compiler/type_annotation.h"
#include "mint/config.h"
#include "mint/program/cursor.h"
#include "mint/program/symbol.h"
#include "mint/memory/builtin/array.h"
#include "mint/memory/builtin/hash.h"
#include "mint/memory/builtin/iterator.h"
#include "mint/memory/builtin/regex.h"
#include "mint/memory/builtin/string.h"
#include "mint/memory/data.h"
#include "mint/memory/function_tools.h"
#include "mint/memory/memory_tools.h"
#include "mint/memory/object.h"
#include "mint/memory/reference.h"
#include "mint/system/assert.h"
#include "mint/system/error.h"
#include "mint/system/string.h"
#include "mint/system/utf8.h"
#include "mint/scheduler/scheduler.h"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <optional>
#include <regex>
#include <stdexcept>
#include <string>
#include <cmath>
#include <ranges>
#include <string_view>
#include <utility>
#include <variant>

using namespace mint;

namespace {

std::string number_to_char(std::intmax_t number) {
	auto result = std::string();
	while (number) {
		result.insert(result.begin(), static_cast<char>(number % (1u << CHAR_BIT)));
		number = number / (1u << CHAR_BIT);
	}
	return result;
}

std::optional<NumberBase> radix_prefix(std::string_view str) {

	if (!str.starts_with('0') || str.length() <= 1) {
		return std::nullopt;
	}

	switch (str.at(1)) {
	case 'b':
	case 'B':
		return binary_base;
	case 'o':
	case 'O':
		return octal_base;
	case 'x':
	case 'X':
		return hexadecimal_base;
	default:
		return std::nullopt;
	}
}

template<typename Number>
Number parse_radix_digits(std::string_view str, NumberBase base, const char* error_name) {
	auto result = Number {};
	for (const unsigned char ch : str) {
		unsigned digit = 0;
		if ('0' <= ch && ch <= '9') {
			digit = ch - '0';
		}
		else if (base == hexadecimal_base && 'a' <= ch && ch <= 'f') {
			digit = ch - 'a' + decimal_base;
		}
		else if (base == hexadecimal_base && 'A' <= ch && ch <= 'F') {
			digit = ch - 'A' + decimal_base;
		}
		else {
			throw std::invalid_argument(error_name);
		}

		if (digit >= base) {
			throw std::invalid_argument(error_name);
		}
		result = (result * static_cast<Number>(base)) + static_cast<Number>(digit);
	}
	return result;
}

template<typename Number>
std::optional<Number> parse_prefixed_number(std::string_view str, const char* error_name) {
	const auto base = radix_prefix(str);
	if (!base) {
		return std::nullopt;
	}
	return parse_radix_digits<Number>(str.substr(2), *base, error_name);
}

struct UnsignedNumberParts {
	double int_part = 0.;
	double frac_part = 0.;
	std::intmax_t frac_exp = 0;
	std::intmax_t exp_part = 0;
	std::intmax_t exp_sign = 0;
	bool decimals = false;
	bool exponent = false;
	bool sign_expected = false;
};

void consume_unsigned_number_character(UnsignedNumberParts& parts, char ch, const char* error_name) {
	switch (ch) {
	case '.':
		if (parts.decimals || parts.exponent) {
			throw std::invalid_argument(error_name);
		}
		parts.decimals = true;
		break;
	case 'e':
	case 'E':
		if (parts.exponent) {
			throw std::invalid_argument(error_name);
		}
		parts.sign_expected = true;
		parts.exponent = true;
		break;
	case '+':
	case '-':
		if (!parts.sign_expected) {
			throw std::invalid_argument(error_name);
		}
		parts.sign_expected = false;
		parts.exp_sign = ch == '+' ? +1 : -1;
		break;
	default:
		if (ch < '0' || ch > '9') {
			throw std::invalid_argument(error_name);
		}
		if (parts.exponent) {
			parts.exp_part = (parts.exp_part * decimal_base) + (ch - '0');
			parts.sign_expected = false;
		}
		else if (parts.decimals) {
			parts.frac_part = (parts.frac_part * static_cast<double>(decimal_base)) + (ch - '0');
			--parts.frac_exp;
		}
		else {
			parts.int_part = (parts.int_part * static_cast<double>(decimal_base)) + (ch - '0');
		}
		break;
	}
}

double parse_unsigned_decimal_number(std::string_view str, const char* error_name) {

	auto parts = UnsignedNumberParts {};
	for (const char ch : str) {
		consume_unsigned_number_character(parts, ch, error_name);
	}

	if (parts.exponent) {
		return ((parts.frac_part * pow(static_cast<std::intmax_t>(decimal_base), parts.frac_exp)) + parts.int_part)
		       * pow(decimal_base, copysign(parts.exp_part, parts.exp_sign));
	}
	if (parts.decimals) {
		return (parts.frac_part * pow(static_cast<std::intmax_t>(decimal_base), parts.frac_exp)) + parts.int_part;
	}
	return parts.int_part;
}

}

Reference mint::cast_to(Cursor& cursor, const Reference& ref, const TypeAnnotation& type) {
	return std::visit(Overloaded {
	                      [&](std::monostate) -> Reference {
		                      return ref;
	                      },
	                      [&](const PrimitiveType& type) -> Reference {
		                      return cast_to(cursor, ref, type);
	                      },
	                      [&](const BuiltinType& type) -> Reference {
		                      return cast_to(cursor, ref, type);
	                      },
	                      [&](const UserType& type) -> Reference {
		                      return cast_to(ref, type);
	                      },
	                      [](const UnionType&) -> Reference {
		                      std::unreachable();
	                      },
	                  },
	    type.definition);
}

Reference mint::cast_to(Cursor& cursor, const Reference& ref, const PrimitiveType& type) {
	switch (type.kind) {
	case PrimitiveTypeKind::none:
		if (is_instance_of(ref, Data::Format::none)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'none'", type_name(ref));
	case PrimitiveTypeKind::null:
		if (is_instance_of(ref, Data::Format::null)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'null'", type_name(ref));
	case PrimitiveTypeKind::number:
		if (is_instance_of(ref, Data::Format::number)) {
			return ref;
		}
		return make_reference<Number>(ref.flags(), to_number(cursor, ref));
	case PrimitiveTypeKind::boolean:
		if (is_instance_of(ref, Data::Format::boolean)) {
			return ref;
		}
		return make_reference<Boolean>(ref.flags(), to_boolean(ref));
	case PrimitiveTypeKind::function:
		if (is_instance_of(ref, Data::Format::function)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'function'", type_name(ref));
	case PrimitiveTypeKind::coroutine:
		if (is_instance_of(ref, Data::Format::coroutine)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'coroutine'", type_name(ref));
	case PrimitiveTypeKind::package:
		if (is_instance_of(ref, Data::Format::package)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'package'", type_name(ref));
	}
}

Reference mint::cast_to(Cursor& cursor, const Reference& ref, const BuiltinType& type) {
	switch (type.kind) {
	case BuiltinTypeKind::string:
		if (is_instance_of(ref, Class::Metatype::string)) {
			return ref;
		}
		return create_string(cursor.program(), to_string(ref));
	case BuiltinTypeKind::regex:
		if (is_instance_of(ref, Class::Metatype::regex)) {
			return ref;
		}
		return create_regex(cursor.program(), to_string(ref), to_regex(ref));
	case BuiltinTypeKind::array:
		if (is_instance_of(ref, Class::Metatype::array)) {
			return ref;
		}
		return create_array(cursor.program(), to_array(ref));
	case BuiltinTypeKind::hash:
		if (is_instance_of(ref, Class::Metatype::hash)) {
			return ref;
		}
		return create_hash(cursor.program(), to_hash(ref));
	case BuiltinTypeKind::iterator:
		return create_iterator_over(cursor, ref);
	case BuiltinTypeKind::async_iterator:
		if (is_instance_of(ref, Class::Metatype::async_iterator)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'async_iterator'", type_name(ref));
	case BuiltinTypeKind::libobject:
		if (is_instance_of(ref, Class::Metatype::libobject)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'libobject'", type_name(ref));
	case BuiltinTypeKind::library:
		if (is_instance_of(ref, Class::Metatype::library)) {
			return ref;
		}
		error("invalid conversion from '{}' to 'library'", type_name(ref));
	}
}

Reference mint::cast_to(const Reference& ref, const UserType& type) {
	if (!is_object(ref)) {
		error("invalid conversion from '{}' to '{}'", type_name(ref), type.path.to_string());
	}
	if (!ref.data<Object>().metadata.get_description().is_derived_from(type.path)) {
		error("invalid conversion from '{}' to '{}'", type_name(ref), type.path.to_string());
	}
	return ref;
}

double mint::to_number(Cursor& cursor, const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		error("invalid conversion from 'none' to 'number'");
	case Data::Format::null:
		cursor.raise(Reference(ref));
		break;
	case Data::Format::number:
		return ref.data<Number>().value;
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			try {
				return to_signed_number(ref.data<String>().str);
			}
			catch (const std::invalid_argument& /*error*/) {
				error("invalid conversion from '{}' to 'number'; '{}' is not a valid number", type_name(ref),
				    ref.data<String>().str);
			}
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			if (std::optional<Reference>&& item = iterator_get(ref.data<Iterator>())) {
				return to_number(cursor, *item);
			}
			return to_number(cursor, create_none());
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_number)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_number(cursor, scheduler->invoke(ref, builtin_symbols::to_number, *method));
			}
			error("invalid conversion from '{}' to 'number'", type_name(ref));
		}
		break;
	case Data::Format::package:
		error("invalid conversion from 'package' to 'number'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'number'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'number'");
	}
	return 0;
}

double mint::to_number(Cursor& cursor, Reference&& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		error("invalid conversion from 'none' to 'number'");
	case Data::Format::null:
		cursor.raise(std::move(ref));
		break;
	case Data::Format::number:
		return ref.data<Number>().value;
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			try {
				return to_signed_number(ref.data<String>().str);
			}
			catch (const std::invalid_argument& /*error*/) {
				error("invalid conversion from '{}' to 'number'; '{}' is not a valid number", type_name(ref),
				    ref.data<String>().str);
			}
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			if (std::optional<Reference>&& item = iterator_get(ref.data<Iterator>())) {
				return to_number(cursor, *item);
			}
			return to_number(cursor, create_none());
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_number)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_number(cursor, scheduler->invoke(ref, builtin_symbols::to_number, *method));
			}
			error("invalid conversion from '{}' to 'number'", type_name(ref));
		}
		break;
	case Data::Format::package:
		error("invalid conversion from 'package' to 'number'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'number'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'number'");
	}
	return 0;
}

std::intmax_t mint::to_signed_integer(Cursor& cursor, const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		error("invalid conversion from 'none' to 'number'");
	case Data::Format::null:
		cursor.raise(Reference(ref));
		break;
	case Data::Format::number:
		return to_signed_integer(ref.data<Number>().value);
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			try {
				return to_signed_integer(ref.data<String>().str);
			}
			catch (const std::invalid_argument& /*error*/) {
				error("invalid conversion from '{}' to 'number'; '{}' is not a valid number", type_name(ref),
				    ref.data<String>().str);
			}
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			if (std::optional<Reference>&& item = iterator_get(ref.data<Iterator>())) {
				return to_signed_integer(cursor, *item);
			}
			return to_signed_integer(cursor, create_none());
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_number)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_signed_integer(cursor, scheduler->invoke(ref, builtin_symbols::to_number, *method));
			}
			error("invalid conversion from '{}' to 'number'", type_name(ref));
		}
		break;
	case Data::Format::package:
		error("invalid conversion from 'package' to 'number'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'number'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'number'");
	}
	return 0;
}

std::intmax_t mint::to_signed_integer(Cursor& cursor, Reference&& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		error("invalid conversion from 'none' to 'number'");
	case Data::Format::null:
		cursor.raise(std::move(ref));
		break;
	case Data::Format::number:
		return to_signed_integer(ref.data<Number>().value);
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			return to_signed_integer(ref.data<String>().str);
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			try {
				if (std::optional<Reference>&& item = iterator_get(ref.data<Iterator>())) {
					return to_signed_integer(cursor, *item);
				}
				return to_signed_integer(cursor, create_none());
			}
			catch (const std::invalid_argument& /*error*/) {
				error("invalid conversion from '{}' to 'number'; '{}' is not a valid number", type_name(ref),
				    ref.data<String>().str);
			}
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_number)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_signed_integer(cursor, scheduler->invoke(ref, builtin_symbols::to_number, *method));
			}
			error("invalid conversion from '{}' to 'number'", type_name(ref));
		}
		break;
	case Data::Format::package:
		error("invalid conversion from 'package' to 'number'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'number'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'number'");
	}
	return 0;
}

std::uintmax_t mint::to_unsigned_integer(Cursor& cursor, const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		error("invalid conversion from 'none' to 'number'");
	case Data::Format::null:
		cursor.raise(Reference(ref));
		break;
	case Data::Format::number:
		return to_unsigned_integer(ref.data<Number>().value);
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			try {
				return to_unsigned_integer(ref.data<String>().str);
			}
			catch (const std::invalid_argument& /*error*/) {
				error("invalid conversion from '{}' to 'number'; '{}' is not a valid number", type_name(ref),
				    ref.data<String>().str);
			}
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			if (std::optional<Reference>&& item = iterator_get(ref.data<Iterator>())) {
				return to_unsigned_integer(cursor, *item);
			}
			return to_unsigned_integer(cursor, create_none());
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_number)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_unsigned_integer(cursor, scheduler->invoke(ref, builtin_symbols::to_number, *method));
			}
			error("invalid conversion from '{}' to 'number'", type_name(ref));
		}
		break;
	case Data::Format::package:
		error("invalid conversion from 'package' to 'number'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'number'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'number'");
	}
	return 0;
}

std::uintmax_t mint::to_unsigned_integer(Cursor& cursor, Reference&& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		error("invalid conversion from 'none' to 'number'");
	case Data::Format::null:
		cursor.raise(std::move(ref));
		break;
	case Data::Format::number:
		return to_unsigned_integer(ref.data<Number>().value);
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			try {
				return to_unsigned_integer(ref.data<String>().str);
			}
			catch (const std::invalid_argument& /*error*/) {
				error("invalid conversion from '{}' to 'number'; '{}' is not a valid number", type_name(ref),
				    ref.data<String>().str);
			}
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			if (std::optional<Reference>&& item = iterator_get(ref.data<Iterator>())) {
				return to_unsigned_integer(cursor, *item);
			}
			return to_unsigned_integer(cursor, create_none());
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_number)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_unsigned_integer(cursor, scheduler->invoke(ref, builtin_symbols::to_number, *method));
			}
			error("invalid conversion from '{}' to 'number'", type_name(ref));
		}
		break;
	case Data::Format::package:
		error("invalid conversion from 'package' to 'number'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'number'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'number'");
	}
	return 0;
}

bool mint::to_boolean(const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
	case Data::Format::null:
		return false;
	case Data::Format::number:
		return ref.data<Number>().value != 0.;
	case Data::Format::boolean:
		return ref.data<Boolean>().value;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			return !ref.data<Iterator>().ctx.empty();
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_boolean)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_boolean(scheduler->invoke(ref, builtin_symbols::to_boolean, *method));
			}
			break;
		}
		break;
	default:
		break;
	}
	return true;
}

std::string mint::to_char(const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
	case Data::Format::null:
		return {};
	case Data::Format::number:
		return number_to_char(to_signed_integer(ref.data<Number>().value));
	case Data::Format::boolean:
		return ref.data<Boolean>().value ? "y" : "n";
	case Data::Format::object:
		if (ref.data<Object>().metadata.metatype() == Class::Metatype::string) {
			return *const_utf8iterator(ref.data<String>().str.begin());
		}
		if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_string)) {
			auto* scheduler = Scheduler::instance();
			assert_x(scheduler, __func__, "execution should be done using a scheduler");
			return to_string(scheduler->invoke(ref, builtin_symbols::to_string, *method));
		}
		error("invalid conversion from '{}' to 'character'", type_name(ref));
	case Data::Format::package:
		error("invalid conversion from 'package' to 'character'");
	case Data::Format::function:
		error("invalid conversion from 'function' to 'character'");
	case Data::Format::coroutine:
		error("invalid conversion from 'coroutine' to 'character'");
	}
	return {};
}

std::string mint::to_string(const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::none:
		return {};
	case Data::Format::null:
		return "(null)";
	case Data::Format::number:
		{
			double int_part = 0.;
			const auto frac_part = modf(ref.data<Number>().value, &int_part);
			if (frac_part != 0.) {
				return mint::to_string(int_part + frac_part);
			}
			return mint::to_string(to_signed_integer(int_part));
		}
	case Data::Format::boolean:
		return ref.data<Boolean>().value ? "true" : "false";
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::string:
			return ref.data<String>().str;
		case Class::Metatype::regex:
			return ref.data<Regex>().pattern;
		case Class::Metatype::array:
			return std::format("[{}]", std::views::transform(ref.data<Array>().values,
			                               [](auto& item) {
				                               return to_string(item);
			                               })
			                               | std::views::join_with(std::string(", ")) | std::ranges::to<std::string>());
		case Class::Metatype::hash:
			return std::format("{{{}}}", std::views::transform(ref.data<Hash>().values,
			                                 [](auto& item) {
				                                 return to_string(item.first) + " : " + to_string(item.second);
			                                 })
			                                 | std::views::join_with(std::string(", "))
			                                 | std::ranges::to<std::string>());
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			if (auto item = iterator_get(ref.data<Iterator>())) {
				return to_string(*item);
			}
			return to_string(create_none());
		case Class::Metatype::object:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_string)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_string(scheduler->invoke(ref, builtin_symbols::to_string, *method));
			}
			return is_object(ref.data<Object>()) ? "(object)" : "(class)";
		case Class::Metatype::library:
			return "(library)";
		case Class::Metatype::libobject:
			return "(libobject)";
		}
	case Data::Format::package:
		return "(package)";
	case Data::Format::function:
		return "(function)";
	case Data::Format::coroutine:
		return "(coroutine)";
	}
	return {};
}

std::regex mint::to_regex(const Reference& ref) {
	switch (ref.data().format()) {
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::regex:
			return ref.data<Regex>().expr;
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_regex)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_regex(scheduler->invoke(ref, builtin_symbols::to_regex, *method));
			}
			break;
		}
		[[fallthrough]];
	default:
		break;
	}

	try {
		return std::regex(to_string(ref));
	}
	catch (const std::regex_error&) {
		error("regular expression '/{}/' is not valid", to_string(ref));
	}
}

Array::values_type mint::to_array(const Reference& ref) {
	Array::values_type result;
	switch (ref.data().format()) {
	case Data::Format::none:
		return result;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::array:
			result.reserve(ref.data<Array>().values.size());
			std::ranges::transform(ref.data<Array>().values, std::back_inserter(result), [](auto& item) {
				return array_get_item(item);
			});
			return result;
		case Class::Metatype::hash:
			result.reserve(ref.data<Hash>().values.size());
			std::ranges::transform(ref.data<Hash>().values, std::back_inserter(result), [](const auto& item) {
				return hash_get_key(item);
			});
			return result;
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			result.reserve(ref.data<Iterator>().ctx.size());
			std::ranges::transform(ref.data<Iterator>().ctx, std::back_inserter(result), [](const Reference& item) {
				return array_item(item);
			});
			return result;
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_array)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_array(scheduler->invoke(ref, builtin_symbols::to_array, *method));
			}
			break;
		}
		[[fallthrough]];
	default:
		result.emplace_back(array_item(ref));
	}
	return result;
}

Hash::values_type mint::to_hash(const Reference& ref) {
	Hash::values_type result;
	switch (ref.data().format()) {
	case Data::Format::none:
		return result;
	case Data::Format::object:
		switch (ref.data<Object>().metadata.metatype()) {
		case Class::Metatype::array:
			for (std::size_t i = 0; i < ref.data<Array>().values.size(); ++i) {
				constexpr auto flags = Reference::const_address | Reference::const_value | Reference::temporary;
				result.emplace(make_reference<Number>(flags, i), array_get_item(ref.data<Array>().values.at(i)));
			}
			return result;
		case Class::Metatype::hash:
			for (const auto& item : ref.data<Hash>().values) {
				result.emplace(hash_get_key(item), hash_get_value(item));
			}
			return result;
		case Class::Metatype::iterator:
		case Class::Metatype::async_iterator:
			for (const Reference& item : ref.data<Iterator>().ctx) {
				result.emplace(hash_key(item), Reference());
			}
			return result;
		default:
			if (const auto* method = ref.data<Object>().metadata.find_member(builtin_symbols::to_hash)) {
				auto* scheduler = Scheduler::instance();
				assert_x(scheduler, __func__, "execution should be done using a scheduler");
				return to_hash(scheduler->invoke(ref, builtin_symbols::to_hash, *method));
			}
			break;
		}
		[[fallthrough]];
	default:
		result.emplace(hash_key(ref), Reference());
	}
	return result;
}

double mint::to_unsigned_number(std::string_view str) {
	if (const auto prefixed = parse_prefixed_number<double>(str, __func__)) {
		return *prefixed;
	}
	return parse_unsigned_decimal_number(str, __func__);
}

double mint::to_signed_number(std::string_view str) {
	return str.starts_with('-') ? -to_unsigned_number(str.substr(1)) : +to_unsigned_number(str);
}

std::uintmax_t mint::to_unsigned_integer(std::string_view str) {
	if (const auto prefixed = parse_prefixed_number<std::uintmax_t>(str, __func__)) {
		return *prefixed;
	}
	return parse_radix_digits<std::uintmax_t>(str, decimal_base, __func__);
}

std::intmax_t mint::to_signed_integer(std::string_view str) {
	return str.starts_with('-') ? -static_cast<std::intmax_t>(to_unsigned_integer(str.substr(1)))
	                            : +static_cast<std::intmax_t>(to_unsigned_integer(str));
}

double mint::to_signed_number(std::intmax_t value) {
	return static_cast<double>(value);
}

double mint::to_unsigned_number(std::uintmax_t value) {
	return static_cast<double>(value);
}

std::intmax_t mint::to_signed_integer(double value) {
	return static_cast<std::intmax_t>(value);
}

std::uintmax_t mint::to_unsigned_integer(double value) {
	return static_cast<std::uintmax_t>(value);
}
