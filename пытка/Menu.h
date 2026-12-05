#pragma once
#include <utility>
#include <vector>
#include "Services.h"

namespace dorm {

    namespace ui {

        inline DormSystem& sys() { return DormSystem::instance(); }

        void header(const std::string& title, const std::string& subtitle = "");
        void printStudents(const std::vector<const Student*>& list);
        void printStudentDetails(const Student& s);
        void printDormCard(const Dormitory& d);
        void printAdmins(const std::vector<const Admin*>& list);
        void printRequests(const std::vector<const Request*>& list);

        bool confirm(const std::string& q);
        void ok(const std::string& m);
        void info(const std::string& m);

        std::vector<const Dormitory*> sortedDormPtrs();
        void showAllDorms();
        void readPrivilegeInteractive(Privilege& privilege);
        std::string readConfirmedPassword();
        void doRegisterStudent(bool byAdmin);
        void doRegisterAdmin(bool autoApprove);

        template <typename Setter>
        void applyOptional(const std::string& input, Setter setter) {
            if (input.empty()) return;
            try { setter(input); }
            catch (const DormException& e) {
                util::printError(std::string(e.what()) + " Не изменено.");
            }
        }

    } 

    class Menu {
    public:
        virtual ~Menu() = default;
        void run();

    protected:
        virtual std::string title() const = 0;
        virtual std::string subtitle() const { return ""; }
        virtual std::vector<std::string> items() const = 0;
        virtual std::vector<util::MenuSection> sections() const { return {}; }
        virtual std::string exitLabel() const { return "Назад"; }
        virtual bool handle(int choice) = 0;
    };


    class MainMenu : public Menu {
    protected:
        std::string title() const override { return "СИСТЕМА РАСПРЕДЕЛЕНИЯ МЕСТ В ОБЩЕЖИТИЯХ"; }
        std::vector<std::string> items() const override {
            return { "Вход в систему", "Регистрация" };
        }
        std::string exitLabel() const override { return "Выход из программы"; }
        bool handle(int c) override;
    };

    class RegisterMenu : public Menu {
    protected:
        std::string title() const override { return "РЕГИСТРАЦИЯ"; }
        std::vector<std::string> items() const override {
            return { "Регистрация студента", "Регистрация администратора (требует подтверждения)" };
        }
        std::string exitLabel() const override { return "Выход в главное меню"; }
        bool handle(int c) override;
    };



    class StudentProfileMenu : public Menu {
    protected:
        std::string title() const override { return "ПРОФИЛЬ СТУДЕНТА"; }
        std::vector<std::string> items() const override {
            return { "Просмотр данных и статуса заселения", "Редактировать личные данные", "Сменить пароль" };
        }
        bool handle(int c) override;
    };

    class StudentDormMenu : public Menu {
    protected:
        std::string title() const override { return "ОБЩЕЖИТИЯ И СПРАВКА"; }
        std::vector<std::string> items() const override {
            return { "Просмотр всех общежитий", "Справка о заселении (отчёт)" };
        }
        bool handle(int c) override;
    };

    class StudentRequestsMenu : public Menu {
    protected:
        std::string title() const override { return "ЗАЯВКИ АДМИНИСТРАТОРУ"; }
        std::vector<std::string> items() const override {
            return {
                "Подать заявку на заселение",
                "Подать заявку на переселение",
                "Подать заявку на выселение",
                "Запрос на изменение / подтверждение льготы или балла",
                "Мои заявки и ответы администратора",
                "Отозвать ожидающую заявку"
            };
        }
        bool handle(int c) override;
    };

    class StudentMenu : public Menu {
    protected:
        std::string title() const override { return "ЛИЧНЫЙ КАБИНЕТ СТУДЕНТА"; }
        std::string subtitle() const override;
        std::string exitLabel() const override { return "Выйти из аккаунта"; }
        std::vector<std::string> items() const override {
            return { "Профиль и личные данные", "Общежития и справка о заселении", "Заявки на подтверждение администратору" };
        }
        bool handle(int c) override;
    };



    class ViewUsersMenu : public Menu {
    protected:
        std::string title() const override { return "ПРОСМОТР ДАННЫХ ПОЛЬЗОВАТЕЛЕЙ"; }
        std::vector<std::string> items() const override {
            return { "В виде таблицы", "В виде подробной информации" };
        }
        bool handle(int c) override;
    };

