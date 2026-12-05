#include "Menu.h"
#include <algorithm>
#include <iostream>

namespace dorm {

    namespace ui {

        void header(const std::string& title, const std::string& subtitle) {
            util::clearScreen();
            util::printHeader(title, util::CLR_TITLE);
            if (const User* u = sys().currentUser()) {
                util::setColor(u->isAdmin() ? util::CLR_INFO : util::CLR_SUCCESS);
                std::cout << "  Вы вошли как: " << u->fullName() << " (" << u->login() << ") | " << u->role() << '\n';
                util::setColor(util::CLR_NORMAL);
            }
            if (!subtitle.empty()) util::printHint(subtitle);
            std::cout << '\n';
        }

        void printStudents(const std::vector<const Student*>& list) {
            if (list.empty()) {
                util::printHint("Записей нет.");
                return;
            }
            std::cout << '\n';
            util::setColor(util::CLR_TITLE);
            std::cout << "  " << util::pad("ID", 5) << util::pad("Логин", 14) << util::pad("ФИО", 28)
                << util::pad("Курс", 6) << util::pad("Балл", 7) << util::pad("Приор.", 8)
                << util::pad("Льгота", 18) << "Заселение\n";
            util::printLine(104, '-');
            for (const Student* s : list) {
                std::string priv = s->privilege().isSet()
                    ? Privilege::categoryName(s->privilege().category()) : "Нет";
                std::string prio = s->canBeSettled() ? std::to_string(s->getPriority()) : "Нет";
                std::string status = s->isSettled()
                    ? "Общежитие №" + std::to_string(s->dormNumber()) : "Не заселён";
                util::setColor(s->isSettled() ? util::CLR_SUCCESS : (s->canBeSettled() ? util::CLR_NORMAL : util::CLR_ERROR));
                std::cout << "  " << util::pad(std::to_string(s->id()), 5)
                    << util::pad(s->login(), 14)
                    << util::pad(s->fullName(), 28)
                    << util::pad(std::to_string(s->course()), 6)
                    << util::pad(util::fmt(s->record().score(), 2), 7)
                    << util::pad(prio, 8)
                    << util::pad(priv, 18)
                    << status << '\n';
            }
            util::setColor(util::CLR_NORMAL);
            util::printLine(104, '-');
            util::printHint("Найдено: " + std::to_string(list.size()));
        }

        void printStudentDetails(const Student& s) {
            for (const auto& kv : s.describe()) {
                int color = util::CLR_NORMAL;
                if (kv.first == "Статус заселения") color = s.isSettled() ? util::CLR_SUCCESS : util::CLR_ERROR;
                util::printField(kv.first, kv.second, color);
            }
        }

        void printDormCard(const Dormitory& d) {
            util::setColor(util::CLR_INFO);
            std::cout << "\n  Общежитие №" << d.number()
                << (d.isPlaceholder() ? " (начальная запись)" : "") << '\n';
            util::printLine(44, '-');
            util::setColor(util::CLR_NORMAL);
            for (const auto& kv : d.describe()) {
                if (kv.first == "Номер") continue;
                int color = util::CLR_NORMAL;
                if (kv.first == "Свободно" && !d.isPlaceholder())
                    color = d.freePlaces() > 0 ? util::CLR_SUCCESS : util::CLR_ERROR;
                util::printField(kv.first, kv.second, color);
            }
        }

        void printAdmins(const std::vector<const Admin*>& list) {
            if (list.empty()) {
                util::printHint("Записей нет.");
                return;
            }
            std::cout << '\n';
            util::setColor(util::CLR_TITLE);
            std::cout << "  " << util::pad("ID", 5) << util::pad("Логин", 14) << util::pad("ФИО", 28)
                << util::pad("Должность", 24) << "Статус\n";
            util::printLine(92, '-');
            for (const Admin* a : list) {
                util::setColor(a->isApproved() ? util::CLR_SUCCESS : util::CLR_INPUT);
                std::cout << "  " << util::pad(std::to_string(a->id()), 5)
                    << util::pad(a->login(), 14)
                    << util::pad(a->fullName(), 28)
                    << util::pad(a->position(), 24)
                    << (a->isApproved() ? "Подтверждён" : "Ожидает подтверждения") << '\n';
            }
            util::setColor(util::CLR_NORMAL);
            util::printLine(92, '-');
            util::printHint("Записей: " + std::to_string(list.size()));
        }

