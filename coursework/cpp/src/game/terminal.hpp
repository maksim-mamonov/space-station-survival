#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace space_station
{

    // Ввод закончился: закрыто окно или конец файла при перенаправлении
    class InputClosed : public std::runtime_error
    {
    public:
        InputClosed()
            : std::runtime_error{ "ввод закрыт" }
        {
        }
    };

    // Номера цветов ANSI
    enum class Color
    {
        eGray = 37,
        eDarkGray = 90,
        eRed = 91,
        eGreen = 92,
        eYellow = 93,
        eCyan = 96,
        eWhite = 97,
    };

    // Дополняет пробелами до ширины width. Считает символы, а не байты: в UTF-8 буква «я» — два байта.
    [[nodiscard]] std::string PadRight(std::string_view text, int width);
    [[nodiscard]] std::string PadLeft(int number, int width);

    // Цветной вывод и чтение выбора. Единственный класс, который обращается к консоли напрямую.
    class Terminal
    {
    private:
        bool m_isInteractive{ false };

    public:
        Terminal();

        [[nodiscard]] bool IsInteractive() const
        {
            return m_isInteractive;
        }

        void Clear() const;
        void Write(std::string_view text, Color color = Color::eGray) const;
        void Line(std::string_view text = "", Color color = Color::eGray) const;
        void Title(std::string_view text) const;
        void Section(std::string_view text) const;
        void Bar(int value, int max) const;
        void MenuItem(int number, std::string_view text, const std::optional<std::string>& blockReason = {}) const;
        void Error(std::string_view text) const;

        // Спрашивает, пока не введут число из диапазона
        [[nodiscard]] int ReadNumber(int min, int max) const;
        void Pause() const;

    private:
        [[nodiscard]] std::string ReadLine() const;
    };

} // namespace space_station
