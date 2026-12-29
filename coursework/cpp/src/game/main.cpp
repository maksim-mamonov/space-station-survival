#include "game.hpp"
#include "platform.hpp"
#include "terminal.hpp"
#include <charconv>
#include <cstdint>
#include <exception>
#include <span>
#include <string_view>

namespace
{
    constexpr std::uint64_t DEFAULT_DEMO_SEED = 7;

    std::uint64_t ParseSeed(std::string_view text)
    {
        std::uint64_t seed{ 0 };
        const auto [last, error] = std::from_chars(text.data(), text.data() + text.size(), seed);
        return error == std::errc{} && last == text.data() + text.size() ? seed : DEFAULT_DEMO_SEED;
    }
}

// Без аргументов — игра; «--demo [число]» — показательная партия с этим зерном случайности
int main(int argc, char* argv[])
{
    using namespace space_station;

    const Terminal terminal{};
    try
    {
        const std::span arguments{ argv, static_cast<std::size_t>(argc) };
        Game game{ terminal, GameStorage{ GetDefaultSaveFolder() } };
        if (arguments.size() > 1 && std::string_view{ arguments[1] } == "--demo")
        {
            game.PlayDemo(arguments.size() > 2 ? ParseSeed(arguments[2]) : DEFAULT_DEMO_SEED);
            return 0;
        }

        game.ShowMainMenu();
        return 0;
    }
    catch (const InputClosed&)
    {
        terminal.Line("\n  Ввод закрыт, игра завершена.");
        return 0;
    }
    catch (const std::exception& error)
    {
        terminal.Error(error.what());
        return 1;
    }
}
