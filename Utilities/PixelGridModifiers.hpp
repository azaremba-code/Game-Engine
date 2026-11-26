#pragma once

namespace util {
    template <typename ItemType, typename IndexType>
    void flipPixelsVertically(std::mdspan</*non-const*/ ItemType, std::dextents<IndexType, 2>> pixel_grid) {
        for (IndexType row {0}; row < pixel_grid.extent(0) / 2; row++) {
            for (IndexType col {0}; col < pixel_grid.extent(1); col++) {
                std::swap(pixel_grid[row, col], pixel_grid[pixel_grid.extent(0) - 1 - row, col]);
            }
        }
    }
} 