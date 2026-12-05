#include "Menu.h"
#include <iostream>

int main() {
    using namespace dorm;
    util::initConsole();
    int exitCode = 0;
    try {
        DormSystem::instance().load();
        if (!DormSystem::instance().lastWarning().empty()) {
            util::printError(DormSystem::instance().lastWarning());
            util::waitKey();
        }
        MainMenu().run();
        DormSystem::instance().save();
    } catch (const InputException& e) {
        util::restoreConsole();
        std::cout << "\n  " << e.what() << '\n';
        try { DormSystem::instance().save(); } catch (const DormException&) {}
    } catch (const DormException& e) {
        util::restoreConsole();
        std::cerr << "\n  [" << e.type() << "] " << e.what() << '\n';
        exitCode = 1;
    } catch (const std::exception& e) {
        util::restoreConsole();
        std::cerr << "\n  Критическая ошибка: " << e.what() << '\n';
        exitCode = 1;
    }
    util::restoreConsole();
    return exitCode;
}
