#pragma once

#include <filesystem>
#include <string>

namespace space_station
{

    // Всё, что зависит от операционной системы, собрано здесь: остальной код от неё не зависит.

    // UTF-8, цветной вывод и размер окна
    void SetupConsole();

    // false, если вывод перенаправлен в файл: тогда без цвета и очистки экрана
    [[nodiscard]] bool IsInteractive();

    [[nodiscard]] std::filesystem::path GetDefaultSaveFolder();

    // Местное время: «29.12.2026 18:05»
    [[nodiscard]] std::string GetCurrentDateText();

} // namespace space_station
