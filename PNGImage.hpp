#pragma once

#include <span>

#include "utilities/FileReader.hpp"
#include "utilities/ByteStreamReader.hpp"

class PNGImage {
public:
    explicit PNGImage(const std::filesystem::path& file_path) :
        PNGImage(getFileBytes(file_path).value()) // throws if unable to parse
    {}

    explicit PNGImage(std::span<const std::byte> png_bytes) :

    {}

private:
    static constexpr inline std::size_t header_size {8uz};
    static constexpr inline std::array<std::byte, header_size> header_bytes {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};

    bool hasValidPNGHeader(std::span<const std::byte> png_bytes) {
        if (png_bytes.size() < header_bytes.size()) {
            return false;
        }
        assert(png_bytes.size() >= header_bytes.size());
        for (std::size_t i {0uz}; i < header_bytes.size(); i++) {
            if (png_bytes[i] != header_bytes[i]) {
                return false;
            }
        }

        return true;
    }

};