#include "Menu.h"
#include <algorithm>
#include <iostream>

namespace dorm {

    namespace {

        std::vector<const Student*> allStudentPtrs() {
            std::vector<const Student*> v;
            for (const auto& s : ui::sys().students().all()) v.push_back(s.get());
            return v;
        }

        void editStudentData(Student& s) {
            util::printHint("(Enter — оставить текущее значение)");
            std::cout << '\n';
            ui::applyOptional(util::readLine("  ФИО [" + s.fullName() + "]: ", true),
                [&s](const std::string& v) { s.setFullName(v); });
            ui::applyOptional(util::readLine("  Возраст [" + std::to_string(s.age()) + "]: ", true),
                [&s](const std::string& v) { s.setAge(util::toInt(v)); });
            ui::applyOptional(util::readLine("  Курс [" + std::to_string(s.course()) + "]: ", true),
                [&s](const std::string& v) { s.setCourse(util::toInt(v)); });
            ui::applyOptional(util::readLine("  Факультет [" + s.faculty() + "]: ", true),
                [&s](const std::string& v) { s.setFaculty(v); });
            ui::applyOptional(util::readLine("  Средний балл [" + util::fmt(s.record().score(), 2) + "]: ", true),
                [&s](const std::string& v) { s.record().setScore(util::toDouble(v)); });
            ui::applyOptional(util::readLine("  Ходатайка (да/нет) [" + std::string(s.record().hasPetition() ? "да" : "нет") + "]: ", true),
                [&s](const std::string& v) { s.record().setPetition(util::parseYesNo(v)); });
            ui::applyOptional(util::readLine("  Задолженность (да/нет) [" + std::string(s.record().hasDebt() ? "да" : "нет") + "]: ", true),
                [&s](const std::string& v) { s.record().setDebt(util::parseYesNo(v)); });
            ui::applyOptional(util::readLine("  Изменить льготы (да/нет) [" + s.privilege().toString() + "]: ", true),
                [&s](const std::string& v) {
                    if (util::parseYesNo(v)) ui::readPrivilegeInteractive(s.privilege());
                    else s.privilege().clear();
                });
        }

        void offerSortResult(std::vector<const Student*>& res) {
            if (res.size() <= 1) return;
            if (!ui::confirm("Отсортировать найденный список?")) return;
            auto strategies = allSortStrategies();
            std::vector<std::string> names;
            for (const auto& s : strategies) names.push_back(s->name());
            names.push_back("Не сортировать");
            int idx = util::navigateMenu("ВЫБОР СПОСОБА СОРТИРОВКИ", names);
            if (idx < 0 || idx >= static_cast<int>(strategies.size())) return;
            const SortStrategy& s = *strategies[static_cast<size_t>(idx)];
            std::stable_sort(res.begin(), res.end(), [&s](const Student* a, const Student* b) { return s.less(a, b); });
            ui::header("ОТФИЛЬТРОВАННЫЙ И ОТСОРТИРОВАННЫЙ СПИСОК", s.name());
            ui::printStudents(res);
        }

        void showStudentReport() {
            const std::string file = DormSystem::studentReportFile();
            const std::string table = ui::sys().readStudentReport();
            ui::header("ОТЧЁТНОСТЬ ПО СТУДЕНТАМ", "Файл: " + file);
            std::cout << table;
            util::waitKey();
        }

    } 


