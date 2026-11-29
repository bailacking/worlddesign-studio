#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <iostream>
#endif

#include "expedition.hpp"
#include "platform_project.hpp"
#include "player_view.hpp"
#include "project_export.hpp"

namespace {

namespace fs = std::filesystem;
using wds::expedition::Expedition;

int expedition_slot(std::string_view argument, std::string_view prefix) {
  if (argument.size() != prefix.size() + 1) return 0;
  const auto digit = argument.back();
  return digit >= '1' && digit <= '3' ? digit - '0' : 0;
}

std::string save_name(int slot) {
  if (slot == 1) return "expedition.save.json";
  return "expedition.slot-" + std::to_string(slot) + ".json";
}

#ifdef _WIN32
using Lock = HANDLE;
const auto no_lock = INVALID_HANDLE_VALUE;

Lock lock_slot(const fs::path& path) {
  return CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                     FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
}

void unlock_slot(Lock lock) {
  if (lock != no_lock) CloseHandle(lock);
}
#else
using Lock = int;
constexpr Lock no_lock = -1;

Lock lock_slot(const fs::path& path) {
  const auto handle =
      open(path.c_str(), O_CREAT | O_RDWR | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, S_IRUSR | S_IWUSR);
  if (handle == no_lock) return no_lock;
  struct stat info{};
  if (fstat(handle, &info) == 0 && S_ISREG(info.st_mode) && flock(handle, LOCK_EX | LOCK_NB) == 0)
    return handle;
  close(handle);
  return no_lock;
}

void unlock_slot(Lock lock) {
  if (lock != no_lock) close(lock);
}
#endif

class SaveSlots {
 public:
  SaveSlots(const fs::path& folder, const Expedition& initial)
      : folder_(folder), initial_(initial) {}
  SaveSlots(const SaveSlots&) = delete;
  SaveSlots& operator=(const SaveSlots&) = delete;

  ~SaveSlots() { unlock_slot(lock_); }

  std::string select(int slot, Expedition& run, fs::path& save) {
    if (slot == active_) return {};
    const auto guard = folder_ / (slot == 1 ? ".expedition.lock"
                                            : ".expedition.slot-" + std::to_string(slot) + ".lock");
    auto next = folder_ / save_name(slot);
    auto candidate = initial_;
    const auto pending = lock_slot(guard);
    if (pending == no_lock) return "The selected save slot is unavailable.";
    std::error_code error;
    const bool exists = fs::exists(next, error);
    if (error || (exists && !wds::expedition::restore(candidate, next))) {
      unlock_slot(pending);
      return "Could not read the selected save slot.";
    }
    unlock_slot(lock_);
    lock_ = pending;
    active_ = slot;
    run = std::move(candidate);
    save = std::move(next);
    return {};
  }

 private:
  fs::path folder_;
  Expedition initial_;
  int active_ = 0;
  Lock lock_ = no_lock;
};

int play_package(std::string_view option) {
  using namespace wds::platform;
  using wds::player::ExpeditionWindow;
  const bool check_only = option == "--check";
  const bool smoke = option == "--expedition-smoke";
  const bool input_smoke = option == "--expedition-input-smoke";
  const bool check_save = option.starts_with("--check-save=");
  const bool check_switch = option == "--check-slot-switch";
  const bool choose_save = option.starts_with("--slot=");
  const auto slot = check_save    ? expedition_slot(option, "--check-save=")
                    : choose_save ? expedition_slot(option, "--slot=")
                                  : 1;
  const bool quiet = check_only || smoke || input_smoke || check_save || check_switch;
  const auto failure = [quiet](std::string message) {
    if (!quiet) {
#ifdef _WIN32
      const int length = MultiByteToWideChar(CP_UTF8, 0, message.c_str(), -1, nullptr, 0);
      std::wstring text(static_cast<std::size_t>(length), L'\0');
      MultiByteToWideChar(CP_UTF8, 0, message.c_str(), -1, text.data(), length);
      MessageBoxW(nullptr, text.c_str(), L"WDS Game", MB_ICONERROR | MB_OK);
#else
      std::cerr << message << '\n';
#endif
    }
    return 1;
  };
  if (slot == 0) {
    failure("Save slots are numbered from 1 to 3.");
    return 2;
  }
  const auto folder = executable_directory();
  if (folder.empty()) return failure("Could not locate the exported game.");
  const auto verified = verify_release(folder);
  if (!verified.revision)
    return failure("The exported game is incomplete or has changed.\n\n" +
                   export_result_json(verified));
  auto scene = start_scene(folder / "game", *verified.revision, true);
  if (!scene.session && !scene.voxel_scene)
    return failure("Could not load the game scene.\n\n" + scene_result_json(scene));
  auto journey = wds::expedition::load(folder / "game", *verified.revision);
  if (journey.code != "ok" && journey.code != "no_expedition")
    return failure("Could not load expedition: " + journey.location);
  if (check_only) return 0;
  if (smoke)
    return journey.expedition && wds::player::play_expedition(*journey.expedition, journey.icons,
                                                              {}, ExpeditionWindow::render_smoke)
               ? 0
               : 1;
  if ((check_save || choose_save || check_switch || input_smoke) && !journey.expedition)
    return failure("This game has no expedition saves.");
  if (journey.expedition) {
    auto save = folder / save_name(slot);
    if (check_save) {
      std::error_code error;
      if (!std::filesystem::exists(save, error)) return error ? 1 : 2;
      return wds::expedition::restore(*journey.expedition, save) ? 0 : 1;
    }
    auto& run = *journey.expedition;
    SaveSlots slots(folder, run);
    if (auto error = slots.select(slot, run, save); !error.empty())
      return failure(std::move(error));
    if (check_switch) {
      for (const int target : {2, 3, 1}) {
        if (auto error = slots.select(target, run, save); !error.empty())
          return failure(std::move(error));
      }
      return 0;
    }
    const auto select = [&](int target, Expedition& expedition, fs::path& destination) {
      return slots.select(target, expedition, destination);
    };
    const auto window = input_smoke ? ExpeditionWindow::input_smoke : ExpeditionWindow::interactive;
    const bool played =
        wds::player::play_expedition(run, journey.icons, std::move(save), window, {slot, select});
    return played ? 0 : failure("Could not open the expedition graphics.");
  }
  const bool played = scene.voxel_scene ? wds::player::play_voxel(*scene.voxel_scene, nullptr)
                                        : wds::player::play_scene(*scene.session, nullptr);
  if (!played) return failure("Could not start graphics. The game requires OpenGL 3.3.");
  return 0;
}

}  // namespace

#ifdef _WIN32
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
  std::string option;
  for (const auto character : std::wstring_view(arguments))
    option.push_back(character <= 127 ? static_cast<char>(character) : '?');
  return play_package(option);
}
#else
int main(int argc, char** argv) { return play_package(argc > 1 ? argv[1] : ""); }
#endif
