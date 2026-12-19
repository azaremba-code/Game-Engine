#pragma once

#include <vector>
#include <fstream>
#include <filesystem>
#include <expected>
#include <optional>
#include <cassert>

enum class FileParseError {
    path_does_not_exist,
    cannot_open_file,
    unable_to_read_size
};

[[nodiscard]] std::expected<std::vector<std::byte>, FileParseError> getFileBytes(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        return std::unexpected(FileParseError::path_does_not_exist);
    }

    std::ifstream file {path, std::ios::binary | std::ios::in};
    if (file.bad()) {
        return std::unexpected(FileParseError::cannot_open_file);
    }

    const std::optional<std::uintmax_t> fileByteCount {[&path] () -> std::optional<std::uintmax_t> {
        try {
            return std::filesystem::file_size(path);
        } catch (std::filesystem::filesystem_error& e) {
            return std::nullopt;
        }
    }()};

    if (!fileByteCount) {
        return std::unexpected(FileParseError::unable_to_read_size);
    }

    std::vector<std::byte> bytes (fileByteCount.value());
    file.read(reinterpret_cast<char*>(bytes.data()), fileByteCount.value());
    return bytes;
}