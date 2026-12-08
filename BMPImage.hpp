#pragma once

#include <vector>
#include <cstddef>
#include <concepts>
#include <span>
#include <cstring>
#include <expected>
#include <type_traits>
#include <mdspan>

#include "FileReader.hpp"
#include "Pixel.hpp"

#include "utilities/PixelGridModifiers.hpp"

class BMPImage {
public:
    struct FileHeader {
        static constexpr inline std::size_t file_header_byte_count {14uz};
        static constexpr inline char file_type_char_1 {'B'};
        static constexpr inline char file_type_char_2 {'M'};
        static constexpr inline std::uint16_t reserved_1_guaranteed_value {0};
        static constexpr inline std::uint16_t reserved_2_guaranteed_value {0};

        static constexpr inline std::size_t file_size_byte_offset {2uz};
        static constexpr inline std::size_t reserved_1_byte_offset {6uz};
        static constexpr inline std::size_t reserved_2_byte_offset {8uz};
        static constexpr inline std::size_t pixel_data_offset_byte_offset {10uz};

        std::uint32_t file_size {};
        std::uint32_t pixel_data_offset {};
    };

    // Assume we have a 40-byte BITMAPINFOHEADER. Possibly support other (less common) headers in the future
    struct InfoHeader {
        static constexpr inline std::size_t info_header_byte_count {40uz};
        static constexpr inline std::uint32_t header_size_allowed_value {info_header_byte_count};
        static constexpr inline std::uint16_t color_plane_count_guaranteed_value {1};
        static constexpr inline std::uint16_t bits_per_pixel_allowed_value {24}; // bits_per_pixel of 1, 4, 8, 16, and 32 are possible but we are not supporting them (yet)
        static constexpr inline std::uint32_t compression_method_allowed_value {0}; // compression_value of 1, 2, and 3 are possible. 0 means no compression

        static constexpr inline std::size_t header_size_byte_offset {FileHeader::file_header_byte_count}; // starting where we left off
        static constexpr inline std::size_t pixels_width_byte_offset {18uz};
        static constexpr inline std::size_t pixels_height_byte_offset {22uz};
        static constexpr inline std::size_t color_plane_count_byte_offset {26uz};
        static constexpr inline std::size_t bits_per_pixel_byte_offset {28uz};
        static constexpr inline std::size_t compression_method_byte_offset {30uz};
        static constexpr inline std::size_t image_size_byte_offset {34uz};
        static constexpr inline std::size_t x_resolution_byte_offset {38uz};
        static constexpr inline std::size_t y_resolution_byte_offset {42uz};
        static constexpr inline std::size_t used_color_table_entry_count_byte_offset {46uz};
        static constexpr inline std::size_t important_color_table_entry_count_byte_offset {50uz};

        std::int32_t pixels_width {};
        std::int32_t pixels_height {};
        std::uint16_t bits_per_pixel {};
        std::uint32_t compression_method {};
        std::uint32_t image_size {}; // find out what this represents
        std::uint32_t x_resolution_pixels_per_meter {}; // intended horizontal resolution in pixels per meter. 0 is unspecified
        std::uint32_t y_resolution_pixels_per_meter {}; // intended vertical resolution in pixels per meter. 0 is unspecified
        std::uint32_t used_color_table_entry_count {};
        std::uint32_t important_color_table_entry_count {};
    };

    static constexpr inline std::size_t first_pixel_byte_offset {FileHeader::file_header_byte_count + InfoHeader::info_header_byte_count};
    static constexpr inline std::size_t bytes_per_pixel {3uz};
    static constexpr inline std::size_t multiple_to_pad_pixel_to {4uz};

    BMPImage() = default;

    explicit BMPImage(const std::filesystem::path& file_path) :
        BMPImage(getFileBytes(file_path).value()) // throws if unable to parse
    {}

    explicit BMPImage(const std::vector<std::byte>& bmp_bytes) :
        file_header_ {parseFileHeader(bmp_bytes).value()},
        info_header_ {parseInfoHeader(bmp_bytes).value()},
        pixels_ {readPixels(bmp_bytes, info_header_.pixels_width, info_header_.pixels_height)}
    {
        util::flipPixelsVertically<RGBPixel, std::size_t>(getPixels());
    }
    