        void printRequests(const std::vector<const Request*>& list) {
            if (list.empty()) {
                util::printHint("Заявок нет.");
                return;
            }
            std::cout << '\n';
            util::setColor(util::CLR_TITLE);
            std::cout << "  " << util::pad("ID", 5) << util::pad("Студент", 22) << util::pad("Тип", 24)
                << util::pad("Общежитие", 14) << util::pad("Дата", 12) << "Статус\n";
            util::printLine(104, '-');
            for (const Request* r : list) {
                const Student* st = sys().students().findById(r->studentId());
                int color = util::CLR_NORMAL;
                if (r->status() == RequestStatus::Pending) color = util::CLR_INPUT;
                else if (r->status() == RequestStatus::Approved) color = util::CLR_SUCCESS;
                else if (r->status() == RequestStatus::Rejected) color = util::CLR_ERROR;
                else color = util::CLR_HINT;

                util::setColor(color);
                std::cout << "  " << util::pad(std::to_string(r->id()), 5)
                    << util::pad(st ? st->fullName() : "???", 22)
                    << util::pad(Request::typeName(r->type()), 24)
                    << util::pad(r->targetDorm() > 0 ? "№" + std::to_string(r->targetDorm()) : "Любое", 14)
                    << util::pad(r->createdDate(), 12)
                    << Request::statusName(r->status()) << '\n';
                util::setColor(util::CLR_HINT);
                std::cout << "      Детали: " << r->readableDetails();
                if (!r->adminComment().empty())
                    std::cout << " | Ответ админа (" << r->handledBy() << "): " << r->adminComment();
                std::cout << '\n';
            }
            util::setColor(util::CLR_NORMAL);
            util::printLine(104, '-');
            util::printHint("Всего заявок: " + std::to_string(list.size()));
        }

        bool confirm(const std::string& q) {
            return util::readYesNo("  " + q);
        }

        void ok(const std::string& m) { util::printSuccess("\n  " + m); }
        void info(const std::string& m) { util::printHint(m); }

        std::vector<const Dormitory*> sortedDormPtrs() {
            std::vector<const Dormitory*> v;
            for (const auto& d : ui::sys().dorms().all()) v.push_back(d.get());
            std::sort(v.begin(), v.end(),
                [](const Dormitory* a, const Dormitory* b) { return a->number() < b->number(); });
            return v;
        }

        void showAllDorms() {
            ui::header("ДАННЫЕ ПО ОБЩЕЖИТИЯМ");
            for (const Dormitory* d : sortedDormPtrs()) ui::printDormCard(*d);
            util::waitKey();
        }

        void readPrivilegeInteractive(Privilege& privilege) {
            std::cout << "\n  Категория льготы:\n"
                << "    1) Внеочередное (Чернобыльское удостоверение, дети-сироты,\n"
                << "       банк одарённой молодёжи, целевое)\n"
                << "    2) Первоочередное (молодая семья, из многодетной семьи)\n"
                << "    3) Иностранные граждане\n";
            auto cat = static_cast<PrivilegeCategory>(util::readInt("  Выберите категорию (1-3): ", 1, 3));
            int subtype = 0;
            int count = Privilege::subtypeCount(cat);
            if (count > 0) {
                std::cout << "\n  Вид льготы:\n";
                for (int i = 1; i <= count; ++i)
                    std::cout << "    " << i << ") " << Privilege::subtypeName(cat, i) << '\n';
                subtype = util::readInt("  Выберите вид: ", 1, count);
            }
            privilege.set(cat, subtype);
        }

        std::string readConfirmedPassword() {
            while (true) {
                std::string p1 = util::readPassword("  Пароль: ");
                std::string p2 = util::readPassword("  Подтвердите пароль: ");
                if (p1 == p2) return p1;
                util::printError("Пароли не совпадают.");
            }
        }

        namespace {

            std::string readNewLogin() {
                while (true) {
                    std::string login = util::readLogin("  Логин (3-20 символов, латиница/цифры/_): ");
                    if (ui::sys().loginExists(login)) {
                        util::printError("Этот логин уже занят (регистр не учитывается).");
                        continue;
                    }
                    return login;
                }
            }

            bool fillStudentData(Student& s) {
                int age = util::readInt("  Возраст (1-100): ", 1, 100);
                try {
                    s.setAge(age);
                }
                catch (const ValidationException& e) {
                    util::printError(std::string("\n  ") + e.what());
                    util::waitKey();
                    return false;
                }
                s.setCourse(util::readInt("  Курс (1-5): ", 1, 5));
                s.setFaculty(util::readName("  Факультет: "));
                s.record().setScore(util::readDouble("  Средний балл (4.0-10.0): ", 4.0, 10.0));
                s.record().setPetition(util::readYesNo("  Ходатайка"));
                s.record().setDebt(util::readYesNo("  Академическая задолженность"));
                if (util::readYesNo("  Есть льготы")) readPrivilegeInteractive(s.privilege());
                else s.privilege().clear();
                return true;
            }

        } 

