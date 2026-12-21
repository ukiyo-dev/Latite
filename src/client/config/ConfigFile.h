#pragma once
#include <Windows.h>
#include <cerrno>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace configFile {
    [[nodiscard]] inline bool backup(const std::filesystem::path& path) {
        auto copy = path;
        copy += L".bak-" + std::to_wstring(std::chrono::system_clock::now().time_since_epoch().count());
        std::error_code error;
        return std::filesystem::copy_file(path, copy, std::filesystem::copy_options::none, error);
    }

    [[nodiscard]] inline errno_t replace(const std::filesystem::path& path, std::string_view data) {
        // Create the temporary file on the same volume. Never truncate the active profile.
        wchar_t temp[MAX_PATH] {};
        if (!GetTempFileNameW(path.parent_path().c_str(), L"lat", 0, temp)) return EIO;
        std::ofstream output(temp, std::ios::binary);
        output.write(data.data(), static_cast<std::streamsize>(data.size()));
        output.close();
        if (output && MoveFileExW(temp, path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return 0;
        const auto result = GetLastError() == ERROR_ACCESS_DENIED ? EACCES : EIO;
        DeleteFileW(temp);
        return result;
    }
}