    [[nodiscard]] std::int32_t pixelsWidth() const {
        return info_header_.pixels_width;
    }

    [[nodiscard]] std::int32_t pixelsHeight() const {
        return info_header_.pixels_height;
    }

    [[nodiscard]] std::int32_t pixelsRowCount() const {
        return pixelsHeight();
    }

    [[nodiscard]] std::int32_t pixelsColCount() const {
        return pixelsWidth();
    }

    [[nodiscard]] std::vector<RGBPixel> getPixelVector() const {
        return pixels_;
    }

    [[nodiscard]] std::mdspan<const RGBPixel, std::dextents<std::size_t, 2>> getPixels() const {
        std::cout << pixelsWidth() << " " << pixelsHeight() << " " << pixels_.size() << "\n";
        assert(static_cast<std::size_t>(pixelsWidth()) * static_cast<std::size_t>(pixelsHeight()) == pixels_.size());
        return std::mdspan<const RGBPixel, std::dextents<std::size_t, 2>> {pixels_.data(), pixelsRowCount(), pixelsColCount()};
    }

    [[nodiscard]] std::mdspan</*non-const*/ RGBPixel, std::dextents<std::size_t, 2>> getPixels() {
        return std::mdspan<RGBPixel, std::dextents<std::size_t, 2>> {pixels_.data(), pixelsRowCount(), pixelsColCount()};
        // return std::mdspan<RGBPixel, std::dextents<std::size_t, 2>> {
        //     const_cast<RGBPixel*>(std::as_const(this)->getPixels().data()), 
        //     pixelsWidth(), 
        //     pixelsHeight()
        // };
    }

    void copyPixelsIntoBuffer(std::mdspan</*non-const*/ std::uint32_t, std::dextents<std::size_t, 2>> out_pixel_buffer) const {
        const std::mdspan pixels {getPixels()};
        for (std::size_t i {0}; i < pixels.extent(0); i++) {
            for (std::size_t j {0}; j < pixels.extent(1); j++) {
                std::uint32_t red {pixels[i, j].red};
                std::uint32_t green {pixels[i, j].green};
                std::uint32_t blue {pixels[i, j].blue};
                std::uint32_t pixel {(red << 16) | (green << 8) | blue};
                out_pixel_buffer[i, j] = pixel;
            }
        }
    }

    friend std::ostream& operator<<(std::ostream& out, const BMPImage& bmp_image) {
        out << "BMP Image Info\n__________________________________\n";
        out << "File Header:\n";
        out << "\tFile Size:\t" << bmp_image.file_header_.file_size << "\n";
        out << "\tPixel Data Offset:\t" << bmp_image.file_header_.pixel_data_offset << "\n";
        out << "Info Header:\n";
        out << "\tPixels Width:\t" << bmp_image.info_header_.pixels_width << "\n";
        out << "\tPixels Height:\t" << bmp_image.info_header_.pixels_height << "\n";
        out << bmp_image.pixels_.size() << "\n";
        return out;
    }

private:
    FileHeader file_header_ {};
    InfoHeader info_header_ {};
    std::vector<RGBPixel> pixels_ {};

    template<std::unsigned_integral T>
        requires (!std::is_same_v<T, bool>)
    [[nodiscard]] static T readValue(std::span<const std::byte> bmp_bytes, std::size_t byte_offset) {
        T value {};
        assert(sizeof(value) + byte_offset <= bmp_bytes.size());
        std::memcpy(&value, bmp_bytes.data() + byte_offset, sizeof(value));

        if constexpr (std::endian::native == std::endian::big) {
            value = std::byteswap(value);
        } else {
            static_assert(std::endian::native == std::endian::little); // mixed endianness is not supported
        }

        return value;
    }

    enum class FileHeaderParseErrorType {
        not_enough_bytes,
        not_bmp_file,
        file_size_mismatch,
        reserved_1_incorrect,
        reserved_2_incorrect
    };