    class FilterSearchMenu : public Menu {
    protected:
        std::string title() const override { return "ПОИСК И ФИЛЬТРАЦИЯ"; }
        std::vector<std::string> items() const override {
            return {
                "Поиск по ФИО (регистронезависимый)",
                "Поиск по факультету (регистронезависимый)",
                "Фильтр по льготам",
                "Фильтр по курсу",
                "Фильтр по диапазону среднего балла",
                "Фильтр по статусу заселения",
                "Комплексный фильтр (с сортировкой)"
            };
        }
        bool handle(int c) override;
    };

    class SortStudentsMenu : public Menu {
    protected:
        std::string title() const override { return "СОРТИРОВКА СТУДЕНТОВ"; }
        std::vector<std::string> items() const override;
        bool handle(int c) override;
    };

    class ManageUsersMenu : public Menu {
    protected:
        std::string title() const override { return "УПРАВЛЕНИЕ ПОЛЬЗОВАТЕЛЯМИ"; }
        std::vector<std::string> items() const override {
            return { "Добавить студента", "Редактировать данные студента", "Удалить студента", "Очистить файл студентов" };
        }
        bool handle(int c) override;
    };

    class DormPlacesMenu : public Menu {
    protected:
        std::string title() const override { return "КОЛИЧЕСТВО МЕСТ В ОБЩЕЖИТИИ"; }
        std::string subtitle() const override { return "Выберите номер общежития"; }
        std::vector<std::string> items() const override;
        bool handle(int c) override;
    };

    class DormInfoMenu : public Menu {
    protected:
        std::string title() const override { return "ПРОСМОТР ОБЩЕЖИТИЙ"; }
        std::vector<std::string> items() const override {
            return { "Данные по всем общежитиям", "Количество мест и жильцы по общежитиям" };
        }
        bool handle(int c) override;
    };

    class ManageDormsMenu : public Menu {
    protected:
        std::string title() const override { return "УПРАВЛЕНИЕ ОБЩЕЖИТИЯМИ"; }
        std::vector<std::string> items() const override {
            return { "Добавить общежитие", "Редактировать данные общежития", "Удалить общежитие", "Сброс файла к начальным значениям" };
        }
        bool handle(int c) override;
    };

    class AdminRequestsMenu : public Menu {
    protected:
        std::string title() const override { return "ЗАЯВКИ СТУДЕНТОВ (ПОДТВЕРЖДЕНИЕ)"; }
        std::vector<std::string> items() const override {
            return { "Ожидающие заявки (подтвердить / отклонить)", "Журнал всех заявок" };
        }
        bool handle(int c) override;
    };

    class AllocationMenu : public Menu {
    protected:
        std::string title() const override { return "РАСПРЕДЕЛЕНИЕ МЕСТ И ОТЧЁТЫ"; }
        std::vector<std::string> items() const override {
            return {
                "Запустить автоматическое распределение мест",
                "Ручное заселение / выселение студента",
                "Сводный отчёт по общежитиям и очереди"
            };
        }
        bool handle(int c) override;
    };

    class ApproveAdminsMenu : public Menu {
    protected:
        std::string title() const override { return "УПРАВЛЕНИЕ АДМИНИСТРАТОРАМИ"; }
        std::vector<std::string> items() const override {
            return {
                "Подтвердить заявки новых администраторов",
                "Список всех администраторов",
                "Добавить администратора",
                "Удалить администратора"
            };
        }
        bool handle(int c) override;
    };


    class AdminMenu : public Menu {
    protected:
        std::string title() const override { return "МЕНЮ АДМИНИСТРАТОРА"; }
        std::string subtitle() const override;
        std::string exitLabel() const override { return "Выйти из аккаунта"; }
        std::vector<std::string> items() const override;
        std::vector<util::MenuSection> sections() const override;
        bool handle(int c) override;
    };


    class MainAdminMenu : public AdminMenu {
    protected:
        std::string title() const override { return "МЕНЮ ГЛАВНОГО АДМИНИСТРАТОРА"; }
        std::vector<std::string> items() const override;
        std::vector<util::MenuSection> sections() const override;
        bool handle(int c) override;
    };

} 
