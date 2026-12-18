#include <cstdio>
#include <lunasvg.h>
#include <span>
#include <string>
#include <system_error>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <cstdlib>
#include <filesystem>
#include <print>
#include <ranges>

int main(int argc, char** argv) {

	const auto args = std::span(argv, static_cast<size_t>(argc));

	if (args.size() < 4) {
		std::println(stderr, "Usage: make-icon <input.svg> <output_dir> <size1> [size2 ...]");
		return EXIT_FAILURE;
	}

	const auto input_svg = std::filesystem::path(args[1]);
	const auto output_dir = std::filesystem::path(args[2]);

	const auto document = lunasvg::Document::loadFromFile(input_svg.string());
	if (!document) {
		std::println(stderr, "Error: failed to load SVG file: {}", input_svg.generic_string());
		return EXIT_FAILURE;
	}

	auto ec = std::error_code();
	std::filesystem::create_directories(output_dir, ec);

	const auto stem = input_svg.stem().string();

	for (const auto size : std::views::drop(args, 3) | std::views::transform([](const auto& arg) {
		     return std::stoi(arg);
	     })) {

		if (size <= 0) {
			std::println(stderr, "Error: invalid size '{}'", size);
			return EXIT_FAILURE;
		}

		auto bitmap = document->renderToBitmap(size, size);
		if (bitmap.isNull()) {
			std::println(stderr, "Error: failed to render size {}", size);
			return EXIT_FAILURE;
		}

		bitmap.convertToRGBA();

		const auto out_file = output_dir / (stem + "-" + std::to_string(size) + ".png");
		if (!stbi_write_png(out_file.string().c_str(), bitmap.width(), bitmap.height(), 4, bitmap.data(),
		        bitmap.stride())) {
			std::println(stderr, "Error: failed to write PNG: {}", out_file.generic_string());
			return EXIT_FAILURE;
		}
	}

	return EXIT_SUCCESS;
}
