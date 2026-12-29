using System.Text;

namespace SpaceStationSurvival;

/// <summary>Ввод закончился (закрыто окно или конец файла при перенаправлении).</summary>
public sealed class InputClosedException : Exception
{
}

/// <summary>Цветной вывод и чтение выбора. Единственный класс, который обращается к консоли напрямую.</summary>
public sealed class Terminal
{
    private const int Width = 92;
    private const int BarLength = 12;
    private const int WindowColumns = 120;
    private const int WindowRows = 48;

    public Terminal()
    {
        Console.OutputEncoding = Encoding.UTF8;
        Console.InputEncoding = Encoding.UTF8;
        if (!Console.IsOutputRedirected)
        {
            Console.Title = "Space Station Survival";
            EnlargeWindow();
        }
    }

    public void Clear()
    {
        if (Console.IsOutputRedirected)
        {
            Console.WriteLine();
            return;
        }

        Console.Clear();
    }

    public void Write(string text, ConsoleColor color = ConsoleColor.Gray)
    {
        Console.ForegroundColor = color;
        Console.Write(text);
        Console.ResetColor();
    }

    public void Line(string text = "", ConsoleColor color = ConsoleColor.Gray)
    {
        Write(text, color);
        Console.WriteLine();
    }

    public void Title(string text)
    {
        string head = $"═══ {text} ";
        Line(head + new string('═', Math.Max(3, Width - head.Length)), ConsoleColor.Cyan);
    }

    public void Section(string text) => Line($"\n{text}", ConsoleColor.White);

    public void Bar(int value, int max)
    {
        int filled = max == 0 ? 0 : (int)Math.Ceiling(value * (double)BarLength / max);
        ConsoleColor color = (value * 100 / Math.Max(1, max)) switch
        {
            < 30 => ConsoleColor.Red,
            < 60 => ConsoleColor.Yellow,
            _ => ConsoleColor.Green,
        };
        Write(new string('■', filled), color);
        Write(new string('·', BarLength - filled), ConsoleColor.DarkGray);
    }

    public void MenuItem(int number, string text, string? blockReason = null)
    {
        bool available = blockReason is null;
        Write($"  {number,2}. ", available ? ConsoleColor.Yellow : ConsoleColor.DarkGray);
        Line(available ? text : $"{text} — {blockReason}", available ? ConsoleColor.Gray : ConsoleColor.DarkGray);
    }

    public void Error(string text) => Line($"  Нельзя: {text}.", ConsoleColor.Red);

    /// <summary>Спрашивает, пока не введут число из диапазона.</summary>
    public int ReadNumber(int min, int max)
    {
        while (true)
        {
            Write($"\n  Ваш выбор ({min}–{max}): ", ConsoleColor.White);
            string input = Console.ReadLine() ?? throw new InputClosedException();
            if (int.TryParse(input.Trim(), out int number) && number >= min && number <= max)
            {
                return number;
            }

            Line($"  Введите число от {min} до {max}.", ConsoleColor.Red);
        }
    }

    public void Pause()
    {
        Write("\n  Enter — продолжить ", ConsoleColor.DarkGray);
        if (Console.ReadLine() is null)
        {
            throw new InputClosedException();
        }
    }

    /// <summary>Чтобы пульт с журналом и приказами помещался без прокрутки. Не получилось — играть можно и так.</summary>
    private static void EnlargeWindow()
    {
        if (!OperatingSystem.IsWindows())
        {
            return;
        }

        try
        {
            Console.SetWindowSize(
                Math.Max(Console.WindowWidth, Math.Min(WindowColumns, Console.LargestWindowWidth)),
                Math.Max(Console.WindowHeight, Math.Min(WindowRows, Console.LargestWindowHeight)));
        }
        catch (Exception error) when (error is IOException or ArgumentException or PlatformNotSupportedException)
        {
            // Окно с фиксированным размером, например Windows Terminal
        }
    }
}
