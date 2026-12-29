#pragma once

#include <string>
#include <utility>
#include <vector>

namespace space_station
{

    enum class EntryKind
    {
        eInfo,
        eGood,
        eWarning,
        eDanger,
    };

    struct JournalEntry
    {
        int day{ 0 };
        EntryKind kind{ EntryKind::eInfo };
        std::string text{};
    };

    // Бортовой журнал. Правила игры пишут сюда, а не в консоль, поэтому не зависят от интерфейса:
    // он сам читает новые записи.
    class Journal
    {
    private:
        std::vector<JournalEntry> m_entries{};
        int m_currentDay{ 0 };

    public:
        [[nodiscard]] const std::vector<JournalEntry>& GetEntries() const
        {
            return m_entries;
        }

        void SetCurrentDay(int day)
        {
            m_currentDay = day;
        }

        void Info(std::string text)
        {
            Add(EntryKind::eInfo, std::move(text));
        }

        void Good(std::string text)
        {
            Add(EntryKind::eGood, std::move(text));
        }

        void Warning(std::string text)
        {
            Add(EntryKind::eWarning, std::move(text));
        }

        void Danger(std::string text)
        {
            Add(EntryKind::eDanger, std::move(text));
        }

        // Восстановление из сохранения
        void Restore(std::vector<JournalEntry> entries)
        {
            m_entries = std::move(entries);
        }

    private:
        void Add(EntryKind kind, std::string text)
        {
            m_entries.push_back({ m_currentDay, kind, std::move(text) });
        }
    };

} // namespace space_station
