#include "Console.hpp"
#include "Money.hpp"

#include <algorithm>
#include <iostream>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

bool colors = false;

std::size_t width(const std::string& text) {
    return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }));
}

std::string pad(const std::string& text, std::size_t size) {
    return text + std::string(size - std::min(size, width(text)), ' ');
}

std::string repeat(const std::string& unit, std::size_t count) {
    std::string result;
    for (std::size_t i = 0; i < count; ++i) result += unit;
    return result;
}

std::string border(const std::vector<std::size_t>& sizes, const std::string& left,
                   const std::string& middle, const std::string& right) {
    std::string line = left;
    for (std::size_t i = 0; i < sizes.size(); ++i) {
        line += repeat("─", sizes[i] + 2);
        line += i + 1 < sizes.size() ? middle : right;
    }
    return line;
}

}

namespace console {

void init() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    colors = _isatty(_fileno(stdout)) && GetConsoleMode(output, &mode)
             && SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    colors = isatty(STDOUT_FILENO);
#endif
}

void clear() {
    if (colors) std::cout << "\033[2J\033[H";
}

std::string paint(const std::string& text, Tone tone) {
    if (!colors || tone == Tone::Plain) return text;
    const char* code = "";
    switch (tone) {
        case Tone::Accent: code = "\033[1;36m"; break;
        case Tone::Success: code = "\033[32m"; break;
        case Tone::Warning: code = "\033[33m"; break;
        case Tone::Danger: code = "\033[31m"; break;
        case Tone::Muted: code = "\033[90m"; break;
        case Tone::Plain: break;
    }
    return code + text + "\033[0m";
}

void header(const std::string& title) {
    const std::size_t inner = 46;
    std::cout << '\n'
              << paint("╭" + repeat("─", inner) + "╮", Tone::Accent) << '\n'
              << paint("│  " + pad(title, inner - 2) + "│", Tone::Accent) << '\n'
              << paint("╰" + repeat("─", inner) + "╯", Tone::Accent) << '\n';
}

void table(const std::vector<std::string>& headers,
           const std::vector<std::vector<std::string>>& rows,
           const std::vector<Tone>& tones) {
    std::vector<std::size_t> sizes;
    for (const auto& title : headers) sizes.push_back(width(title));
    for (const auto& row : rows) {
        for (std::size_t i = 0; i < row.size(); ++i) sizes[i] = std::max(sizes[i], width(row[i]));
    }

    const auto print = [&](const std::vector<std::string>& cells, Tone tone) {
        std::cout << "│";
        for (std::size_t i = 0; i < cells.size(); ++i) {
            std::cout << ' ' << paint(pad(cells[i], sizes[i]), tone) << " │";
        }
        std::cout << '\n';
    };

    std::cout << border(sizes, "┌", "┬", "┐") << '\n';
    print(headers, Tone::Accent);
    std::cout << border(sizes, "├", "┼", "┤") << '\n';
    for (std::size_t i = 0; i < rows.size(); ++i) {
        print(rows[i], i < tones.size() ? tones[i] : Tone::Plain);
    }
    std::cout << border(sizes, "└", "┴", "┘") << '\n';
}

void message(const std::string& text, Tone tone) {
    std::cout << '\n' << paint(text, tone) << '\n';
}

void pause() {
    readText("Appuyez sur Entrée pour continuer");
}

std::string readText(const std::string& label) {
    std::cout << paint("› ", Tone::Accent) << label << " : " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputClosed{};
    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
}

int readInt(const std::string& label, int minimum, int maximum) {
    while (true) {
        const std::string text = readText(label);
        try {
            std::size_t used = 0;
            const int value = std::stoi(text, &used);
            if (used == text.size() && value >= minimum && value <= maximum) return value;
        } catch (const std::logic_error&) {
        }
        message("Entrez un nombre entre " + std::to_string(minimum) + " et "
                    + std::to_string(maximum) + ".",
                Tone::Warning);
    }
}

std::int64_t readMoney(const std::string& label) {
    while (true) {
        const auto value = money::parse(readText(label));
        if (value && *value > 0) return *value;
        message("Prix invalide. Exemple : 12.50", Tone::Warning);
    }
}

}
