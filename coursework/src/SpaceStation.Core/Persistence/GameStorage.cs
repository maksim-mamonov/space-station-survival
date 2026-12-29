using System.Text.Encodings.Web;
using System.Text.Json;
using System.Text.Json.Serialization;
using System.Text.Unicode;

namespace SpaceStationSurvival;

public sealed record ModuleData(string Serial, int Durability, bool IsDestroyed, bool IsActive);

public sealed record SurvivorData(
    string Name, Profession Profession, int MaxHealth, int Health, Status Status, string? WorksIn);

/// <summary>Снимок партии. Отдельные записи, чтобы формат файла не зависел от устройства классов игры.</summary>
public sealed record SaveData(
    int Version,
    string Difficulty,
    string StationName,
    int Day,
    int NextRescueDay,
    ulong RandomState,
    bool IsEmergencyRation,
    Supplies Stock,
    List<ModuleData> Modules,
    List<SurvivorData> Crew,
    List<JournalEntry> Journal);

public sealed record ScoreRecord(DateTime Date, string Difficulty, int Days, Outcome Outcome, int Survivors, int Score);

/// <summary>Партия ↔ снимок.</summary>
public static class SaveMapper
{
    private const int CurrentVersion = 1;

    public static SaveData ToData(GameSession session, GameRandom random)
    {
        if (session.Phase != Phase.Planning)
        {
            throw new StationException("сохраниться можно, только когда рядом нет корабля");
        }

        SpaceStation station = session.Station;
        return new SaveData(
            CurrentVersion, session.Difficulty.Name, station.Name, session.Day, session.NextRescueDay, random.State,
            station.RationPolicy is EmergencyRation, station.Stock,
            station.Modules.Select(module => new ModuleData(module.Serial, module.Durability, module.IsDestroyed,
                module is IActivatable { IsActive: true })).ToList(),
            station.Crew.Select(survivor => new SurvivorData(survivor.Name, survivor.Profession, survivor.MaxHealth,
                survivor.Health, survivor.Status, (survivor.Assignment as WorkIn)?.Module.Serial)).ToList(),
            session.Journal.Entries.ToList());
    }

    /// <summary>Недопустимые значения в файле (например, здоровье больше максимума) — тоже ошибка сохранения.</summary>
    public static (GameSession Session, GameRandom Random) FromData(SaveData data, Journal journal)
    {
        try
        {
            return Restore(data, journal);
        }
        catch (ArgumentException error)
        {
            throw new StationException($"сохранение повреждено: {error.Message}");
        }
    }

    private static (GameSession Session, GameRandom Random) Restore(SaveData data, Journal journal)
    {
        if (data.Version != CurrentVersion)
        {
            throw new StationException($"неизвестная версия сохранения: {data.Version}");
        }

        Difficulty difficulty = Difficulty.All.FirstOrDefault(item => item.Name == data.Difficulty)
            ?? throw new StationException($"неизвестная сложность «{data.Difficulty}»");

        data.Stock.EnsureCovers(default); // отрицательных запасов не бывает
        List<BaseModule> modules = StationFactory.CreateModules();
        foreach (BaseModule module in modules)
        {
            ModuleData saved = data.Modules.FirstOrDefault(item => item.Serial == module.Serial)
                ?? throw new StationException($"в сохранении нет отсека {module.Serial}");
            module.RestoreState(saved.Durability, saved.IsDestroyed, saved.IsActive);
        }

        List<Survivor> crew = data.Crew
            .Select(item => new Survivor(item.Name, item.Profession, item.MaxHealth, item.Health, item.Status))
            .ToList();
        var station = new SpaceStation(data.StationName, modules, crew, data.Stock);
        if (data.IsEmergencyRation)
        {
            station.RationPolicy = new EmergencyRation();
        }

        foreach ((Survivor survivor, SurvivorData saved) in crew.Zip(data.Crew))
        {
            BaseModule? module = modules.Find(item => item.Serial == saved.WorksIn);
            if (module is null)
            {
                continue;
            }

            // Отсек могли разрушить уже после назначения: тогда выживший остаётся без задания
            var work = new WorkIn(module);
            if (station.WhyCannotAssign(survivor, work) is null)
            {
                station.Assign(survivor, work);
            }
        }

        var random = new GameRandom(data.RandomState);
        var session = new GameSession(station, difficulty, random, journal);
        session.RestoreProgress(data.Day, data.NextRescueDay);
        journal.Restore(data.Journal);
        return (session, random);
    }
}

/// <summary>Хранит сохранение и таблицу рекордов в JSON-файлах.</summary>
public class GameStorage
{
    private const int MaxRecords = 10;

    private static readonly JsonSerializerOptions Options = new()
    {
        WriteIndented = true,
        IgnoreReadOnlyProperties = true, // вычисляемые свойства в файле не нужны
        Encoder = JavaScriptEncoder.Create(UnicodeRanges.All), // кириллица без \uXXXX
        Converters = { new JsonStringEnumConverter() },
        RespectNullableAnnotations = true, // файл без нужных полей не превратится в null внутри игры
        RespectRequiredConstructorParameters = true,
    };

    private readonly string _savePath;
    private readonly string _recordsPath;

    public GameStorage(string folder)
    {
        Directory.CreateDirectory(folder);
        _savePath = Path.Combine(folder, "save.json");
        _recordsPath = Path.Combine(folder, "records.json");
    }

    public static string DefaultFolder => Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "SpaceStationSurvival");

    public bool HasSave => File.Exists(_savePath);

    public void Save(SaveData data) => Write(_savePath, data);

    /// <summary>Повреждённый файл — ошибка для игрока, а не аварийное завершение.</summary>
    public SaveData Load() => Read<SaveData>(_savePath) ?? throw new StationException("сохранение пустое");

    public void DeleteSave() => File.Delete(_savePath);

    public List<ScoreRecord> LoadRecords() =>
        File.Exists(_recordsPath) ? Read<List<ScoreRecord>>(_recordsPath) ?? new List<ScoreRecord>() : new List<ScoreRecord>();

    public void AddRecord(ScoreRecord record)
    {
        List<ScoreRecord> best = LoadRecords().Append(record)
            .OrderByDescending(item => item.Score).Take(MaxRecords).ToList();
        Write(_recordsPath, best);
    }

    /// <summary>Сначала временный файл, затем замена: сбой при записи не испортит прежнее сохранение.</summary>
    private static void Write<T>(string path, T data)
    {
        string temporary = path + ".tmp";
        File.WriteAllText(temporary, JsonSerializer.Serialize(data, Options));
        File.Move(temporary, path, overwrite: true);
    }

    private static T? Read<T>(string path)
    {
        try
        {
            return JsonSerializer.Deserialize<T>(File.ReadAllText(path), Options);
        }
        catch (Exception error) when (error is JsonException or IOException or UnauthorizedAccessException)
        {
            throw new StationException($"не удалось прочитать файл {Path.GetFileName(path)}: {error.Message}");
        }
    }
}
