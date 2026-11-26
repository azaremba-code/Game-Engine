#pragma once

#include <cstddef>
#include <iostream>

struct RGBPixel {
    std::uint8_t red {};
    std::uint8_t green {};
    std::uint8_t blue {};
};

std::ostream& operator<<(std::ostream& out, RGBPixel pixel) {
    return out << "(" << static_cast<int>(pixel.red) << ", " << static_cast<int>(pixel.green) << ", " << static_cast<int>(pixel.blue) << ")";
}