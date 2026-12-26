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

#include "mint/memory/reference.h"
#include "mint/memory/function_tools.h"
#include "mint/memory/cast_tools.h"
#include "mint/system/filesystem.h"

#include <filesystem>
#include <initializer_list>
#include <ranges>
#include <string>

namespace {

mint::Reference create_path_array(mint::Cursor& cursor, std::initializer_list<std::filesystem::path> paths) {
	return mint::create_array(cursor.program(),
	    {std::from_range, std::views::transform(paths, [&cursor](const std::filesystem::path& path) {
		     return mint::create_string(cursor.program(), path.generic_string());
	     })});
}

mint::Reference mint_fs_get_root_paths(mint::Cursor& cursor) {
	return create_path_array(cursor, {mint::FileSystem::root_path()});
}

mint::Reference mint_fs_get_home_paths(mint::Cursor& cursor) {
	return create_path_array(cursor, {mint::FileSystem::home_path()});
}

mint::Reference mint_fs_get_desktop_paths(mint::Cursor& cursor) {
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Desktop"});
}

mint::Reference mint_fs_get_documents_paths(mint::Cursor& cursor) {
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Documents"});
}

mint::Reference mint_fs_get_musics_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Music",
	                                     mint::FileSystem::home_path() / "Musics",
	                                 });
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Music",
	                                     mint::FileSystem::home_path() / "Musics",
	                                 });
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Music",
	                                     mint::FileSystem::home_path() / "Musics",
	                                 });
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Music",
	                                     mint::FileSystem::home_path() / "Musics",
	                                 });
#else
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Musics"});
#endif
}

mint::Reference mint_fs_get_movies_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Videos",
	                                     mint::FileSystem::home_path() / "Movies",
	                                 });
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Movies"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Videos",
	                                     mint::FileSystem::home_path() / "Movies",
	                                 });
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Videos",
	                                     mint::FileSystem::home_path() / "Movies",
	                                 });
#else
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Movies"});
#endif
}

mint::Reference mint_fs_get_pictures_paths(mint::Cursor& cursor) {
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Pictures"});
}

mint::Reference mint_fs_get_download_paths(mint::Cursor& cursor) {
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Downloads"});
}

mint::Reference mint_fs_get_applications_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "AppData" / "Local" / "Programs",
	                                     mint::FileSystem::root_path() / "Program Files",
	                                     mint::FileSystem::root_path() / "Program Files (x86)",
	                                 });
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {
	                                     "/usr/local/bin",
	                                     "/usr/bin",
	                                     "/bin",
	                                     "/usr/local/sbin",
	                                     "/usr/sbin",
	                                     "/sbin",
	                                 });
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Applications",
	                                     "/Applications",
	                                     "/System/Applications",
	                                 });
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {
	                                     "/usr/local/bin",
	                                     "/usr/bin",
	                                     "/usr/local/sbin",
	                                     "/usr/sbin",
	                                 });
#else
	return create_path_array(cursor, {"/usr/local/bin", "/usr/bin", "/bin"});
#endif
}

mint::Reference mint_fs_get_temporary_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "AppData" / "Local" / "Temp",
	                                     mint::FileSystem::root_path() / "Windows" / "Temp",
	                                 });
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {"/tmp"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {"/tmp"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {"/tmp"});
#else
	return create_path_array(cursor, {"/tmp"});
#endif
}

mint::Reference mint_fs_get_fonts_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor,
	    {
	        mint::FileSystem::home_path() / "AppData" / "Local" / "Microsoft" / "Windows" / "Fonts",
	        mint::FileSystem::root_path() / "Windows" / "Fonts",
	    });
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / "Library" / "Fonts",
	                                     "/Library/Fonts",
	                                     "/System/Library/Fonts",
	                                 });
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / ".local" / "share" / "fonts",
	                                     "/usr/local/share/fonts",
	                                     "/usr/share/fonts",
	                                 });
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {
	                                     mint::FileSystem::home_path() / ".local" / "share" / "fonts",
	                                     "/usr/local/share/fonts",
	                                     "/usr/share/fonts",
	                                 });
#else
	return create_path_array(cursor, {"/usr/local/share/fonts", "/usr/share/fonts"});
#endif
}

mint::Reference mint_fs_get_cache_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::home_path() / "AppData" / "Local" / "Cache"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Library" / "Caches"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".cache"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".cache"});
#else
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".cache"});
#endif
}

mint::Reference mint_fs_get_global_cache_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::root_path() / "ProgramData" / "Cache"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {"/Library/Caches"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {"/var/cache"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {"/var/cache"});
#else
	return create_path_array(cursor, {"/var/cache"});
#endif
}

mint::Reference mint_fs_get_data_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::home_path() / "AppData" / "Roaming"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Library" / "Application Support"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".local" / "share"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".local" / "share"});
#else
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".local" / "share"});
#endif
}

mint::Reference mint_fs_get_local_data_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::home_path() / "AppData" / "Local"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Library" / "Application Support"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".local" / "share"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".local" / "share"});
#else
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".local" / "share"});
#endif
}

mint::Reference mint_fs_get_global_data_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::root_path() / "ProgramData"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {
	                                     "/Library/Application Support",
	                                     "/System/Library/Application Support",
	                                 });
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {"/usr/local/share", "/usr/share"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {"/usr/local/share", "/usr/share"});
#else
	return create_path_array(cursor, {"/usr/local/share", "/usr/share"});
#endif
}

mint::Reference mint_fs_get_config_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::home_path() / "AppData" / "Roaming"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {mint::FileSystem::home_path() / "Library" / "Preferences"});
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".config"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".config"});
#else
	return create_path_array(cursor, {mint::FileSystem::home_path() / ".config"});
#endif
}

mint::Reference mint_fs_get_global_config_paths(mint::Cursor& cursor) {
#ifdef MINT_OS_WINDOWS
	return create_path_array(cursor, {mint::FileSystem::root_path() / "ProgramData"});
#elifdef MINT_OS_MAC
	return create_path_array(cursor, {
	                                     "/Library/Preferences",
	                                     "/System/Library/Preferences",
	                                 });
#elifdef MINT_OS_LINUX
	return create_path_array(cursor, {"/etc/xdg", "/etc"});
#elifdef MINT_OS_FREE_BSD
	return create_path_array(cursor, {"/usr/local/etc", "/etc/xdg", "/etc"});
#else
	return create_path_array(cursor, {"/etc/xdg", "/etc"});
#endif
}

mint::Reference mint_fs_get_path_candidates(mint::Cursor& cursor, const mint::Reference& paths,
    const mint::Reference& path) {
	const auto roots = mint::to_array(paths);
	return mint::create_array(cursor.program(),
	    {std::from_range, std::views::transform(roots, //
	                          [&cursor, path = to_string(path)](const mint::Reference& root) {
		                          return mint::create_string(cursor.program(),
		                              std::filesystem::weakly_canonical(std::filesystem::path(to_string(root)) / path)
		                                  .generic_string());
	                          })});
}

mint::Reference mint_fs_native_path_separator(mint::Cursor& cursor) {
	return mint::create_string(cursor.program(), std::string(1, mint::FileSystem::native_path_separator()));
}

}

MINT_EXPORT_FUNCTION(mint_fs_native_path_separator, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_root_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_home_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_desktop_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_documents_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_musics_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_movies_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_pictures_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_download_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_applications_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_temporary_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_fonts_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_cache_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_global_cache_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_data_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_local_data_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_global_data_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_config_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_global_config_paths, 0)
MINT_EXPORT_FUNCTION(mint_fs_get_path_candidates, 2)
