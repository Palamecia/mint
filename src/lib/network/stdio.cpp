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

#include "mint/program/cursor.h"
#include "mint/memory/builtin/iterator.h"
#include "mint/memory/builtin/libobject.h"
#include "mint/memory/cast_tools.h"
#include "mint/memory/data.h"
#include "mint/memory/function_tools.h"
#include "mint/memory/memory_tools.h"
#include "mint/memory/reference.h"
#include "mint/program/symbol.h"
#include "mint/system/async_io.h"
#include "mint/system/terminal.h"
#include "socket.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#ifdef MINT_OS_WINDOWS
#include <Windows.h>
#include <corecrt_io.h>
#include <errhandlingapi.h>
#include <fileapi.h>
#include <handleapi.h>
#include <minwindef.h>
#include <namedpipeapi.h>
#include <processenv.h>
#include <synchapi.h>
#include <winbase.h>
#include <winerror.h>
#include <bit>
#else
#include <array>
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace {

mint::Reference mint_stdio_endpoint_to_handle(mint::Cursor& cursor, const mint::Reference& descriptor) {

	if (!mint::is_instance_of(descriptor, mint::Data::Format::number)) {
		return descriptor;
	}

#ifdef MINT_OS_WINDOWS
	switch (const auto fd = mint::to_integer<int>(cursor, descriptor)) {
	case mint::stdin_file_no:
		if (auto* handle = GetStdHandle(STD_INPUT_HANDLE); handle != mint::invalid_handle) {
			return mint::create_handle(cursor.program(), handle);
		}
		break;
	case mint::stdout_file_no:
		if (auto* handle = GetStdHandle(STD_OUTPUT_HANDLE); handle != mint::invalid_handle) {
			return mint::create_handle(cursor.program(), handle);
		}
		break;
	case mint::stderr_file_no:
		if (auto* handle = GetStdHandle(STD_ERROR_HANDLE); handle != mint::invalid_handle) {
			return mint::create_handle(cursor.program(), handle);
		}
		break;
	default:
		if (auto* handle = std::bit_cast<mint::handle_t>(_get_osfhandle(fd)); handle != mint::invalid_handle) {
			return mint::create_handle(cursor.program(), handle);
		}
		break;
	}
#else
	if (auto handle = mint::to_integer<int>(cursor, descriptor); handle != mint::invalid_handle) {
		return mint::create_handle(cursor.program(), handle);
	}
#endif

	return {};
}

mint::Reference read_available(mint::FunctionHelper& helper, mint::handle_t handle, std::vector<std::uint8_t>& buf,
    std::size_t count) {

#ifdef MINT_OS_WINDOWS
	auto available = DWORD();
	if (!PeekNamedPipe(handle, nullptr, 0, nullptr, &available, nullptr)) {
		switch (const auto error = GetLastError()) {
		case ERROR_BROKEN_PIPE:
			return mint_network::make_io_status(helper, mint_network::symbols::io_closed);
		case ERROR_INVALID_HANDLE:
		case ERROR_INVALID_FUNCTION:
			return mint_network::make_io_status(helper, mint_network::symbols::io_would_block);
		default:
			return mint_network::make_io_error(helper, static_cast<int>(error));
		}
	}
	if (available == 0) {
		return mint_network::make_io_status(helper, mint_network::symbols::io_would_block);
	}
	const auto length = std::min(static_cast<std::size_t>(available), count);
	const auto read_buffer = std::make_unique<std::uint8_t[]>(length);
	auto bytes_read = DWORD();
	if (!ReadFile(handle, read_buffer.get(), static_cast<DWORD>(length), &bytes_read, nullptr)) {
		return mint_network::make_io_error(helper, static_cast<int>(GetLastError()));
	}
	buf.append_range(std::span(read_buffer.get(), bytes_read));
	return mint_network::make_io_status(helper, mint_network::symbols::io_success);
#else
	const int flags = fcntl(handle, F_GETFL);
	fcntl(handle, F_SETFL, flags | O_NONBLOCK);

	const auto read_buffer = std::make_unique<std::uint8_t[]>(count);
	const auto bytes_read = ::read(handle, read_buffer.get(), count);
	const int error = errno;

	fcntl(handle, F_SETFL, flags);

	if (bytes_read > 0) {
		buf.append_range(std::span(read_buffer.get(), static_cast<std::size_t>(bytes_read)));
		return mint_network::make_io_status(helper, mint_network::symbols::io_success);
	}
	if (bytes_read == 0) {
		return mint_network::make_io_status(helper, mint_network::symbols::io_closed);
	}
	if (error == EAGAIN || error == EWOULDBLOCK || error == EINTR) {
		return mint_network::make_io_status(helper, mint_network::symbols::io_would_block);
	}
	return mint_network::make_io_error(helper, error);
#endif
}

mint::Reference mint_stdio_socket_read_some(mint::FunctionHelper& helper, const mint::Reference& handle,
    const mint::Reference& stream, const mint::Reference& count) {

	auto& buf = stream.data<mint::LibObject<std::vector<std::uint8_t>>>().value;

	return read_available(helper, to_handle(handle), buf, mint::to_integer<std::size_t>(helper.cursor(), count));
}

mint::Reference mint_stdio_socket_read(mint::FunctionHelper& helper, const mint::Reference& handle,
    const mint::Reference& stream) {

	auto& buf = stream.data<mint::LibObject<std::vector<std::uint8_t>>>().value;

	auto status = read_available(helper, to_handle(handle), buf, BUFSIZ);

	if (!buf.empty()) {
		for (auto size = 0uz; size != buf.size();) {
			size = buf.size();
			status = read_available(helper, to_handle(handle), buf, BUFSIZ);
		}
		return mint_network::make_io_status(helper, mint_network::symbols::io_success);
	}

	return status;
}

mint::Reference mint_stdio_socket_write(mint::Cursor& /*cursor*/, const mint::Reference& handle,
    const mint::Reference& stream) {

	auto& buffer = stream.data<mint::LibObject<std::vector<std::uint8_t>>>().value;

#ifdef MINT_OS_WINDOWS
	DWORD count = 0;
	WriteFile(to_handle(handle), buffer.data(), static_cast<DWORD>(buffer.size()), &count, nullptr);
#else
	write(to_handle(handle), buffer.data(), buffer.size());
#endif
	return {};
}

}

MINT_EXPORT_FUNCTION(mint_stdio_endpoint_to_handle, 1)

MINT_EXPORT_FUNCTION(mint_stdio_socket_read_some, 3)
MINT_EXPORT_FUNCTION(mint_stdio_socket_read, 2)
MINT_EXPORT_FUNCTION(mint_stdio_socket_write, 2)
