#include "terminal.hpp"
#include "platform.hpp"
#include <algorithm>
#include <charconv>
#include <format>
#include <iostream>

namespace space_station
{

    namespace
    {
        constexpr int WIDTH = 92;
        constexpr int BAR_LENGTH = 12;

        // Символы UTF-8: байты вида 10xxxxxx — продолжение предыдущего символа
        int CountSymbols(std::string_view text)
        {
            return static_cast<int>(std::ranges::count_if(
                text, [](char byte) { return (static_cast<unsigned char>(byte) & 0xC0U) != 0x80U; }));
        }

        std::string Repeat(std::string_view symbol, int count)
        {
            std::string text{};
            for (int i{ 0 }; i < count; ++i)
            {
                text += symbol;
            }
            return text;
        }

        std::string_view Trim(std::string_view text)
        {
            const auto first = text.find_first_not_of(" \t\r");
            if (first == std::string_view::npos)
            {
                return {};
            }
            return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
        }
    } // namespace

    std::string PadRight(std::string_view text, int width)
    {
        return std::string{ text } + std::string(static_cast<std::size_t>(std::max(0, width - CountSymbols(text))), ' ');
    }

    std::string PadLeft(int number, int width)
    {
        return std::format("{:>{}}", number, width);
    }

    Terminal::Terminal()
        : m_isInteractive{ space_station::IsInteractive() }
    {
        SetupConsole();
    }

    void Terminal::Clear() const
    {
        // Очистить экран и историю прокрутки, курсор — в левый верхний угол
        std::cout << (m_isInteractive ? "\x1b[2J\x1b[3J\x1b[H" : "\n");
    }

    void Terminal::Write(std::string_view text, Color color) const
    {
        if (m_isInteractive)
        {
            std::cout << "\x1b[" << static_cast<int>(color) << 'm' << text << "\x1b[0m";
        }
        else
        {
            std::cout << text;
        }
    }

    void Terminal::Line(std::string_view text, Color color) const
    {
        Write(text, color);
        std::cout << '\n';
    }

    void Terminal::Title(std::string_view text) const
    {
        const std::string head = std::format("═══ {} ", text);
        Line(head + Repeat("═", std::max(3, WIDTH - CountSymbols(head))), Color::eCyan);
    }

    void Terminal::Section(std::string_view text) const
    {
        Line(std::format("\n{}", text), Color::eWhite);
    }

    void Terminal::Bar(int value, int max) const
    {
        // Деление с округлением вверх: пока что-то осталось, видна хотя бы одна клетка
        const int filled = max == 0 ? 0 : (value * BAR_LENGTH + max - 1) / max;
        const int percent = value * 100 / std::max(1, max);
        const Color color = percent < 30 ? Color::eRed : percent < 60 ? Color::eYellow : Color::eGreen;
        Write(Repeat("■", filled), color);
        Write(Repeat("·", BAR_LENGTH - filled), Color::eDarkGray);
    }

    void Terminal::MenuItem(int number, std::string_view text, const std::optional<std::string>& blockReason) const
    {
        Write(std::format("  {:>2}. ", number), blockReason ? Color::eDarkGray : Color::eYellow);
        Line(blockReason ? std::format("{} — {}", text, *blockReason) : std::string{ text },
            blockReason ? Color::eDarkGray : Color::eGray);
    }

    void Terminal::Error(std::string_view text) const
    {
        Line(std::format("  Нельзя: {}.", text), Color::eRed);
    }

    int Terminal::ReadNumber(int min, int max) const
    {
        while (true)
        {
            Write(std::format("\n  Ваш выбор ({}–{}): ", min, max), Color::eWhite);
            const std::string input = ReadLine();
            const std::string_view text = Trim(input);
            int number{ 0 };
            const auto [last, error] = std::from_chars(text.data(), text.data() + text.size(), number);
            if (error == std::errc{} && last == text.data() + text.size() && number >= min && number <= max)
            {
                return number;
            }

            Line(std::format("  Введите число от {} до {}.", min, max), Color::eRed);
        }
    }

    void Terminal::Pause() const
    {
        Write("\n  Enter — продолжить ", Color::eDarkGray);
        static_cast<void>(ReadLine());
    }

    std::string Terminal::ReadLine() const
    {
        std::cout.flush();
        std::string line{};
        if (!std::getline(std::cin, line))
        {
            throw InputClosed{};
        }
        return line;
    }

} // namespace space_station