        void doRegisterStudent(bool byAdmin) {
            util::clearScreen();
            util::printHeader(byAdmin ? "ДОБАВЛЕНИЕ СТУДЕНТА" : "РЕГИСТРАЦИЯ СТУДЕНТА", util::CLR_SUCCESS);
            std::cout << '\n';
            std::string login = readNewLogin();
            std::string pass = readConfirmedPassword();
            std::string fio = util::readName("  ФИО: ");

            auto st = std::make_unique<Student>(0, login, fio);
            if (!fillStudentData(*st)) return;

            Student& ref = ui::sys().registerStudent(std::move(st), pass, !byAdmin);
            ui::ok("Регистрация прошла успешно! " + ref.fullName() + " (ID=" + std::to_string(ref.id()) + ")");
            if (!byAdmin) ui::info("Заявка на заселение отправлена на подтверждение администратору.");
            util::waitKey();
        }

        void doRegisterAdmin(bool autoApprove) {
            util::clearScreen();
            util::printHeader(autoApprove ? "НОВЫЙ АДМИНИСТРАТОР" : "РЕГИСТРАЦИЯ АДМИНИСТРАТОРА", util::CLR_SUCCESS);
            std::cout << '\n';
            std::string login = readNewLogin();
            std::string pass = readConfirmedPassword();
            std::string fio = util::readName("  ФИО: ");

            auto adm = std::make_unique<Admin>(0, login, fio);
            while (true) {
                try {
                    adm->setPosition(util::readLine("  Должность: ", false, 40));
                    break;
                }
                catch (const ValidationException& e) {
                    util::printError(e.what());
                }
            }
            adm->setPhone(util::readPhone("  Телефон: "));
            adm->setEmail(util::readEmail("  Email: "));

            std::cout << "\n  Образование:\n    1) Среднее\n    2) Высшее\n";
            int edu = util::readInt("  Выберите (1-2): ", 1, 2);
            adm->setEducation(edu == 1 ? Education::Secondary : Education::Higher);

            Admin& ref = ui::sys().registerAdmin(std::move(adm), pass, autoApprove);
            if (autoApprove) {
                ui::ok("Администратор создан, ID=" + std::to_string(ref.id()));
            }
            else {
                util::setColor(util::CLR_INPUT);
                std::cout << "\n  Заявка на регистрацию отправлена.\n"
                    "  Требуется подтверждение от главного администратора (admin).\n";
                util::setColor(util::CLR_NORMAL);
            }
            util::waitKey();
        }

    } 

    
    void Menu::run() {
        int selected = 0;
        while (true) {
            std::vector<std::string> full = items();
            full.push_back(exitLabel());
            int idx = util::navigateMenu(title(), full, subtitle(), selected, sections());
            util::clearScreen();

            bool isExit = (idx < 0 || idx == static_cast<int>(full.size()) - 1);
            int choice = isExit ? 0 : (idx + 1);
            if (!isExit) selected = idx;

            try {
                if (!handle(choice)) return;
                if (isExit) return;
            }
            catch (const InputException&) {
                throw;
            }
            catch (const DormException& e) {
                util::printError("\n  [" + e.type() + "] " + e.what());
                util::waitKey();
            }
            catch (const std::exception& e) {
                util::printError(std::string("\n  Непредвиденная ошибка: ") + e.what());
                util::waitKey();
            }
        }
    }

   
    bool MainMenu::handle(int c) {
        if (c == 0) {
            util::clearScreen();
            util::setColor(util::CLR_TITLE);
            std::cout << "\n\n  До новых встреч!\n\n";
            util::setColor(util::CLR_NORMAL);
            util::sleepMs(800);
            return false;
        }
        if (c == 2) {
            RegisterMenu().run();
            return true;
        }

        util::clearScreen();
        util::printHeader("ЕДИНЫЙ ВХОД В СИСТЕМУ", util::CLR_TITLE);
        util::printHint("Роль определяется автоматически по логину");
        std::cout << '\n';
        std::string login = util::readLine("  Логин : ", false, 20);
        std::string pass = util::readPassword("  Пароль: ");

        User* user = ui::sys().login(login, pass);
        ui::ok("Добро пожаловать, " + user->fullName() + "! Роль: " + user->role());
        if (const Student* st = dynamic_cast<const Student*>(user)) {
            if (st->isSettled())
                util::printSuccess("Вы заселены в общежитие №" + std::to_string(st->dormNumber()) + ".");
            else
                util::printHint("Вы пока не заселены.");
        }
        util::sleepMs(900);

        std::unique_ptr<Menu> cabinet;
        if (!user->isAdmin()) cabinet = std::make_unique<StudentMenu>();
        else if (user->canApproveAdmins()) cabinet = std::make_unique<MainAdminMenu>();
        else cabinet = std::make_unique<AdminMenu>();

        cabinet->run();
        return true;
    }

    bool RegisterMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) ui::doRegisterStudent(false);
        else if (c == 2) ui::doRegisterAdmin(false);
        return true;
    }

} 
