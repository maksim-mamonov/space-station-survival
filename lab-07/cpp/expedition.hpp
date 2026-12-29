#pragma once

#include "supplies.hpp"
#include <array>
#include <cstddef>
#include <map>
#include <span>
#include <string>

namespace space_station
{

    // Куда можно отправить экспедицию
    enum class Zone
    {
        eWreckage,
        eCargoContainer,
        eAsteroid,
    };

    inline constexpr std::size_t ZONE_COUNT = 3;

    // std::array: зон всегда три, номер зоны — индекс.
    // Размер известен при компиляции, доступ по номеру мгновенный, динамической памяти нет.
    [[nodiscard]] const std::array<Supplies, ZONE_COUNT>& ZoneLoot();

    [[nodiscard]] const Supplies& LootOf(Zone zone);

    // std::span: одна функция для std::array, std::vector и любой их части.
    // Ничего не копирует и ничем не владеет.
    [[nodiscard]] Supplies TotalSupplies(std::span<const Supplies> amounts);

    // Журнал добычи: кто сколько принёс со всех своих вылазок.
    // std::map: нужны поиск по имени и обход по алфавиту — оба действия у дерева быстрые.
    class LootLog
    {
    private:
        std::map<std::string, Supplies> m_byName{};

    public:
        void Add(const std::string& name, const Supplies& loot);

        // Только проверка: в отличие от operator[], не создаёт запись
        [[nodiscard]] bool Contains(const std::string& name) const;

        [[nodiscard]] const std::map<std::string, Supplies>& GetRecords() const
        {
            return m_byName;
        }
    };

} // namespace space_station
