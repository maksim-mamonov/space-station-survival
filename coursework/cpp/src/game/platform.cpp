#include "platform.hpp"
#include <array>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <io.h>
#include <cstdio>
#else
#include <unistd.h>
#endif

namespace space_station
{

#ifdef _WIN32

    namespace
    {
        constexpr SHORT WINDOW_COLUMNS = 120;
        constexpr SHORT WINDOW_ROWS = 48;

        // Чтобы пульт с журналом и приказами помещался без прокрутки.
        // Окно с фиксированным размером (Windows Terminal) просто не изменится.
        void EnlargeWindow(HANDLE output)
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (GetConsoleScreenBufferInfo(output, &info) == 0)
            {
                return;
            }

            const COORD largest = GetLargestConsoleWindowSize(output);
            const SHORT columns = std::min(WINDOW_COLUMNS, largest.X);
            const SHORT rows = std::min(WINDOW_ROWS, largest.Y);
            const COORD buffer{ std::max(info.dwSize.X, columns), std::max(info.dwSize.Y, rows) };
            const SMALL_RECT window{ 0, 0, static_cast<SHORT>(columns - 1), static_cast<SHORT>(rows - 1) };
            SetConsoleScreenBufferSize(output, buffer);
            SetConsoleWindowInfo(output, TRUE, &window);
        }
    } // namespace

    void SetupConsole()
    {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);

        const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode{ 0 };
        if (GetConsoleMode(output, &mode) != 0)
        {
            SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            SetConsoleTitleW(L"Space Station Survival");
            EnlargeWindow(output);
        }
    }

    bool IsInteractive()
    {
        return _isatty(_fileno(stdout)) != 0;
    }

    std::filesystem::path GetDefaultSaveFolder()
    {
        std::array<wchar_t, MAX_PATH> folder{};
        const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", folder.data(), MAX_PATH);
        const bool isFound = length > 0 && length < MAX_PATH;
        return (isFound ? std::filesystem::path{ folder.data() } : std::filesystem::temp_directory_path())
            / "SpaceStationSurvivalCpp";
    }

#else

    void SetupConsole()
    {
    }

    bool IsInteractive()
    {
        return isatty(STDOUT_FILENO) != 0;
    }

    std::filesystem::path GetDefaultSaveFolder()
    {
        const char* const home = std::getenv("HOME");
        return (home != nullptr ? std::filesystem::path{ home } / ".local/share"
                                : std::filesystem::temp_directory_path())
            / "SpaceStationSurvivalCpp";
    }

#endif

    std::string GetCurrentDateText()
    {
        const std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        std::array<char, 32> text{};
        const std::size_t length = std::strftime(text.data(), text.size(), "%d.%m.%Y %H:%M", &local);
        return { text.data(), length };
    }

} // namespace space_station
