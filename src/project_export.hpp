#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace wds::platform {

#if defined(_WIN32)
inline constexpr std::string_view native_export_target = "windows-x64";
inline constexpr char native_player_name[] = "Play.exe";
#elif defined(WDS_POSIX_EXPORT)
#if defined(__APPLE__)
inline constexpr std::string_view native_export_target = "macos-arm64";
#else
inline constexpr std::string_view native_export_target = "linux-x64";
#endif
inline constexpr char native_player_name[] = "Play";
#else
inline constexpr std::string_view native_export_target{};
inline constexpr char native_player_name[] = "";
#endif

struct ExportResult {
  std::string code;
  std::string location{};
  std::optional<std::uint64_t> revision{};
  std::string destination{};
  std::size_t resources = 0;
};

ExportResult export_project(const std::filesystem::path& project, std::uint64_t revision,
                            std::string_view target, const std::filesystem::path& destination);
std::string export_result_json(const ExportResult& result);

#if defined(_WIN32) || defined(WDS_POSIX_EXPORT)
std::filesystem::path executable_directory();
ExportResult verify_release(const std::filesystem::path& package);
#endif

}  // namespace wds::platform
