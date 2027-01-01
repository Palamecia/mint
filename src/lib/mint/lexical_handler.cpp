/**
 * Copyright (c) 2027 Gauvain CHÉRY.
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

#include "mint/program/symbol.h"
#include "mint/compiler/token.h"
#include "mint/memory/builtin/libobject.h"
#include "mint/memory/data.h"
#include "mint/memory/function_tools.h"
#include "mint/memory/cast_tools.h"
#include "mint/memory/memory_tools.h"
#include "mint/memory/reference.h"
#include "mint/scheduler/scheduler.h"
#include "mint/system/error.h"
#include <cstddef>
#include <cstdio>
#include <functional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>
#include "mint/compiler/lexical_handler.h"

namespace symbols {

static const mint::Symbol lexical_handler("LexicalHandler");
static const mint::Symbol token("Token");
static const mint::Symbol on_script_begin("onScriptBegin");
static const mint::Symbol on_script_end("onScriptEnd");
static const mint::Symbol on_comment_begin("onCommentBegin");
static const mint::Symbol on_comment_end("onCommentEnd");
static const mint::Symbol on_module_path_token("onModulePathToken");
static const mint::Symbol on_symbol_token("onSymbolToken");
static const mint::Symbol on_token("onToken");
static const mint::Symbol on_white_space("onWhiteSpace");
static const mint::Symbol on_comment("onComment");
static const mint::Symbol on_new_line("onNewLine");
static const mint::Symbol read_char("readChar");

}

namespace {

mint::Symbol token_enum_member_name(mint::Token type) {
	switch (type) {
	case mint::Token::as_token:
		return "As";
	case mint::Token::assert_token:
		return "Assert";
	case mint::Token::async_token:
		return "Async";
	case mint::Token::await_token:
		return "Await";
	case mint::Token::break_token:
		return "Break";
	case mint::Token::case_token:
		return "Case";
	case mint::Token::catch_token:
		return "Catch";
	case mint::Token::class_token:
		return "Class";
	case mint::Token::const_token:
		return "Const";
	case mint::Token::continue_token:
		return "Continue";
	case mint::Token::def_token:
		return "Def";
	case mint::Token::default_token:
		return "Default";
	case mint::Token::elif_token:
		return "Elif";
	case mint::Token::else_token:
		return "Else";
	case mint::Token::enum_token:
		return "Enum";
	case mint::Token::exit_token:
		return "Exit";
	case mint::Token::final_token:
		return "Final";
	case mint::Token::for_token:
		return "For";
	case mint::Token::if_token:
		return "If";
	case mint::Token::in_token:
		return "In";
	case mint::Token::let_token:
		return "Let";
	case mint::Token::lib_token:
		return "Lib";
	case mint::Token::load_token:
		return "Load";
	case mint::Token::override_token:
		return "Override";
	case mint::Token::package_token:
		return "Package";
	case mint::Token::print_token:
		return "Print";
	case mint::Token::raise_token:
		return "Raise";
	case mint::Token::return_token:
		return "Return";
	case mint::Token::switch_token:
		return "Switch";
	case mint::Token::try_token:
		return "Try";
	case mint::Token::while_token:
		return "While";
	case mint::Token::yield_token:
		return "Yield";
	case mint::Token::var_token:
		return "Var";
	case mint::Token::constant_token:
		return "Constant";
	case mint::Token::string_token:
		return "String";
	case mint::Token::number_token:
		return "Number";
	case mint::Token::symbol_token:
		return "Symbol";
	case mint::Token::no_line_end_token:
		return "NoLineEnd";
	case mint::Token::line_end_token:
		return "LineEnd";
	case mint::Token::file_end_token:
		return "FileEnd";
	case mint::Token::comment_token:
		return "Comment";
	case mint::Token::dollar_token:
		return "Dollar";
	case mint::Token::at_token:
		return "At";
	case mint::Token::sharp_token:
		return "Sharp";
	case mint::Token::back_slash_token:
		return "BackSlash";
	case mint::Token::minus_right_angled_token:
		return "MinusRightAngled";
	case mint::Token::comma_token:
		return "Comma";
	case mint::Token::dbl_pipe_token:
		return "DblPipe";
	case mint::Token::dbl_amp_token:
		return "DblAmp";
	case mint::Token::pipe_token:
		return "Pipe";
	case mint::Token::caret_token:
		return "Caret";
	case mint::Token::amp_token:
		return "Amp";
	case mint::Token::equal_token:
		return "Equal";
	case mint::Token::question_token:
		return "Question";
	case mint::Token::question_dot_token:
		return "QuestionDot";
	case mint::Token::colon_token:
		return "Colon";
	case mint::Token::colon_equal_token:
		return "ColonEqual";
	case mint::Token::close_bracket_equal_token:
		return "CloseBracketEqual";
	case mint::Token::plus_equal_token:
		return "PlusEqual";
	case mint::Token::minus_equal_token:
		return "MinusEqual";
	case mint::Token::asterisk_equal_token:
		return "AsteriskEqual";
	case mint::Token::slash_equal_token:
		return "SlashEqual";
	case mint::Token::percent_equal_token:
		return "PercentEqual";
	case mint::Token::dbl_left_angled_equal_token:
		return "DblLeftAngledEqual";
	case mint::Token::dbl_right_angled_equal_token:
		return "DblRightAngledEqual";
	case mint::Token::amp_equal_token:
		return "AmpEqual";
	case mint::Token::pipe_equal_token:
		return "PipeEqual";
	case mint::Token::caret_equal_token:
		return "CaretEqual";
	case mint::Token::equal_colon_token:
		return "EqualColon";
	case mint::Token::equal_right_angled_token:
		return "EqualRightAngled";
	case mint::Token::dbl_dot_token:
		return "DblDot";
	case mint::Token::tpl_dot_token:
		return "TplDot";
	case mint::Token::dbl_equal_token:
		return "DblEqual";
	case mint::Token::tpl_equal_token:
		return "TplEqual";
	case mint::Token::exclamation_equal_token:
		return "ExclamationEqual";
	case mint::Token::exclamation_dbl_equal_token:
		return "ExclamationDblEqual";
	case mint::Token::is_token:
		return "Is";
	case mint::Token::equal_tilde_token:
		return "EqualTilde";
	case mint::Token::exclamation_tilde_token:
		return "ExclamationTilde";
	case mint::Token::left_angled_token:
		return "LeftAngled";
	case mint::Token::right_angled_token:
		return "RightAngled";
	case mint::Token::left_angled_equal_token:
		return "LeftAngledEqual";
	case mint::Token::right_angled_equal_token:
		return "RightAngledEqual";
	case mint::Token::dbl_left_angled_token:
		return "DblLeftAngled";
	case mint::Token::dbl_right_angled_token:
		return "DblRightAngled";
	case mint::Token::plus_token:
		return "Plus";
	case mint::Token::minus_token:
		return "Minus";
	case mint::Token::asterisk_token:
		return "Asterisk";
	case mint::Token::slash_token:
		return "Slash";
	case mint::Token::percent_token:
		return "Percent";
	case mint::Token::exclamation_token:
		return "Exclamation";
	case mint::Token::tilde_token:
		return "Tilde";
	case mint::Token::typeof_token:
		return "Typeof";
	case mint::Token::membersof_token:
		return "Membersof";
	case mint::Token::defined_token:
		return "Defined";
	case mint::Token::dbl_plus_token:
		return "DblPlus";
	case mint::Token::dbl_minus_token:
		return "DblMinus";
	case mint::Token::dbl_asterisk_token:
		return "DblAsterisk";
	case mint::Token::dot_token:
		return "Dot";
	case mint::Token::open_parenthesis_token:
		return "OpenParenthesis";
	case mint::Token::close_parenthesis_token:
		return "CloseParenthesis";
	case mint::Token::open_bracket_token:
		return "OpenBracket";
	case mint::Token::close_bracket_token:
		return "CloseBracket";
	case mint::Token::open_brace_token:
		return "OpenBrace";
	case mint::Token::close_brace_token:
		return "CloseBrace";
	case mint::Token::module_path_token:
		return "ModulePath";
	case mint::Token::regex_token:
		return "Regex";
	default:
		std::unreachable();
	}
}

class MintLexicalHandler : public mint::LexicalHandler {
public:
	explicit MintLexicalHandler(mint::Scheduler& scheduler, mint::Reference self) :
	    _scheduler(scheduler),
	    _lexical_handler_class(
	        mint::get_member_ignore_visibility(scheduler.program().global_data(), symbols::lexical_handler)),
	    _self(std::move(self)) {}

protected:
	bool on_script_begin() override {
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_script_begin));
	}

	bool on_script_end() override {
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_script_end));
	}

	bool on_comment_begin(std::string::size_type offset) override {
		return to_boolean(
		    _scheduler.get().invoke(_self, symbols::on_comment_begin, mint::create_unsigned_number(offset)));
	}

	bool on_comment_end(std::string::size_type offset) override {
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_comment_end, mint::create_unsigned_number(offset)));
	}

	bool on_module_path_token(const std::vector<std::string>& context, const std::string& token,
	    std::string::size_type offset) override {
		mint::Reference context_values = mint::create_array(_scheduler.get().program(),
		    {std::from_range, std::views::transform(context, [this](const std::string& context_symbol) {
			     return mint::create_string(_scheduler.get().program(), context_symbol);
		     })});
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_module_path_token, std::move(context_values),
		    mint::create_string(_scheduler.get().program(), token), mint::create_unsigned_number(offset)));
	}

	bool on_symbol_token(const std::vector<std::string>& context, const std::string& token,
	    std::string::size_type offset) override {
		mint::Reference context_values = mint::create_array(_scheduler.get().program(),
		    {std::from_range, std::views::transform(context, [this](const std::string& context_symbol) {
			     return mint::create_string(_scheduler.get().program(), context_symbol);
		     })});
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_symbol_token, std::move(context_values),
		    mint::create_string(_scheduler.get().program(), token), mint::create_unsigned_number(offset)));
	}

	bool on_symbol_token(const std::vector<std::string>& context, std::string::size_type offset) override {
		mint::Reference context_values = mint::create_array(_scheduler.get().program(),
		    {std::from_range, std::views::transform(context, [this](const std::string& context_symbol) {
			     return mint::create_string(_scheduler.get().program(), context_symbol);
		     })});
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_symbol_token, std::move(context_values),
		    mint::create_unsigned_number(offset)));
	}

	bool on_token(mint::Token type, const std::string& token, std::string::size_type offset) override {
		const auto token_enum = mint::get_global_ignore_visibility(_lexical_handler_class.data<mint::Object>(),
		    symbols::token);
		const auto token_value = mint::get_global_ignore_visibility(token_enum.data<mint::Object>(),
		    token_enum_member_name(type));
		if (!mint::is_instance_of(token_value, mint::Data::Format::object)) {
			mint::error("Mint lexical token entry is missing");
		}
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_token,
		    token_value,
		    mint::create_string(_scheduler.get().program(), token), mint::create_unsigned_number(offset)));
	}

	bool on_white_space(const std::string& token, std::string::size_type offset) override {
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_white_space,
		    mint::create_string(_scheduler.get().program(), token), mint::create_unsigned_number(offset)));
	}

	bool on_comment(const std::string& token, std::string::size_type offset) override {
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_comment,
		    mint::create_string(_scheduler.get().program(), token), mint::create_unsigned_number(offset)));
	}

	bool on_new_line(std::size_t line_number, std::string::size_type offset) override {
		return to_boolean(_scheduler.get().invoke(_self, symbols::on_new_line,
		    mint::create_unsigned_number(line_number), mint::create_unsigned_number(offset)));
	}

private:
	std::reference_wrapper<mint::Scheduler> _scheduler;
	mint::Reference _lexical_handler_class;
	mint::Reference _self;
};

class LexicalHandlerStream : public mint::AbstractLexicalHandlerStream {
public:
	explicit LexicalHandlerStream(mint::Scheduler& scheduler, const mint::Reference& self) :
	    _scheduler(scheduler),
	    _self(self) {}

	[[nodiscard]] bool at_end() const override {
		return !_good;
	}

	[[nodiscard]] bool is_valid() const override {
		return _good;
	}

protected:
	int get() override {
		if (_buffer.empty()) {
			const auto result = _scheduler.get().invoke(_self, symbols::read_char);
			if (is_instance_of(result, mint::Data::Format::none)) {
				_good = false;
				return EOF;
			}
			const auto buffer = to_string(result);
			for (const char ch : std::views::reverse(buffer)) {
				_buffer.push_back(static_cast<int>(ch));
			}
		}
		const int c = _buffer.back();
		_buffer.pop_back();
		return c;
	}

private:
	std::reference_wrapper<mint::Scheduler> _scheduler;
	mint::Reference _self;
	std::vector<int> _buffer;
	bool _good = true;
};

mint::Reference mint_lexical_handler_new(mint::FunctionHelper& helper, const mint::Reference& self) {
	return mint::create_c_object<MintLexicalHandler>(helper.cursor().program(), helper.scheduler(), self);
}

mint::Reference mint_lexical_handler_parse(mint::FunctionHelper& helper, const mint::Reference& self,
    const mint::Reference& stream) {
	auto handler_stream = LexicalHandlerStream(helper.scheduler(), stream);
	return mint::create_boolean(self.data<mint::LibObject<MintLexicalHandler>>().value.parse(handler_stream));
}

}

MINT_EXPORT_FUNCTION(mint_lexical_handler_new, 1);
MINT_EXPORT_FUNCTION(mint_lexical_handler_parse, 2);
