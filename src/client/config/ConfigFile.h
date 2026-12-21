#pragma once
#include <Windows.h>
#include <cerrno>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>

namespace configFile {
    [[nodiscard]] inline errno_t read(const std::filesystem::path& path, std::optional<std::string>& bytes) {
        bytes.reset();
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) return errno == ENOENT ? 0 : EIO;
        const auto size = input.tellg();
        if (size < 0 || !input.seekg(0)) return EIO;
        auto& data = bytes.emplace(static_cast<size_t>(size), '\0');
        if (!input.read(data.data(), static_cast<std::streamsize>(data.size()))) return EIO;
        return 0;
    }

    [[nodiscard]] inline bool backup(const std::filesystem::path& path) {
        auto copy = path;
        copy += L".bak-" + std::to_wstring(std::chrono::system_clock::now().time_since_epoch().count());
        std::error_code error;
        return std::filesystem::copy_file(path, copy, std::filesystem::copy_options::none, error);
    }

    [[nodiscard]] inline errno_t write(const std::filesystem::path& path, std::string_view data, bool overwrite) {
        // Create the temporary file on the same volume. Never truncate the active profile.
        wchar_t temp[MAX_PATH] {};
        if (!GetTempFileNameW(path.parent_path().c_str(), L"lat", 0, temp)) return EIO;
        std::ofstream output(temp, std::ios::binary);
        output.write(data.data(), static_cast<std::streamsize>(data.size()));
        output.close();
        const DWORD flags = MOVEFILE_WRITE_THROUGH | (overwrite ? MOVEFILE_REPLACE_EXISTING : 0);
        if (output && MoveFileExW(temp, path.c_str(), flags)) return 0;
        const auto result = GetLastError() == ERROR_ACCESS_DENIED ? EACCES : EIO;
        DeleteFileW(temp);
        return result;
    }

    [[nodiscard]] inline bool backupBeforeUpgrade(std::filesystem::path path, std::string_view original) {
        path += L".bak-before-26.70.2";
        std::error_code ec;
        if (std::filesystem::is_regular_file(path, ec)) return true;
        return write(path, original, false) == 0;
    }
}