    [[nodiscard]] static std::expected<FileHeader, FileHeaderParseErrorType> parseFileHeader(std::span<const std::byte> bmp_bytes) {
        if (bmp_bytes.size() < FileHeader::file_header_byte_count) {
            return std::unexpected(FileHeaderParseErrorType::not_enough_bytes);
        }
        if (static_cast<char>(bmp_bytes[0]) != FileHeader::file_type_char_1 || static_cast<char>(bmp_bytes[1]) != FileHeader::file_type_char_2) {
            return std::unexpected(FileHeaderParseErrorType::not_bmp_file);
        }

        std::uint32_t file_size {readValue<std::uint32_t>(bmp_bytes, FileHeader::file_size_byte_offset)};
        if (static_cast<std::size_t>(file_size) != bmp_bytes.size()) {
            return std::unexpected(FileHeaderParseErrorType::file_size_mismatch);
        }

        std::uint16_t reserved_1 {readValue<std::uint16_t>(bmp_bytes, FileHeader::reserved_1_byte_offset)};
        if (reserved_1 != FileHeader::reserved_1_guaranteed_value) {
            return std::unexpected(FileHeaderParseErrorType::reserved_1_incorrect);
        }
        std::uint16_t reserved_2 {readValue<std::uint16_t>(bmp_bytes, FileHeader::reserved_2_byte_offset)};
        if (reserved_2 != FileHeader::reserved_2_guaranteed_value) {
            return std::unexpected(FileHeaderParseErrorType::reserved_2_incorrect);
        }

        std::uint32_t pixel_data_offset {readValue<std::uint32_t>(bmp_bytes, FileHeader::pixel_data_offset_byte_offset)};
        assert(pixel_data_offset == BMPImage::first_pixel_byte_offset);

        return FileHeader {
            .file_size = file_size, 
            .pixel_data_offset = pixel_data_offset
        };
    }

    enum class InfoHeaderParseErrorType {
        not_enough_bytes,
        unsupported_info_header_size,
        non_positive_width,
        zero_height,
        invalid_color_plane_count,
        unsupported_bits_per_pixel,
        unsupported_compression_method
    };

    [[nodiscard]] static std::expected<InfoHeader, InfoHeaderParseErrorType> parseInfoHeader(std::span<const std::byte> bmp_bytes) {
        if (bmp_bytes.size() < FileHeader::file_header_byte_count + InfoHeader::info_header_byte_count) {
            return std::unexpected(InfoHeaderParseErrorType::not_enough_bytes);
        }

        std::uint32_t header_size {readValue<std::uint32_t>(bmp_bytes, InfoHeader::header_size_byte_offset)};
        if (header_size != InfoHeader::header_size_allowed_value) {
            return std::unexpected(InfoHeaderParseErrorType::unsupported_info_header_size);
        }

        std::int32_t pixels_width {static_cast<std::int32_t>(readValue<std::uint32_t>(bmp_bytes, InfoHeader::pixels_width_byte_offset))};
        if (pixels_width <= 0) {
            return std::unexpected(InfoHeaderParseErrorType::non_positive_width);
        }
        std::int32_t pixels_height {static_cast<std::int32_t>(readValue<std::uint32_t>(bmp_bytes, InfoHeader::pixels_height_byte_offset))};
        if (pixels_height == 0) {
            return std::unexpected(InfoHeaderParseErrorType::zero_height);
        }

        std::uint16_t color_plane_count {readValue<std::uint16_t>(bmp_bytes, InfoHeader::color_plane_count_byte_offset)};
        if (color_plane_count != InfoHeader::color_plane_count_guaranteed_value) {
            return std::unexpected(InfoHeaderParseErrorType::invalid_color_plane_count);
        }

        std::uint16_t bits_per_pixel {readValue<std::uint16_t>(bmp_bytes, InfoHeader::bits_per_pixel_byte_offset)};
        if (bits_per_pixel != InfoHeader::bits_per_pixel_allowed_value) {
            return std::unexpected(InfoHeaderParseErrorType::unsupported_bits_per_pixel);
        }

        std::uint32_t compression_method {readValue<std::uint32_t>(bmp_bytes, InfoHeader::compression_method_byte_offset)};
        if (compression_method != InfoHeader::compression_method_allowed_value) {
            return std::unexpected(InfoHeaderParseErrorType::unsupported_compression_method);
        }

        std::uint32_t image_size {readValue<std::uint32_t>(bmp_bytes, InfoHeader::image_size_byte_offset)};
        std::uint32_t x_resolution_pixels_per_meter {readValue<std::uint32_t>(bmp_bytes, InfoHeader::x_resolution_byte_offset)};
        std::uint32_t y_resolution_pixels_per_meter {readValue<std::uint32_t>(bmp_bytes, InfoHeader::y_resolution_byte_offset)};
        std::uint32_t used_color_table_entry_count {readValue<std::uint32_t>(bmp_bytes, InfoHeader::used_color_table_entry_count_byte_offset)};
        std::uint32_t important_color_table_entry_count {readValue<std::uint32_t>(bmp_bytes, InfoHeader::important_color_table_entry_count_byte_offset)};
        
        return InfoHeader {
            .pixels_width {pixels_width},
            .pixels_height {pixels_height},
            .bits_per_pixel {bits_per_pixel},
            .compression_method {compression_method},
            .image_size {image_size},
            .x_resolution_pixels_per_meter {x_resolution_pixels_per_meter},
            .y_resolution_pixels_per_meter {y_resolution_pixels_per_meter},
            .used_color_table_entry_count {used_color_table_entry_count},
            .important_color_table_entry_count {important_color_table_entry_count}
        };
    }

