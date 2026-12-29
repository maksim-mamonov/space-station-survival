namespace SpaceStationSurvival;

public enum EntryKind
{
    Info,
    Good,
    Warning,
    Danger,
}

public record JournalEntry(int Day, EntryKind Kind, string Text);

/// <summary>
/// Бортовой журнал. Правила игры пишут сюда, а не в консоль, поэтому не зависят от интерфейса:
/// он сам читает новые записи.
/// </summary>
public class Journal
{
    private readonly List<JournalEntry> _entries = new();

    public IReadOnlyList<JournalEntry> Entries => _entries;

    public int CurrentDay { get; set; }

    public void Info(string text) => Add(EntryKind.Info, text);

    public void Good(string text) => Add(EntryKind.Good, text);

    public void Warning(string text) => Add(EntryKind.Warning, text);

    public void Danger(string text) => Add(EntryKind.Danger, text);

    /// <summary>Восстановление из сохранения.</summary>
    public void Restore(IEnumerable<JournalEntry> entries)
    {
        _entries.Clear();
        _entries.AddRange(entries);
    }

    private void Add(EntryKind kind, string text) => _entries.Add(new JournalEntry(CurrentDay, kind, text));
}
