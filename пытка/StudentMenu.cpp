#include "Menu.h"
#include <iostream>

namespace dorm {

    
    std::string StudentMenu::subtitle() const {
        const Student* s = ui::sys().currentStudent();
        if (!s) return "";
        std::string st = s->isSettled()
            ? "Заселён: общежитие №" + std::to_string(s->dormNumber())
            : "Не заселён";
        auto myReqs = ui::sys().requestsForStudent(s->id());
        int pending = 0;
        for (const Request* r : myReqs) if (r->status() == RequestStatus::Pending) ++pending;
        return s->fullName() + " | Статус: " + st + " | Заявок в ожидании: " + std::to_string(pending);
    }

    bool StudentMenu::handle(int c) {
        switch (c) {
        case 0: ui::sys().logout(); return false;
        case 1: StudentProfileMenu().run(); break;
        case 2: StudentDormMenu().run(); break;
        case 3: StudentRequestsMenu().run(); break;
        }
        return true;
    }

    bool StudentProfileMenu::handle(int c) {
        Student* s = ui::sys().currentStudent();
        if (!s || c == 0) return false;
        if (c == 1) {
            ui::header("МОИ ДАННЫЕ");
            ui::printStudentDetails(*s);
            util::waitKey();
        }
        else if (c == 2) {
            ui::header("РЕДАКТИРОВАНИЕ ЛИЧНЫХ ДАННЫХ",
                "Enter — оставить текущее значение; курс, балл, долг и льготы меняются через заявку администратору");
            ui::applyOptional(util::readLine("  ФИО [" + s->fullName() + "]: ", true),
                [s](const std::string& v) { s->setFullName(v); });
            ui::applyOptional(util::readLine("  Возраст [" + std::to_string(s->age()) + "]: ", true),
                [s](const std::string& v) { s->setAge(util::toInt(v)); });
            ui::applyOptional(util::readLine("  Факультет [" + s->faculty() + "]: ", true),
                [s](const std::string& v) { s->setFaculty(v); });
            ui::sys().save();
            ui::ok("Данные сохранены.");
            util::waitKey();
        }
        else if (c == 3) {
            ui::header("СМЕНА ПАРОЛЯ");
            std::string cur = util::readPassword("  Текущий пароль: ");
            if (!s->checkPassword(cur)) throw AuthException("Неверный текущий пароль");
            s->setPassword(ui::readConfirmedPassword());
            ui::sys().save();
            ui::ok("Пароль обновлён.");
            util::waitKey();
        }
        return true;
    }

    bool StudentDormMenu::handle(int c) {
        const Student* s = ui::sys().currentStudent();
        if (!s || c == 0) return false;
        if (c == 1) {
            ui::showAllDorms();
        }
        else if (c == 2) {
            ui::header("СПРАВКА О ЗАСЕЛЕНИИ");
            const Dormitory* d = s->isSettled() ? ui::sys().findDorm(s->dormNumber()) : nullptr;
            ReportBuffer rep(report::certificate(*s, d));
            std::cout << rep;
            std::string fn = "spravka_" + s->login() + ".txt";
            if (ui::confirm("Сохранить справку в файл " + fn + "?")) {
                rep.saveTo(fn);
                ui::ok("Справка сохранена в " + fn);
            }
            util::waitKey();
        }
        return true;
    }

    bool StudentRequestsMenu::handle(int c) {
        Student* s = ui::sys().currentStudent();
        if (!s || c == 0) return false;

        if (c == 1) {
            ui::header("ПОДАЧА ЗАЯВКИ НА ЗАСЕЛЕНИЕ");
            for (const Dormitory* d : ui::sortedDormPtrs())
                if (!d->isPlaceholder()) ui::printDormCard(*d);
            int dorm = util::readInt("\n  Желаемое общежитие (0 = любое подходящее): ", 0, 999);
            std::string comment = util::readLine("  Комментарий (Enter = пропустить): ", true, 80);
            const Request& r = ui::sys().submitRequest(s->id(), RequestType::Settle, dorm, comment);
            ui::ok("Заявка №" + std::to_string(r.id()) + " отправлена на подтверждение администратору.");
            util::waitKey();
        }
        else if (c == 2) {
            ui::header("ПОДАЧА ЗАЯВКИ НА ПЕРЕСЕЛЕНИЕ");
            for (const Dormitory* d : ui::sortedDormPtrs())
                if (!d->isPlaceholder()) ui::printDormCard(*d);
            int dorm = util::readInt("\n  Номер нового общежития: ", 1, 999);
            std::string comment = util::readLine("  Причина переселения: ", false, 80);
            const Request& r = ui::sys().submitRequest(s->id(), RequestType::Transfer, dorm, comment);
            ui::ok("Заявка №" + std::to_string(r.id()) + " отправлена на подтверждение администратору.");
            util::waitKey();
        }
        else if (c == 3) {
            ui::header("ПОДАЧА ЗАЯВКИ НА ВЫСЕЛЕНИЕ");
            std::string comment = util::readLine("  Причина выселения: ", false, 80);
            const Request& r = ui::sys().submitRequest(s->id(), RequestType::Evict, 0, comment);
            ui::ok("Заявка №" + std::to_string(r.id()) + " отправлена на подтверждение администратору.");
            util::waitKey();
        }
        else if (c == 4) {
            ui::header("ЗАПРОС НА ОБНОВЛЕНИЕ ДАННЫХ / ЛЬГОТ",
                "После подтверждения администратором данные в профиле будут обновлены.");
            int course = util::readInt("  Новый курс [" + std::to_string(s->course()) + "]: ", 1, 5);
            double score = util::readDouble("  Новый средний балл [" + util::fmt(s->record().score(), 2) + "]: ", 4.0, 10.0);
            bool petition = util::readYesNo("  Ходатайка");
            bool debt = util::readYesNo("  Академическая задолженность");
            Privilege priv;
            if (util::readYesNo("  Есть льготы")) ui::readPrivilegeInteractive(priv);
            std::string comment = util::readLine("  Комментарий / документ: ", true, 60);

            std::string details = std::to_string(course) + "|" + util::fmt(score, 2) + "|" +
                (petition ? "1" : "0") + "|" + (debt ? "1" : "0") + "|" +
                std::to_string(static_cast<int>(priv.category())) + "|" +
                std::to_string(priv.subtype()) + "|" + comment;
            const Request& r = ui::sys().submitRequest(s->id(), RequestType::DataUpdate, 0, details);
            ui::ok("Запрос №" + std::to_string(r.id()) + " отправлен на подтверждение администратору.");
            util::waitKey();
        }
        else if (c == 5) {
            ui::header("МОИ ЗАЯВКИ И ОТВЕТЫ АДМИНИСТРАТОРА");
            ui::printRequests(ui::sys().requestsForStudent(s->id()));
            util::waitKey();
        }
        else if (c == 6) {
            ui::header("ОТЗЫВ ЗАЯВКИ");
            auto list = ui::sys().requestsForStudent(s->id());
            ui::printRequests(list);
            if (!list.empty()) {
                int id = util::readInt("  ID заявки для отзыва (0 = назад): ", 0, 99999);
                if (id && ui::confirm("Отозвать заявку?")) {
                    ui::sys().cancelRequest(id, s->id());
                    ui::ok("Заявка отозвана.");
                }
            }
            util::waitKey();
        }
        return true;
    }

} 
