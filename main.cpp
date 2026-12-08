#include <windows.h>
#include <cstdint>
#include <vector>
#include <iostream>

#include "Window.hpp"
#include "FileReader.hpp"
#include "BMPImage.hpp"
#include "Pixel.hpp"

static constexpr inline int width  = 1500;
static constexpr inline int height = 1500;

// 32-bit pixel buffer (BGRA on little-endian Windows)
std::vector<std::uint32_t> pixels(width * height);

void computePixels(std::vector<std::uint32_t>& out_pixels, int x_offset, int y_offset) {
    x_offset = (x_offset % width + width) % width;
    y_offset = (y_offset % height + height) % height;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int r = ((x + x_offset) % width) * 255 / width;
            int g = ((y + y_offset) % height) * 255 / height;
            int b = 128;

            out_pixels[y * width + x] =
                (r << 16) | (g << 8) | b;
        }
    }
}

int main() {
    // std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/4x4px-red-top-left-white-border-black-else.bmp"};
    // std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/64x64px-many-colors.bmp"};
    // std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/512x512px-random-drawing.bmp"};
    // std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/popo.bmp"};
    // std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/1x1pxF0FF0F.bmp"};
    // std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/32x16px-white-border-black-else.bmp"};
    std::filesystem::path path {"/home/adria/projects/Game-Engine/images/bmp/32x16px-white-border-white-arrow-top-left-green-line-right-black-else.bmp"};
    Window window {pixels, width, height};
    auto maybe_bytes {getFileBytes(path)};
    if (maybe_bytes.has_value()) {
        std::vector<std::byte> bytes {maybe_bytes.value()};
        std::cout << "size: " << bytes.size() << "\n";
        // for (std::byte byte : bytes) {
        //     std::cout << static_cast<int>(byte) << "\t" << (std::isalnum(static_cast<char>(byte)) ? static_cast<char>(byte) : '.') <<  "\n";
        // }

        BMPImage image {bytes};
        // std::vector image_pixels {image.getPixelVector()};
        // for (const auto& pixel : image_pixels) {
        //     std::cout << pixel << "\n";
        // }
        // std::cout << "___________________________________\n";
        // std::mdspan image_pixel_grid {image.getPixels()};
        // for (int i {0}; i < image_pixel_grid.extent(0); i++) {
        //     for (int j {0}; j < image_pixel_grid.extent(1); j++) {
        //         std::cout << image_pixel_grid[i, j] << "\n";
        //     }
        // }
        // std::cout << "___________________________________\n";
        std::cout << image;
        const int row_count {height};
        const int col_count {width};
        std::mdspan<std::uint32_t, std::dextents<std::size_t, 2>> pixel_grid (pixels.data(), row_count, col_count);
        image.copyPixelsIntoBuffer(pixel_grid);
    } else {
        auto error {maybe_bytes.error()};
        if (error == FileParseError::path_does_not_exist) {
            std::cout << "Path does not exist\n";
        }
        if (error == FileParseError::cannot_open_file) {
            std::cout << "Cannot open file\n";
        }
        if (error == FileParseError::unable_to_read_size) {
            std::cout << "Unable to read size\n";
        }
    }

    

    [[maybe_unused]] int x_offset {0};
    [[maybe_unused]] int y_offset {0};
    // computePixels(pixels, x_offset, y_offset);
    

    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        int move_amount {5};
        int key_currently_down {0x8000};

        if (GetAsyncKeyState(VK_SPACE) & key_currently_down) {
            move_amount /= 2;
        } else {
            move_amount *= 2;
        }

        if (GetAsyncKeyState(VK_LEFT) & key_currently_down) {
            x_offset += move_amount;
        }

        if (GetAsyncKeyState(VK_RIGHT) & key_currently_down) {
            x_offset -= move_amount;
        }

        if (GetAsyncKeyState(VK_UP) & key_currently_down) {
            y_offset += move_amount;
        }

        if (GetAsyncKeyState(VK_DOWN) & key_currently_down) {
            y_offset -= move_amount;
        }

        
        // computePixels(pixels, x_offset, y_offset);
        window.setPixels(pixels);
    }
}