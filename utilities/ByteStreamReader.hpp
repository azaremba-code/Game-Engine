#pragma once

template<std::unsigned_integral T>
    requires (!std::is_same_v<T, bool>)
[[nodiscard]] T readValue(std::span<const std::byte> bytes, std::size_t byte_offset) {
    T value {};
    assert(sizeof(value) + byte_offset <= bytes.size());
    std::memcpy(&value, bytes.data() + byte_offset, sizeof(value));

    if constexpr (std::endian::native == std::endian::big) {
        value = std::byteswap(value);
    } else {
        static_assert(std::endian::native == std::endian::little); // mixed endianness is not supported
    }

    return value;
}