    bool ViewUsersMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) {
            ui::header("ДАННЫЕ ПОЛЬЗОВАТЕЛЕЙ (ТАБЛИЦА)");
            auto v = allStudentPtrs();
            std::sort(v.begin(), v.end(), [](const Student* a, const Student* b) {
                return util::toLower(a->fullName()) < util::toLower(b->fullName());
                });
            ui::printStudents(v);
            util::waitKey();
        }
        else if (c == 2) {
            ui::header("ДАННЫЕ ПОЛЬЗОВАТЕЛЕЙ (ПОДРОБНО)");
            if (ui::sys().students().empty()) util::printHint("Записей нет.");
            int n = 0;
            for (const auto& s : ui::sys().students().all()) {
                util::setColor(util::CLR_INFO);
                std::cout << "\n  Студент " << ++n << '\n';
                util::printLine(44, '-');
                util::setColor(util::CLR_NORMAL);
                ui::printStudentDetails(*s);
            }
            util::waitKey();
        }
        return true;
    }

    bool FilterSearchMenu::handle(int c) {
        if (c == 0) return false;
        std::vector<const Student*> res;

        if (c == 1) {
            ui::header("ПОИСК ПО ФИО");
            std::string q = util::readLine("  Введите ФИО или часть (без учёта регистра): ");
            res = ui::sys().students().filter([&q](const Student& s) {
                return util::contains(s.fullName(), q);
                });
        }
        else if (c == 2) {
            ui::header("ПОИСК ПО ФАКУЛЬТЕТУ");
            std::string q = util::readLine("  Введите факультет (без учёта регистра): ");
            res = ui::sys().students().filter([&q](const Student& s) {
                return util::contains(s.faculty(), q);
                });
        }
        else if (c == 3) {
            ui::header("ФИЛЬТР ПО ЛЬГОТАМ");
            std::cout << "  1) Все льготники\n  2) Внеочередное\n  3) Первоочередное\n"
                "  4) Иностранные граждане\n  5) Без льгот\n";
            int p = util::readInt("  Категория (0 = назад): ", 0, 5);
            if (p == 0) return true;
            res = ui::sys().students().filter([p](const Student& s) {
                if (p == 1) return s.privilege().isSet();
                if (p == 5) return !s.privilege().isSet();
                return static_cast<int>(s.privilege().category()) == p - 1;
                });
        }
        else if (c == 4) {
            ui::header("ФИЛЬТР ПО КУРСУ");
            int lo = util::readInt("  Курс от (1-5): ", 1, 5);
            int hi = util::readInt("  Курс до (" + std::to_string(lo) + "-5): ", lo, 5);
            res = ui::sys().students().filter([lo, hi](const Student& s) {
                return s.course() >= lo && s.course() <= hi;
                });
        }
        else if (c == 5) {
            ui::header("ФИЛЬТР ПО СРЕДНЕМУ БАЛЛУ");
            double lo = util::readDouble("  Балл от (4.0-10.0): ", 4.0, 10.0);
            double hi = util::readDouble("  Балл до (" + util::fmt(lo, 1) + "-10.0): ", lo, 10.0);
            res = ui::sys().students().filter([lo, hi](const Student& s) {
                return s.record().score() >= lo && s.record().score() <= hi;
                });
        }
        else if (c == 6) {
            ui::header("ФИЛЬТР ПО СТАТУСУ ЗАСЕЛЕНИЯ");
            std::cout << "  1) Заселённые\n  2) Не заселённые\n  3) Проживающие в конкретном общежитии\n"
                "  4) Подлежащие заселению (проходят по условиям)\n";
            int m = util::readInt("  Вариант (0 = назад): ", 0, 4);
            if (m == 0) return true;
            int dormNum = (m == 3) ? util::readInt("  Номер общежития: ", 1, 999) : 0;
            res = ui::sys().students().filter([m, dormNum](const Student& s) {
                if (m == 1) return s.isSettled();
                if (m == 2) return !s.isSettled();
                if (m == 3) return s.isSettled() && s.dormNumber() == dormNum;
                return s.canBeSettled();
                });
        }
        else if (c == 7) {
            ui::header("КОМПЛЕКСНЫЙ ФИЛЬТР (С СОРТИРОВКОЙ)");
            std::string fioPart = util::readLine("  ФИО содержит (Enter = любой): ", true);
            std::string facPart = util::readLine("  Факультет содержит (Enter = любой): ", true);
            int minCourse = util::readInt("  Минимальный курс (1-5): ", 1, 5);
            int maxCourse = util::readInt("  Максимальный курс (" + std::to_string(minCourse) + "-5): ", minCourse, 5);
            double minScore = util::readDouble("  Минимальный балл (4.0-10.0): ", 4.0, 10.0);
            std::cout << "  Статус: [0] Любой  [1] Только заселённые  [2] Только не заселённые\n";
            int st = util::readInt("  Выбор: ", 0, 2);
            std::cout << "  Льгота: [0] Любая  [1] Только со льготами  [2] Только без льгот\n";
            int pr = util::readInt("  Выбор: ", 0, 2);

            res = ui::sys().students().filter([&](const Student& s) {
                if (!fioPart.empty() && !util::contains(s.fullName(), fioPart)) return false;
                if (!facPart.empty() && !util::contains(s.faculty(), facPart)) return false;
                if (s.course() < minCourse || s.course() > maxCourse) return false;
                if (s.record().score() < minScore) return false;
                if (st == 1 && !s.isSettled()) return false;
                if (st == 2 && s.isSettled()) return false;
                if (pr == 1 && !s.privilege().isSet()) return false;
                if (pr == 2 && s.privilege().isSet()) return false;
                return true;
                });
        }

        ui::header("РЕЗУЛЬТАТЫ ПОИСКА И ФИЛЬТРАЦИИ");
        ui::printStudents(res);
        offerSortResult(res);
        util::waitKey();
        return true;
    }

    std::vector<std::string> SortStudentsMenu::items() const {
        auto strategies = allSortStrategies();
        std::vector<std::string> list;
        for (const auto& s : strategies) list.push_back(s->name());
        return list;
    }

    bool SortStudentsMenu::handle(int c) {
        if (c == 0) return false;
        auto strategies = allSortStrategies();
        const SortStrategy& s = *strategies[static_cast<size_t>(c - 1)];
        auto v = allStudentPtrs();
        std::stable_sort(v.begin(), v.end(), [&s](const Student* a, const Student* b) { return s.less(a, b); });
        ui::header("РЕЗУЛЬТАТ СОРТИРОВКИ", s.name());
        ui::printStudents(v);
        util::waitKey();
        return true;
    }

    bool ManageUsersMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) {
            ui::doRegisterStudent(true);
        }
        else if (c == 2) {
            ui::header("РЕДАКТИРОВАНИЕ ДАННЫХ СТУДЕНТА");
            ui::printStudents(allStudentPtrs());
            if (ui::sys().students().empty()) { util::waitKey(); return true; }
            std::string login = util::readLine("  Логин студента: ");
            Student* s = ui::sys().findStudentByLogin(login);
            if (!s) throw NotFoundException("Студент с логином '" + login + "' не найден");
            std::cout << '\n';
            ui::printStudentDetails(*s);
            std::cout << '\n';
            editStudentData(*s);
            ui::sys().save();
            ui::ok("Данные студента обновлены.");
            util::waitKey();
        }
        else if (c == 3) {
            ui::header("УДАЛЕНИЕ СТУДЕНТА");
            ui::printStudents(allStudentPtrs());
            int id = util::readInt("  ID студента для удаления (0 = назад): ", 0, 99999);
            if (id && ui::confirm("Удалить студента безвозвратно?")) {
                ui::sys().removeStudent(id);
                ui::ok("Студент удалён.");
            }
            util::waitKey();
        }
        else if (c == 4) {
            util::clearScreen();
            util::printHeader("ОЧИСТКА ФАЙЛА СТУДЕНТОВ", util::CLR_ERROR);
            std::cout << "\n  Все данные студентов и заявки будут удалены.\n";
            if (ui::confirm("Вы уверены?")) {
                ui::sys().clearStudents();
                ui::ok("Файл успешно очищен.");
            }
            else {
                util::printHint("Операция отменена.");
            }
            util::waitKey();
        }
        return true;
    }

    std::vector<std::string> DormPlacesMenu::items() const {
        std::vector<std::string> list;
        for (const Dormitory* d : ui::sortedDormPtrs()) {
            std::string line = "Общежитие №" + std::to_string(d->number());
            if (d->isPlaceholder()) line += " (начальная запись)";
            else line += " (свободно " + std::to_string(d->freePlaces()) + " из " + std::to_string(d->totalPlaces()) + ")";
            list.push_back(line);
        }
        return list;
    }

    bool DormPlacesMenu::handle(int c) {
        if (c == 0) return false;
        auto dorms = ui::sortedDormPtrs();
        const Dormitory* d = dorms[static_cast<size_t>(c - 1)];
        ui::header("МЕСТА В ОБЩЕЖИТИИ №" + std::to_string(d->number()));
        ui::printDormCard(*d);
        if (!d->residents().empty()) {
            util::setColor(util::CLR_INFO);
            std::cout << "\n  Проживают:\n";
            util::setColor(util::CLR_NORMAL);
            std::vector<const Student*> res;
            for (const Student* st : d->residents()) res.push_back(st);
            ui::printStudents(res);
        }
        util::waitKey();
        return true;
    }

    bool DormInfoMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) ui::showAllDorms();
        else if (c == 2) DormPlacesMenu().run();
        return true;
    }

    bool ManageDormsMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) {
            ui::header("ДОБАВЛЕНИЕ ОБЩЕЖИТИЯ");
            int num = util::readInt("  Номер общежития (1-999): ", 1, 999);
            if (ui::sys().findDorm(num)) throw ValidationException("Общежитие с таким номером уже существует");
            std::string addr = util::readLine("  Адрес: ", false, 80);
            std::string head = util::readName("  ФИО заведующей: ");
            int places = util::readInt("  Количество мест (1-10000): ", 1, 10000);
            std::cout << "\n  Тип общежития:\n    1) Блочный\n    2) Коридорный\n";
            int t = util::readInt("  Выберите тип (1-2): ", 1, 2);

            ui::sys().addDorm(std::make_unique<Dormitory>(num, addr, head, places,
                t == 1 ? DormType::Block : DormType::Corridor));
            ui::ok("Общежитие №" + std::to_string(num) + " добавлено.");
            util::waitKey();
        }
        else if (c == 2) {
            ui::header("РЕДАКТИРОВАНИЕ ОБЩЕЖИТИЯ");
            int num = util::readInt("  Номер общежития (1-999): ", 1, 999);
            Dormitory* d = ui::sys().findDorm(num);
            if (!d || d->isPlaceholder()) throw NotFoundException("Общежитие не найдено");
            ui::printDormCard(*d);
            std::cout << '\n';
            util::printHint("(Enter — оставить текущее значение)");
            std::cout << '\n';
            ui::applyOptional(util::readLine("  Адрес [" + d->address() + "]: ", true),
                [d](const std::string& v) { d->setAddress(v); });
            ui::applyOptional(util::readLine("  Заведующая [" + d->headFio() + "]: ", true),
                [d](const std::string& v) { d->setHeadFio(v); });
            ui::applyOptional(util::readLine("  Количество мест [" + std::to_string(d->totalPlaces()) + "]: ", true),
                [d](const std::string& v) { d->setTotalPlaces(util::toInt(v)); });
            ui::applyOptional(util::readLine("  Тип (1-блочный, 2-коридорный) [" + Dormitory::typeName(d->type()) + "]: ", true),
                [d](const std::string& v) {
                    int t = util::toInt(v);
                    if (t != 1 && t != 2) throw ValidationException("Тип: 1 или 2");
                    d->setType(t == 1 ? DormType::Block : DormType::Corridor);
                });
            ui::sys().save();
            ui::ok("Данные общежития сохранены.");
            util::waitKey();
        }
        else if (c == 3) {
            ui::header("УДАЛЕНИЕ ОБЩЕЖИТИЯ");
            int num = util::readInt("  Номер общежития (1-999): ", 1, 999);
            if (ui::confirm("Удалить общежитие №" + std::to_string(num) + " и выселить жильцов?")) {
                ui::sys().removeDorm(num);
                ui::ok("Общежитие удалено.");
            }
            util::waitKey();
        }
        else if (c == 4) {
            util::clearScreen();
            util::printHeader("СБРОС ФАЙЛА ОБЩЕЖИТИЙ", util::CLR_ERROR);
            std::cout << "\n  Все данные будут сброшены к начальным значениям. Студенты будут выселены.\n";
            if (ui::confirm("Вы уверены?")) {
                ui::sys().resetDorms();
                ui::ok("Файл сброшен к начальным значениям.");
            }
            else {
                util::printHint("Операция отменена.");
            }
            util::waitKey();
        }
        return true;
    }

    bool AdminRequestsMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) {
            while (true) {
                auto pending = ui::sys().pendingRequests();
                ui::header("ОЖИДАЮЩИЕ ЗАЯВКИ СТУДЕНТОВ");
                ui::printRequests(pending);
                if (pending.empty()) { util::waitKey(); return true; }
                int id = util::readInt("  ID заявки для обработки (0 = назад): ", 0, 99999);
                if (id == 0) return true;

                const Request* chosen = ui::sys().requests().findById(id);
                if (!chosen || chosen->status() != RequestStatus::Pending)
                    throw NotFoundException("Ожидающая заявка с ID=" + std::to_string(id) + " не найдена");

                if (const Student* st = ui::sys().students().findById(chosen->studentId())) {
                    util::setColor(util::CLR_INFO);
                    std::cout << "\n  Данные студента:\n";
                    util::setColor(util::CLR_NORMAL);
                    ui::printStudentDetails(*st);
                }
                std::cout << '\n';
                int act = util::readInt("  [1] Подтвердить и выполнить  [2] Отклонить  [0] Назад: ", 0, 2);
                if (act == 0) continue;
                std::string comment = util::readLine("  Комментарий для студента (Enter = без комментария): ", true, 80);
                if (act == 1) {
                    ui::sys().approveRequest(id, comment);
                    ui::ok("Заявка подтверждена и выполнена.");
                }
                else {
                    ui::sys().rejectRequest(id, comment);
                    ui::ok("Заявка отклонена.");
                }
                util::waitKey();
            }
        }
        else if (c == 2) {
            ui::header("ЖУРНАЛ ВСЕХ ЗАЯВОК");
            std::vector<const Request*> all;
            for (const auto& r : ui::sys().requests().all()) all.push_back(r.get());
            ui::printRequests(all);
            util::waitKey();
        }
        return true;
    }

    bool AllocationMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) {
            ui::header("РАСПРЕДЕЛЕНИЕ МЕСТ В ОБЩЕЖИТИЯХ");
            if (ui::sys().students().empty()) throw ValidationException("Нет зарегистрированных студентов");
            AllocationResult res = ui::sys().runAllocation();
            ReportBuffer rep(report::allocation(res, ui::sys().dorms(), PriorityStrategy().name()));
            util::printSuccess("\n  Заселено студентов: " + std::to_string(res.settled.size()));
            util::printHint("Не заселено студентов: " + std::to_string(res.rejected.size()));
            std::cout << '\n' << rep;
            rep.saveTo("raspredelenie.txt");
            util::printHint("Отчёт сохранён в файл raspredelenie.txt");
            util::waitKey();
        }
        else if (c == 2) {
            ui::header("РУЧНОЕ ЗАСЕЛЕНИЕ / ВЫСЕЛЕНИЕ");
            ui::printStudents(allStudentPtrs());
            int id = util::readInt("  ID студента (0 = назад): ", 0, 99999);
            if (id == 0) return true;
            int act = util::readInt("  [1] Заселить в общежитие  [2] Выселить  [0] Назад: ", 0, 2);
            if (act == 1) {
                int dormNum = util::readInt("  Номер общежития: ", 1, 999);
                ui::sys().settleStudentManually(id, dormNum);
                ui::ok("Студент заселён в общежитие №" + std::to_string(dormNum));
            }
            else if (act == 2) {
                ui::sys().evictStudentManually(id);
                ui::ok("Студент выселен.");
            }
            util::waitKey();
        }
        else if (c == 3) {
            ui::header("СВОДНЫЙ ОТЧЁТ ПО ОБЩЕЖИТИЯМ И ОЧЕРЕДИ");
            ReportBuffer rep(report::summary(ui::sys().students(), ui::sys().dorms()));
            std::cout << rep;
            if (ui::confirm("Сохранить отчёт в summary_report.txt?")) {
                rep.saveTo("summary_report.txt");
                ui::ok("Отчёт сохранён в summary_report.txt");
            }
            util::waitKey();
        }
        return true;
    }

    bool ApproveAdminsMenu::handle(int c) {
        if (c == 0) return false;
        if (c == 1) {
            while (true) {
                auto pending = ui::sys().admins().filter([](const Admin& a) { return !a.isApproved(); });
                ui::header("ПОДТВЕРЖДЕНИЕ ЗАЯВОК АДМИНИСТРАТОРОВ");
                ui::printAdmins(pending);
                if (pending.empty()) { util::waitKey(); return true; }
                int id = util::readInt("  ID заявки администратора (0 = назад): ", 0, 99999);
                if (id == 0) return true;
                const Admin* chosen = ui::sys().admins().findById(id);
                if (!chosen || chosen->isApproved()) throw NotFoundException("Ожидающая заявка не найдена");
                std::cout << '\n';
                for (const auto& kv : chosen->describe())
                    util::printField(kv.first, kv.second);
                std::cout << '\n';
                bool accept = ui::confirm("Подтвердить администратора (нет — отклонить заявку)?");
                ui::sys().approveAdmin(id, accept);
                ui::ok(accept ? "Администратор подтверждён." : "Заявка отклонена и удалена.");
                util::waitKey();
            }
        }
        else if (c == 2) {
            ui::header("СПИСОК АДМИНИСТРАТОРОВ");
            std::vector<const Admin*> all;
            for (const auto& a : ui::sys().admins().all()) all.push_back(a.get());
            ui::printAdmins(all);
            util::waitKey();
        }
        else if (c == 3) {
            ui::doRegisterAdmin(true);
        }
        else if (c == 4) {
            ui::header("УДАЛЕНИЕ АДМИНИСТРАТОРА");
            std::vector<const Admin*> all;
            for (const auto& a : ui::sys().admins().all()) all.push_back(a.get());
            ui::printAdmins(all);
            int id = util::readInt("  ID администратора (0 = назад): ", 0, 99999);
            if (id && ui::confirm("Удалить администратора?")) {
                ui::sys().removeAdmin(id);
                ui::ok("Администратор удалён.");
            }
            util::waitKey();
        }
        return true;
    }

    std::string AdminMenu::subtitle() const {
        const Admin* a = ui::sys().currentAdmin();
        if (!a) return "";
        return "[ " + a->role() + " ] " + a->fullName() + " (" + a->login() + ")";
    }

    std::vector<std::string> AdminMenu::items() const {
        int pendingReq = static_cast<int>(ui::sys().pendingRequests().size());
        return {
            "Просмотр студентов",
            "Поиск и фильтрация (с ограничениями)",
            "Сортировка студентов",
            "Управление студентами",
            "Просмотр общежитий и мест",
            "Управление общежитиями",
            "Заявки студентов (ожидает: " + std::to_string(pendingReq) + ")",
            "Распределение мест",
            "Формирование отчётности"
        };
    }

    std::vector<util::MenuSection> AdminMenu::sections() const {
        return { {0, "СТУДЕНТЫ"}, {4, "ОБЩЕЖИТИЯ"}, {6, "РАСПРЕДЕЛЕНИЕ И ЗАЯВКИ"},
                {8, "ОТЧЁТНОСТЬ"} };
    }

    bool AdminMenu::handle(int c) {
        switch (c) {
        case 0: ui::sys().logout(); return false;
        case 1: ViewUsersMenu().run(); break;
        case 2: FilterSearchMenu().run(); break;
        case 3: SortStudentsMenu().run(); break;
        case 4: ManageUsersMenu().run(); break;
        case 5: DormInfoMenu().run(); break;
        case 6: ManageDormsMenu().run(); break;
        case 7: AdminRequestsMenu().run(); break;
        case 8: AllocationMenu().run(); break;
        case 9: showStudentReport(); break;
        }
        return true;
    }

    std::vector<std::string> MainAdminMenu::items() const {
        auto list = AdminMenu::items();
        int pendingAdm = static_cast<int>(ui::sys().admins().filter([](const Admin& a) { return !a.isApproved(); }).size());
        list.push_back("Заявки и управление администраторами (ожидает: " + std::to_string(pendingAdm) + ")");
        return list;
    }

    std::vector<util::MenuSection> MainAdminMenu::sections() const {
        auto list = AdminMenu::sections();
        list.push_back({ 9, "АДМИНИСТРИРОВАНИЕ" });
        return list;
    }

    bool MainAdminMenu::handle(int c) {
        if (c == 10) {
            ApproveAdminsMenu().run();
            return true;
        }
        return AdminMenu::handle(c);
    }

} 