    [[nodiscard]] static RGBPixel readPixel(std::span<const std::byte> bmp_bytes, std::size_t byte_offset) {
        std::uint8_t blue {readValue<std::uint8_t>(bmp_bytes, byte_offset)};
        std::uint8_t green {readValue<std::uint8_t>(bmp_bytes, byte_offset + sizeof(blue))};
        std::uint8_t red {readValue<std::uint8_t>(bmp_bytes, byte_offset + sizeof(blue) + sizeof(green))};
        return RGBPixel {
            .red {red},
            .green {green},
            .blue {blue}
        };
    }

    template <typename T>
    static T amountToNextMultiple(T value, T multiple_to_round_to) {
        assert(multiple_to_round_to >= 1);
        T result = (multiple_to_round_to - 1) - (value + multiple_to_round_to - 1) % multiple_to_round_to;
        std::cout << value << " " << result << " " << multiple_to_round_to << "\n";
        assert(0 <= static_cast<std::make_signed_t<T>>(result) && result < multiple_to_round_to);
        assert((value + result) % multiple_to_round_to == 0);
        return result;
    }

    [[nodiscard]] static std::vector<RGBPixel> readPixels(std::span<const std::byte> bmp_bytes, std::int32_t pixels_width, std::int32_t pixels_height) {
        assert(pixels_width > 0);
        assert(pixels_height > 0);
        const std::size_t total_pixel_count {static_cast<std::size_t>(pixels_width) * static_cast<std::size_t>(pixels_height)};
        std::vector<RGBPixel> result_pixels {};
        result_pixels.reserve(total_pixel_count);
        std::size_t current_byte_offset {BMPImage::first_pixel_byte_offset};
        for (int pixel_row {0}; pixel_row < pixels_height; pixel_row++) {
            for (int pixel_col {0}; pixel_col < pixels_width; pixel_col++) {
                result_pixels.push_back(readPixel(bmp_bytes, current_byte_offset));
                current_byte_offset += BMPImage::bytes_per_pixel;
            }
            const std::size_t non_pad_pixel_bytes_per_row {pixels_width * BMPImage::bytes_per_pixel};
            const std::size_t pad_pixel_bytes_per_row {amountToNextMultiple(non_pad_pixel_bytes_per_row, 
                    BMPImage::multiple_to_pad_pixel_to)};
            // assert(0 <= static_cast<std::ptrdiff_t>(pad_pixel_bytes_per_row) && 
            //         pad_pixel_bytes_per_row < BMPImage::multiple_to_pad_pixel_to);
            // assert((pad_pixel_bytes_per_row + non_pad_pixel_bytes_per_row) % BMPImage::multiple_to_pad_pixel_to == 0);
            current_byte_offset += pad_pixel_bytes_per_row;
        }
        assert(current_byte_offset == bmp_bytes.size());
        assert(result_pixels.size() == total_pixel_count);

        return result_pixels;
    }
};