#include "Util.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <conio.h>
#else
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace dorm {
    namespace util {

        static const bool SINGLE_BYTE_CHARSET = (sizeof("я") == 2);

#ifdef _WIN32
        static HANDLE consoleHandle() { return GetStdHandle(STD_OUTPUT_HANDLE); }
        static bool useAnsiColors = false;
#endif

        static const char* ansiForColor(int c) {
            switch (c) {
            case CLR_TITLE:   return "\033[0;38;2;64;224;208m";
            case CLR_SELECT:  return "\033[0;48;2;12;92;92;38;2;255;224;111m";
            case CLR_INPUT:   return "\033[0;93m";
            case CLR_SUCCESS: return "\033[0;92m";
            case CLR_ERROR:   return "\033[0;91m";
            case CLR_HINT:    return "\033[0;90m";
            case CLR_INFO:    return "\033[0;38;2;229;192;92m";
            default:          return "\033[0m";
            }
        }

        std::ostream& operator<<(std::ostream& os, Color c) {
            return os << ansiForColor(static_cast<int>(c));
        }

        void initConsole() {
#ifdef _WIN32
            UINT cp = SINGLE_BYTE_CHARSET ? 1251 : 65001;
            SetConsoleCP(cp);
            SetConsoleOutputCP(cp);
            if (SINGLE_BYTE_CHARSET) SetConsoleTitleA("Общежитие | Распределение мест");
            HANDLE h = consoleHandle();
            DWORD mode = 0;
            useAnsiColors = GetConsoleMode(h, &mode) &&
                SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
            std::cout << "\033]0;Общежитие | Распределение мест\007";
#endif
        }

        void restoreConsole() {
            setColor(CLR_NORMAL);
            setCursorVisible(true);
            std::cout.flush();
        }

        void setColor(int color) {
            std::cout.flush();
#ifdef _WIN32
            if (!useAnsiColors) {
                SetConsoleTextAttribute(consoleHandle(), static_cast<WORD>(color));
                return;
            }
#endif
            std::cout << ansiForColor(color);
        }

        void clearScreen() {
            std::cout.flush();
#ifdef _WIN32
            HANDLE console = consoleHandle();
            CONSOLE_SCREEN_BUFFER_INFO info;
            if (!GetConsoleScreenBufferInfo(console, &info)) {
                if (std::system("cls") != 0) {}
                return;
            }
            DWORD cells = static_cast<DWORD>(info.dwSize.X) * static_cast<DWORD>(info.dwSize.Y);
            DWORD written = 0;
            COORD home = { 0, 0 };
            FillConsoleOutputCharacterA(console, ' ', cells, home, &written);
            FillConsoleOutputAttribute(console, info.wAttributes, cells, home, &written);
            SetConsoleCursorPosition(console, home);
#else
            std::cout << "\033[2J\033[3J\033[H";
#endif
        }

        void setCursorVisible(bool visible) {
#ifdef _WIN32
            CONSOLE_CURSOR_INFO info;
            if (GetConsoleCursorInfo(consoleHandle(), &info)) {
                info.bVisible = visible ? TRUE : FALSE;
                SetConsoleCursorInfo(consoleHandle(), &info);
            }
#else
            std::cout << (visible ? "\033[?25h" : "\033[?25l");
#endif
        }

        void sleepMs(int milliseconds) {
            std::cout.flush();
#ifdef _WIN32
            Sleep(static_cast<DWORD>(milliseconds));
#else
            usleep(static_cast<useconds_t>(milliseconds) * 1000);
#endif
        }

        void printLine(int width, char symbol) {
            std::cout << std::string(static_cast<size_t>(width), symbol) << '\n';
        }

        void printHeader(const std::string& title, int color) {
            setColor(color);
            std::cout << '\n';
            printLine(62, '=');
            std::cout << "  " << title << '\n';
            printLine(62, '=');
            setColor(CLR_NORMAL);
        }

        void printError(const std::string& text) {
            setColor(CLR_ERROR);
            std::cout << "  " << text << '\n';
            setColor(CLR_NORMAL);
        }

        void printSuccess(const std::string& text) {
            setColor(CLR_SUCCESS);
            std::cout << "  " << text << '\n';
            setColor(CLR_NORMAL);
        }

        void printHint(const std::string& text) {
            setColor(CLR_HINT);
            std::cout << "  " << text << '\n';
            setColor(CLR_NORMAL);
        }

        void printField(const std::string& label, const std::string& value, int valueColor) {
            setColor(CLR_INFO);
            std::cout << "  " << pad(label + ":", 24);
            setColor(valueColor);
            std::cout << value << '\n';
            setColor(CLR_NORMAL);
        }

#ifndef _WIN32
        namespace {
            class RawTerminal {
                termios saved{};
                bool active = false;
            public:
                RawTerminal() : active(isatty(STDIN_FILENO) != 0) {
                    if (!active) return;
                    if (tcgetattr(STDIN_FILENO, &saved) != 0) {
                        active = false;
                        return;
                    }
                    termios raw = saved;
                    raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
                    raw.c_cc[VMIN] = 1;
                    raw.c_cc[VTIME] = 0;
                    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
                }
                ~RawTerminal() {
                    if (active) tcsetattr(STDIN_FILENO, TCSANOW, &saved);
                }
                bool isTerminal() const { return active; }
                RawTerminal(const RawTerminal&) = delete;
                RawTerminal& operator=(const RawTerminal&) = delete;
            };

            int readRawByte(int timeoutMs = -1) {
                if (timeoutMs >= 0) {
                    fd_set set;
                    FD_ZERO(&set);
                    FD_SET(STDIN_FILENO, &set);
                    timeval tv{ timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
                    if (select(STDIN_FILENO + 1, &set, nullptr, nullptr, &tv) <= 0) return -2;
                }
                unsigned char c = 0;
                return read(STDIN_FILENO, &c, 1) == 1 ? static_cast<int>(c) : -1;
            }
        } // namespace
#endif

        Key readKey() {
#ifdef _WIN32
            int c = _getch();
            if (c == 3) throw InputException("Ввод данных прерван.");
            if (c == 0 || c == 224) {
                c = _getch();
                if (c == 72) return KEY_UP;
                if (c == 80) return KEY_DOWN;
                return KEY_OTHER;
            }
            if (c == 27) return KEY_BACK;
            if (c == 'w' || c == 'W') return KEY_UP;
            if (c == 's' || c == 'S') return KEY_DOWN;
            return (c == 13) ? KEY_ENTER : KEY_OTHER;
#else
            RawTerminal terminal;
            if (!terminal.isTerminal()) { // ввод из файла/канала: w = вверх, s = вниз, q/esc = назад, остальное = Enter
                std::string line;
                if (!std::getline(std::cin, line)) throw InputException("Ввод данных прерван (конец потока).");
                if (line == "w" || line == "W") return KEY_UP;
                if (line == "s" || line == "S") return KEY_DOWN;
                if (line == "q" || line == "Q") return KEY_BACK;
                return KEY_ENTER;
            }
            int c = readRawByte();
            if (c < 0 || c == 3 || c == 4) throw InputException("Ввод данных прерван (конец потока).");
            if (c == 27) {
                int c2 = readRawByte(25);
                if (c2 == -2) return KEY_BACK; // одиночный Esc
                if (c2 == '[' || c2 == 'O') {
                    int d = readRawByte(25);
                    if (d == 'A') return KEY_UP;
                    if (d == 'B') return KEY_DOWN;
                }
                return KEY_OTHER;
            }
            if (c == 'w' || c == 'W') return KEY_UP;
            if (c == 's' || c == 'S') return KEY_DOWN;
            return (c == '\n' || c == '\r') ? KEY_ENTER : KEY_OTHER;
#endif
        }

        void waitKey() {
            setColor(CLR_HINT);
            std::cout << "\n  Нажмите любую клавишу...";
            setColor(CLR_NORMAL);
            std::cout.flush();
#ifdef _WIN32
            _getch();
#else
            RawTerminal terminal;
            if (terminal.isTerminal()) {
                readRawByte();
            }
            else {
                std::string dummy;
                if (!std::getline(std::cin, dummy)) throw InputException("Ввод данных прерван (конец потока).");
            }
#endif
            std::cout << '\n';
        }

        void waitEnter() { waitKey(); }

        int navigateMenu(const std::string& title, const std::vector<std::string>& items,
            const std::string& subtitle, int initialSelected,
            const std::vector<MenuSection>& sections) {
            int count = static_cast<int>(items.size());
            if (count == 0) return -1;
            int selected = (initialSelected >= 0 && initialSelected < count) ? initialSelected : 0;
            const bool grouped = !sections.empty();
            const int width = 78;
            setCursorVisible(false);
            while (true) {
                clearScreen();
                if (grouped) {
                    const std::string systemTitle = "Система распределения мест в общежитиях";
                    setColor(CLR_TITLE);
                    printLine(width, '=');
                    std::cout << std::string((width - visualLen(systemTitle)) / 2, ' ') << systemTitle << '\n';
                    printLine(width, '=');
                    setColor(CLR_NORMAL);
                }
                else {
                    printHeader(title);
                }
                if (!subtitle.empty()) {
                    setColor(grouped ? CLR_INFO : CLR_HINT);
                    std::cout << "  " << subtitle << '\n';
                    setColor(CLR_NORMAL);
                }
                std::cout << '\n';

                if (grouped) {
                    setColor(CLR_TITLE);
                    std::cout << "  " << title << '\n';
                    setColor(CLR_HINT);
                    printLine(width);
                    setColor(CLR_NORMAL);
                }

                auto section = sections.begin();
                for (int index = 0; index < count; ++index) {
                    if (section != sections.end() && index == section->firstItem) {
                        setColor(CLR_TITLE);
                        const std::string heading = "  -- " + section->title + ' ';
                        std::cout << heading << std::string(56 - std::min<size_t>(56, visualLen(heading)), '-') << '\n';
                        setColor(CLR_NORMAL);
                        ++section;
                    }
                    if (grouped && index == count - 1) {
                        setColor(CLR_HINT);
                        printLine(width);
                        setColor(CLR_NORMAL);
                    }
                    if (index == selected) {
                        setColor(CLR_SELECT);
                        std::cout << "  > " << items[static_cast<size_t>(index)] << "   \n";
                        setColor(CLR_NORMAL);
                    }
                    else {
                        std::cout << "    " << items[static_cast<size_t>(index)] << '\n';
                    }
                }
                setColor(CLR_HINT);
                if (grouped) printLine(width);
                std::cout << "\n  [Стрелки — выбор, Enter — подтверждение, Esc — назад]\n";
                setColor(CLR_NORMAL);
                std::cout.flush();

                Key key = readKey();
                if (key == KEY_UP) selected = (selected - 1 + count) % count;
                else if (key == KEY_DOWN) selected = (selected + 1) % count;
                else if (key == KEY_BACK) { setCursorVisible(true); return -1; }
                else if (key == KEY_ENTER) { setCursorVisible(true); return selected; }
            }
        }

        std::string trim(const std::string& s) {
            size_t a = s.find_first_not_of(" \t\r\n");
            if (a == std::string::npos) return "";
            return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
        }

        std::vector<std::string> split(const std::string& s, char d) {
            std::vector<std::string> r;
            std::string cur;
            std::istringstream is(s);
            while (std::getline(is, cur, d)) r.push_back(trim(cur));
            if (!s.empty() && s.back() == d) r.push_back("");
            return r;
        }

        size_t visualLen(const std::string& s) {
            if (SINGLE_BYTE_CHARSET) return s.size();
            size_t n = 0;
            for (unsigned char c : s) {
                if ((c & 0xC0) != 0x80) ++n;
            }
            return n;
        }

        std::string pad(const std::string& s, size_t w, bool left) {
            size_t v = visualLen(s);
            if (v <= w) {
                size_t p = w - v;
                return left ? s + std::string(p, ' ') : std::string(p, ' ') + s;
            }
            if (w == 0) return "";
            std::string res;
            size_t symbols = 0;
            for (size_t i = 0; i < s.size(); ++i) {
                unsigned char c = static_cast<unsigned char>(s[i]);
                if (!SINGLE_BYTE_CHARSET && (c & 0xC0) == 0x80) {
                    res.push_back(static_cast<char>(c));
                    continue;
                }
                if (symbols + 1 >= w) break;
                res.push_back(static_cast<char>(c));
                ++symbols;
            }
            return res + "~";
        }

        std::string fmt(double v, int prec) {
            std::ostringstream os;
            os << std::fixed << std::setprecision(prec) << v;
            return os.str();
        }

        std::string toLower(const std::string& s) {
            std::string r;
            r.reserve(s.size());
            for (size_t i = 0; i < s.size(); ++i) {
                unsigned char c = static_cast<unsigned char>(s[i]);
                if (SINGLE_BYTE_CHARSET) {
                    if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
                    else if (c >= 0xC0 && c <= 0xDF) c = static_cast<unsigned char>(c + 32);
                    else if (c == 0xA8) c = 0xB8;
                    r.push_back(static_cast<char>(c));
                }
                else {
                    if (c < 0x80) {
                        r += static_cast<char>(std::tolower(c));
                    }
                    else if (c == 0xD0 && i + 1 < s.size()) {
                        unsigned char d = static_cast<unsigned char>(s[++i]);
                        if (d >= 0x90 && d <= 0x9F) { r += char(0xD0); r += char(d + 0x20); }
                        else if (d >= 0xA0 && d <= 0xAF) { r += char(0xD1); r += char(d - 0x20); }
                        else if (d == 0x81) { r += char(0xD1); r += char(0x91); }
                        else { r += char(0xD0); r += char(d); }
                    }
                    else {
                        r += static_cast<char>(c);
                    }
                }
            }
            return r;
        }

        bool equalsIgnoreCase(const std::string& a, const std::string& b) {
            return toLower(trim(a)) == toLower(trim(b));
        }

        bool contains(const std::string& hay, const std::string& needle) {
            return toLower(hay).find(toLower(needle)) != std::string::npos;
        }

        bool isValidName(const std::string& s) {
            if (s.empty() || visualLen(s) > 60) return false;
            for (unsigned char c : s) {
                if (!(std::isalpha(c) || c >= 0x80 || c == ' ' || c == '-')) return false;
            }
            return true;
        }

        bool isValidLogin(const std::string& s) {
            if (s.size() < 3 || s.size() > 20) return false;
            for (unsigned char c : s) {
                if (c >= 0x80 || !(std::isalnum(c) || c == '_')) return false;
            }
            return true;
        }

        bool isValidPhone(const std::string& s) {
            if (s.size() < 7 || s.size() > 16) return false;
            for (size_t i = 0; i < s.size(); ++i) {
                bool plusAtStart = (i == 0 && s[i] == '+');
                if (!plusAtStart && !std::isdigit(static_cast<unsigned char>(s[i]))) return false;
            }
            return true;
        }

        bool isValidEmail(const std::string& s) {
            size_t at = s.find('@');
            return s.size() <= 50 && at != std::string::npos && at > 0 &&
                s.find('.', at) != std::string::npos &&
                s.find(' ') == std::string::npos && s.back() != '.';
        }

        int toInt(const std::string& s) {
            std::string copy = trim(s);
            try {
                size_t p = 0;
                int v = std::stoi(copy, &p);
                if (p != copy.size()) throw 1;
                return v;
            }
            catch (...) {
                throw ValidationException("Ожидалось целое число, получено: '" + s + "'");
            }
        }

        double toDouble(const std::string& s) {
            std::string copy = trim(s);
            std::replace(copy.begin(), copy.end(), ',', '.');
            try {
                size_t p = 0;
                double v = std::stod(copy, &p);
                if (p != copy.size()) throw 1;
                return v;
            }
            catch (...) {
                throw ValidationException("Ожидалось число, получено: '" + s + "'");
            }
        }

        bool parseYesNo(const std::string& s) {
            std::string ans = toLower(trim(s));
            if (ans == "да" || ans == "д" || ans == "y" || ans == "yes" || ans == "1") return true;
            if (ans == "нет" || ans == "н" || ans == "n" || ans == "no" || ans == "0") return false;
            throw ValidationException("Введите «да» или «нет».");
        }

        bool isDate(const std::string& s) {
            if (s.size() != 10 || s[2] != '.' || s[5] != '.') return false;
            for (size_t i = 0; i < 10; ++i)
                if (i != 2 && i != 5 && !std::isdigit(static_cast<unsigned char>(s[i]))) return false;
            int d = std::stoi(s.substr(0, 2)), m = std::stoi(s.substr(3, 2)), y = std::stoi(s.substr(6, 4));
            if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
            static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
            return d <= days[m - 1] + (m == 2 && leap ? 1 : 0);
        }

        int dateKey(const std::string& s) {
            return std::stoi(s.substr(6, 4)) * 10000 + std::stoi(s.substr(3, 2)) * 100 + std::stoi(s.substr(0, 2));
        }

        std::string today() {
            std::time_t t = std::time(nullptr);
            std::tm tm{};
#ifdef _WIN32
            localtime_s(&tm, &t);
#else
            localtime_r(&t, &tm);
#endif
            char buf[16];
            std::strftime(buf, sizeof(buf), "%d.%m.%Y", &tm);
            return buf;
        }

        bool getLineUtf8(std::string& out) {
#ifdef _WIN32
            HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
            DWORD mode = 0;
            if (GetConsoleMode(h, &mode)) {
                std::wstring w;
                wchar_t buf[256];
                DWORD n = 0;
                while (true) {
                    if (!ReadConsoleW(h, buf, 256, &n, nullptr) || n == 0) return false;
                    w.append(buf, n);
                    if (w.back() == L'\n') break;
                }
                while (!w.empty() && (w.back() == L'\n' || w.back() == L'\r')) w.pop_back();
                int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
                out.assign(static_cast<size_t>(len), '\0');
                if (len > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], len, nullptr, nullptr);
                return true;
            }
#endif
            return static_cast<bool>(std::getline(std::cin, out));
        }

        std::string readLine(const std::string& prompt, bool allowEmpty, size_t maxLen) {
            while (true) {
                setColor(CLR_INPUT);
                std::cout << prompt;
                setColor(CLR_NORMAL);
                std::cout.flush();
                std::string s;
                if (!getLineUtf8(s)) throw InputException("Ввод завершён");
                s = trim(s);
                std::replace(s.begin(), s.end(), ';', ',');
                std::replace(s.begin(), s.end(), '|', '/');
                if (visualLen(s) > maxLen) {
                    printError("Слишком длинный ввод (максимум " + std::to_string(maxLen) + " символов)");
                    continue;
                }
                if (!s.empty() || allowEmpty) return s;
                printError("Поле не должно быть пустым");
            }
        }

        std::string readName(const std::string& prompt) {
            while (true) {
                std::string s = readLine(prompt, false, 60);
                if (isValidName(s)) return s;
                printError("Допустимы только буквы, пробел и дефис");
            }
        }

        std::string readLogin(const std::string& prompt) {
            while (true) {
                std::string s = readLine(prompt, false, 20);
                if (isValidLogin(s)) return s;
                printError("Логин: 3-20 символов, латинские буквы, цифры и '_'");
            }
        }

        std::string readPhone(const std::string& prompt) {
            while (true) {
                std::string s = readLine(prompt, false, 16);
                if (isValidPhone(s)) return s;
                printError("Телефон: только цифры и '+' в начале, от 7 до 16 символов");
            }
        }

        std::string readEmail(const std::string& prompt) {
            while (true) {
                std::string s = readLine(prompt, false, 50);
                if (isValidEmail(s)) return s;
                printError("Некорректный адрес электронной почты");
            }
        }

        std::string readPassword(const std::string& prompt, bool allowEmpty) {
            while (true) {
                setColor(CLR_INPUT);
                std::cout << prompt;
                setColor(CLR_NORMAL);
                std::cout.flush();
                std::string s;
#ifdef _WIN32
                int c;
                while ((c = _getch()) != '\r' && c != '\n') {
                    if (c == 3) throw InputException("Ввод завершён");
                    if (c == '\b') {
                        if (!s.empty()) { s.pop_back(); std::cout << "\b \b"; }
                    }
                    else if (c >= 33 && c <= 126 && s.size() < 32) {
                        s += static_cast<char>(c);
                        std::cout << '*';
                    }
                }
                std::cout << '\n';
#else
                termios oldt{};
                bool tty = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldt) == 0;
                if (tty) {
                    termios t = oldt;
                    t.c_lflag &= ~static_cast<tcflag_t>(ECHO);
                    tcsetattr(STDIN_FILENO, TCSANOW, &t);
                }
                bool ok = static_cast<bool>(std::getline(std::cin, s));
                if (tty) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                std::cout << '\n';
                if (!ok) throw InputException("Ввод завершён");
                if (!s.empty() && s.back() == '\r') s.pop_back();
#endif
                if (!s.empty() || allowEmpty) return s;
                printError("Пароль не должен быть пустым");
            }
        }

        int readInt(const std::string& prompt, int lo, int hi) {
            while (true) {
                std::string s = readLine(prompt, true);
                try {
                    size_t pos = 0;
                    int v = std::stoi(s, &pos);
                    if (pos == s.size() && v >= lo && v <= hi) return v;
                }
                catch (const std::exception&) {}
                printError("Введите целое число от " + std::to_string(lo) + " до " + std::to_string(hi));
            }
        }

        double readDouble(const std::string& prompt, double lo, double hi) {
            while (true) {
                std::string s = readLine(prompt, true);
                std::replace(s.begin(), s.end(), ',', '.');
                try {
                    size_t pos = 0;
                    double v = std::stod(s, &pos);
                    if (pos == s.size() && v >= lo && v <= hi) return v;
                }
                catch (const std::exception&) {}
                printError("Введите число от " + fmt(lo, 1) + " до " + fmt(hi, 1));
            }
        }

        bool readYesNo(const std::string& prompt) {
            while (true) {
                std::string s = readLine(prompt + " [да/нет]: ", false, 10);
                try {
                    return parseYesNo(s);
                }
                catch (const ValidationException& e) {
                    printError(e.what());
                }
            }
        }

        std::string sha256(const std::string& msg) {
            static const uint32_t k[64] = {
                0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
                0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
                0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
                0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
                0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
                0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
                0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
                0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
            };
            uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
            std::string m = msg;
            uint64_t bits = static_cast<uint64_t>(msg.size()) * 8;
            m += char(0x80);
            while (m.size() % 64 != 56) m += char(0);
            for (int i = 7; i >= 0; --i) m += static_cast<char>((bits >> (i * 8)) & 0xFF);
            auto rotr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
            for (size_t off = 0; off < m.size(); off += 64) {
                uint32_t w[64];
                for (int i = 0; i < 16; ++i)
                    w[i] = (uint32_t(uint8_t(m[off + 4 * i])) << 24) |
                    (uint32_t(uint8_t(m[off + 4 * i + 1])) << 16) |
                    (uint32_t(uint8_t(m[off + 4 * i + 2])) << 8) |
                    uint32_t(uint8_t(m[off + 4 * i + 3]));
                for (int i = 16; i < 64; ++i) {
                    uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
                    uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
                    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
                }
                uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
                for (int i = 0; i < 64; ++i) {
                    uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
                    uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
                    hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
                }
                h[0] += a; h[1] += b; h[2] += c; h[3] += d;
                h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
            }
            std::ostringstream os;
            for (uint32_t x : h) os << std::hex << std::setw(8) << std::setfill('0') << x;
            return os.str();
        }

        std::string makePasswordHash(const std::string& password) {
            std::random_device rd;
            std::ostringstream salt;
            for (int i = 0; i < 4; ++i)
                salt << std::hex << std::setw(2) << std::setfill('0') << (rd() & 0xFF);
            return salt.str() + "$" + sha256(salt.str() + password);
        }

        bool verifyPassword(const std::string& password, const std::string& stored) {
            size_t p = stored.find('$');
            if (p == std::string::npos) return false;
            return sha256(stored.substr(0, p) + password) == stored.substr(p + 1);
        }

    } 
} 