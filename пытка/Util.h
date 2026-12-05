#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include "Exceptions.h"

namespace dorm {
    namespace util {

        enum Color {
            CLR_NORMAL = 7,
            CLR_TITLE = 11,
            CLR_SELECT = 0x3E,
            CLR_INPUT = 14,
            CLR_SUCCESS = 10,
            CLR_ERROR = 12,
            CLR_HINT = 8,
            CLR_INFO = 6
        };

        enum Key { KEY_UP, KEY_DOWN, KEY_ENTER, KEY_BACK, KEY_OTHER };

        struct MenuSection {
            int firstItem; 
            std::string title;
        };

       
        std::ostream& operator<<(std::ostream& os, Color c);

        
        void initConsole();
        void restoreConsole();
        void setColor(int color);
        void clearScreen();
        void setCursorVisible(bool visible);
        void sleepMs(int milliseconds);
        void printLine(int width = 62, char symbol = '-');
        void printHeader(const std::string& title, int color = CLR_TITLE);
        void printError(const std::string& text);
        void printSuccess(const std::string& text);
        void printHint(const std::string& text);
        void printField(const std::string& label, const std::string& value, int valueColor = CLR_NORMAL);
        void waitKey();
        void waitEnter();
        Key readKey();
        int navigateMenu(const std::string& title, const std::vector<std::string>& items,
            const std::string& subtitle = "", int initialSelected = 0,
            const std::vector<MenuSection>& sections = {});

       
        std::string trim(const std::string& s);
        std::vector<std::string> split(const std::string& s, char d = ';');
        size_t visualLen(const std::string& s);
        std::string pad(const std::string& s, size_t w, bool left = true);
        std::string fmt(double v, int prec = 2);
        std::string toLower(const std::string& s);
        bool equalsIgnoreCase(const std::string& a, const std::string& b);
        bool contains(const std::string& hay, const std::string& needle); // нерегистрозависимый поиск

       
        inline bool isValidId(int id) noexcept { return id > 0; }
        bool isValidName(const std::string& s);
        bool isValidLogin(const std::string& s);
        bool isValidPhone(const std::string& s);
        bool isValidEmail(const std::string& s);

       
        int toInt(const std::string& s);
        double toDouble(const std::string& s);
        bool parseYesNo(const std::string& s);

        
        bool isDate(const std::string& s);
        int dateKey(const std::string& s);
        std::string today();

       
        bool getLineUtf8(std::string& out);
        std::string readLine(const std::string& prompt, bool allowEmpty = false, size_t maxLen = 80);
        std::string readName(const std::string& prompt);
        std::string readLogin(const std::string& prompt);
        std::string readPhone(const std::string& prompt);
        std::string readEmail(const std::string& prompt);
        std::string readPassword(const std::string& prompt, bool allowEmpty = false);
        int readInt(const std::string& prompt, int lo, int hi);
        double readDouble(const std::string& prompt, double lo = 0.0, double hi = 1e9);
        bool readYesNo(const std::string& prompt);

       
        std::string sha256(const std::string& msg);
        std::string makePasswordHash(const std::string& password); 
        bool verifyPassword(const std::string& password, const std::string& stored);

    } 
} 
