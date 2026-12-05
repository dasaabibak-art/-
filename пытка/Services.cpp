#include "Services.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace dorm {

    
    std::vector<std::unique_ptr<SortStrategy>> allSortStrategies() {
        std::vector<std::unique_ptr<SortStrategy>> v;
        v.push_back(makeSort("По ФИО (А -> Я)", [](const Student* a, const Student* b) {
            return util::toLower(a->fullName()) < util::toLower(b->fullName());
            }));
        v.push_back(makeSort("По приоритету заселения (высший — первые)", [](const Student* a, const Student* b) {
            return *a < *b;
            }));
        v.push_back(makeSort("По среднему баллу (убывание)", [](const Student* a, const Student* b) {
            return a->record().score() > b->record().score();
            }));
        v.push_back(makeSort("По среднему баллу (возрастание)", [](const Student* a, const Student* b) {
            return a->record().score() < b->record().score();
            }));
        v.push_back(makeSort("По курсу (1 -> 5)", [](const Student* a, const Student* b) {
            if (a->course() != b->course()) return a->course() < b->course();
            return util::toLower(a->fullName()) < util::toLower(b->fullName());
            }));
        v.push_back(makeSort("По возрасту (возрастание)", [](const Student* a, const Student* b) {
            return a->age() < b->age();
            }));
        v.push_back(makeSort("По статусу заселения (заселённые — первые)", [](const Student* a, const Student* b) {
            if (a->isSettled() != b->isSettled()) return a->isSettled() > b->isSettled();
            return *a < *b;
            }));
        return v;
    }

    AllocationResult AllocationStrategy::allocate(Repository<Student>& students, Repository<Dormitory>& dorms) const {
        AllocationResult result;

        
        for (const auto& s : students.all()) s->evict();
        for (const auto& d : dorms.all()) d->clearResidents();

        
        std::vector<Student*> queue;
        for (const auto& s : students.all()) {
            if (!s->canBeSettled()) {
                result.rejected.emplace_back(s.get(), s->notSettledReason());
            }
            else {
                queue.push_back(s.get());
            }
        }

        
        std::stable_sort(queue.begin(), queue.end(),
            [this](const Student* a, const Student* b) { return before(*a, *b); });

        
        std::vector<Dormitory*> ordered;
        for (const auto& d : dorms.all()) ordered.push_back(d.get());
        std::sort(ordered.begin(), ordered.end(),
            [](const Dormitory* a, const Dormitory* b) { return a->number() < b->number(); });

        
        for (Student* st : queue) {
            bool placed = false;
            for (Dormitory* d : ordered) {
                if (d->isPlaceholder()) continue;
                try {
                    *d += st;
                    st->settle(d->number());
                    result.settled.push_back(st);
                    placed = true;
                    break;
                }
                catch (const NoPlacesException&) {
                    
                }
            }
            if (!placed) result.rejected.emplace_back(st, st->notSettledReason());
        }
        return result;
    }


    ReportBuffer::ReportBuffer() : data_(new char[1] { 0 }), size_(0) {}

    ReportBuffer::ReportBuffer(const std::string& s)
        : data_(new char[s.size() + 1]), size_(s.size()) {
        std::memcpy(data_, s.c_str(), size_ + 1);
    }

    ReportBuffer::ReportBuffer(const ReportBuffer& o)
        : ReportBuffer(std::string(o.c_str())) {
    }

    ReportBuffer::ReportBuffer(ReportBuffer&& o) noexcept
        : data_(o.data_), size_(o.size_) {
        o.data_ = nullptr;
        o.size_ = 0;
    }

    ReportBuffer& ReportBuffer::operator=(ReportBuffer o) noexcept {
        std::swap(data_, o.data_);
        std::swap(size_, o.size_);
        return *this;
    }

    ReportBuffer::~ReportBuffer() { delete[] data_; }

    void ReportBuffer::saveTo(const std::string& file) const {
        std::ofstream f(file);
        if (!f) throw StorageException("Не удалось создать файл отчёта: " + file);
        f << c_str();
        f.close();
        if (!f) throw StorageException("Ошибка записи отчёта: " + file);
    }

   
    namespace report {

        std::string allocation(const AllocationResult& res, const Repository<Dormitory>& dorms,
            const std::string& strategyName) {
            std::ostringstream os;
            os << "  ==========================================================================\n"
                << "  ОТЧЁТ О РАСПРЕДЕЛЕНИИ МЕСТ В ОБЩЕЖИТИЯХ\n"
                << "  ==========================================================================\n"
                << "  Алгоритм              : " << strategyName << '\n'
                << "  Дата формирования     : " << util::today() << '\n'
                << "  Заселено студентов    : " << res.settled.size() << '\n'
                << "  Не заселено студентов : " << res.rejected.size() << '\n'
                << "  --------------------------------------------------------------------------\n"
                << "  ЗАСЕЛЁННЫЕ СТУДЕНТЫ\n"
                << "  " << util::pad("№", 5) << util::pad("ФИО", 32) << util::pad("Курс", 6)
                << util::pad("Балл", 7) << util::pad("Приоритет", 11) << "Общежитие\n";
            int n = 0;
            for (const Student* s : res.settled) {
                os << "  " << util::pad(std::to_string(++n), 5) << util::pad(s->fullName(), 32)
                    << util::pad(std::to_string(s->course()), 6)
                    << util::pad(util::fmt(s->record().score(), 2), 7)
                    << util::pad(std::to_string(s->getPriority()), 11)
                    << "№" << s->dormNumber() << '\n';
            }
            if (res.settled.empty()) os << "  (никто не заселён)\n";

            os << "  --------------------------------------------------------------------------\n"
                << "  НЕ ЗАСЕЛЁННЫЕ СТУДЕНТЫ\n";
            for (const auto& kv : res.rejected) {
                os << "  " << util::pad(kv.first->fullName(), 34) << kv.second << '\n';
            }
            if (res.rejected.empty()) os << "  (все студенты заселены)\n";

            os << "  --------------------------------------------------------------------------\n"
                << "  ЗАГРУЖЕННОСТЬ ОБЩЕЖИТИЙ\n";
            for (const auto& d : dorms.all()) {
                if (d->isPlaceholder()) continue;
                os << "  Общежитие №" << d->number() << ": занято " << d->occupiedPlaces()
                    << " из " << d->totalPlaces() << " (свободно " << d->freePlaces() << ")\n";
            }
            os << "  ==========================================================================\n";
            return os.str();
        }

        std::string certificate(const Student& student, const Dormitory* dorm) {
            std::ostringstream os;
            os << "  ==========================================================================\n"
                << "  СПРАВКА О ЗАСЕЛЕНИИ В ОБЩЕЖИТИЕ\n"
                << "  ==========================================================================\n"
                << "  ФИО          : " << student.fullName() << '\n'
                << "  Факультет    : " << student.faculty() << '\n'
                << "  Курс         : " << student.course() << '\n'
                << "  Средний балл : " << util::fmt(student.record().score(), 2) << '\n'
                << "  --------------------------------------------------------------------------\n";
            if (student.isSettled() && dorm) {
                os << "  Статус       : ЗАСЕЛЁН\n"
                    << "  Общежитие    : №" << dorm->number() << '\n'
                    << "  Адрес        : " << dorm->address() << '\n'
                    << "  Заведующая   : " << dorm->headFio() << '\n'
                    << "  Тип          : " << Dormitory::typeName(dorm->type()) << '\n';
            }
            else {
                os << "  Статус       : НЕ ЗАСЕЛЁН\n"
                    << "  Причина      : " << student.notSettledReason() << '\n';
            }
            os << "  --------------------------------------------------------------------------\n"
                << "  Дата выдачи  : " << util::today() << '\n'
                << "  ==========================================================================\n";
            return os.str();
        }

        std::string summary(const Repository<Student>& students, const Repository<Dormitory>& dorms) {
            std::ostringstream os;
            int totalStudents = static_cast<int>(students.size());
            int settled = 0, withPriv = 0, withDebt = 0;
            std::map<int, int> byPriority;
            for (const auto& s : students.all()) {
                if (s->isSettled()) ++settled;
                if (s->privilege().isSet()) ++withPriv;
                if (s->record().hasDebt()) ++withDebt;
                ++byPriority[s->getPriority()];
            }

            int totalCap = 0, totalOcc = 0;
            for (const auto& d : dorms.all()) {
                if (d->isPlaceholder()) continue;
                totalCap += d->totalPlaces();
                totalOcc += d->occupiedPlaces();
            }

            os << "  ==========================================================================\n"
                << "  СВОДНЫЙ ОТЧЁТ ПО ОБЩЕЖИТИЯМ И ОЧЕРЕДИ\n"
                << "  ==========================================================================\n"
                << "  Всего студентов      : " << totalStudents << '\n'
                << "  Заселено             : " << settled << '\n'
                << "  Ожидает / не заселено: " << (totalStudents - settled) << '\n'
                << "  Со льготами          : " << withPriv << '\n'
                << "  С акад. долгом       : " << withDebt << '\n'
                << "  --------------------------------------------------------------------------\n"
                << "  РАСПРЕДЕЛЕНИЕ ПО ПРИОРИТЕТАМ\n";
            for (const auto& kv : byPriority) {
                std::string label = (kv.first == Student::NOT_SETTLED)
                    ? "Не подлежат заселению (99)"
                    : "Приоритет " + std::to_string(kv.first);
                os << "    " << util::pad(label, 32) << kv.second << " чел.\n";
            }
            os << "  --------------------------------------------------------------------------\n"
                << "  МЕСТА В ОБЩЕЖИТИЯХ: занято " << totalOcc << " из " << totalCap
                << " (свободно " << (totalCap - totalOcc) << ")\n"
                << "  Дата формирования  : " << util::today() << '\n'
                << "  ==========================================================================\n";
            return os.str();
        }

        static std::string studentRegistry(const DormSystem& system) {
            std::map<int, const Request*> settlementRequests;
            for (const auto& request : system.requests().all()) {
                if (request->type() != RequestType::Settle) continue;
                auto& latest = settlementRequests[request->studentId()];
                if (!latest || latest->id() < request->id()) latest = request.get();
            }

            using Row = std::array<std::string, 10>;
            const Row headers = { "ID", "ФИО", "Факультет", "Курс", "Балл", "Заселение", "Общежитие",
                                 "Дата заявки", "Статус заявки", "Льгота" };
            std::vector<Row> rows;
            rows.reserve(system.students().size());
            size_t settled = 0;
            for (const auto& student : system.students().all()) {
                std::string place = "—";
                if (student->isSettled()) {
                    ++settled;
                    place = "№" + std::to_string(student->dormNumber());
                    if (const Dormitory* dorm = system.findDorm(student->dormNumber())) {
                        place += ", " + dorm->address();
                    }
                }
                const auto found = settlementRequests.find(student->id());
                const Request* request = found == settlementRequests.end() ? nullptr : found->second;
                rows.push_back({ std::to_string(student->id()), student->fullName(), student->faculty(),
                                std::to_string(student->course()), util::fmt(student->record().score(), 2),
                                student->isSettled() ? "Заселён" : "Не заселён", place,
                                request ? request->createdDate() : "—",
                                request ? Request::statusName(request->status()) : "Не подавалась",
                                student->privilege().toString() });
            }

            std::array<size_t, headers.size()> widths{};
            for (size_t column = 0; column < widths.size(); ++column) {
                widths[column] = util::visualLen(headers[column]);
                for (const auto& row : rows) {
                    widths[column] = std::max(widths[column], util::visualLen(row[column]));
                }
            }

            std::ostringstream os;
            os << "ОТЧЁТ О ЗАСЕЛЕНИИ СТУДЕНТОВ\n"
                << "Всего: " << rows.size() << " | Заселено: " << settled
                << " | Не заселено: " << rows.size() - settled << '\n'
                << "Дата и статус относятся к последней заявке на заселение.\n\n";
            std::string divider = "+";
            for (size_t width : widths) divider += std::string(width + 2, '-') + '+';
            const auto printRow = [&](const Row& row) {
                os << '|';
                for (size_t column = 0; column < widths.size(); ++column) {
                    os << ' ' << util::pad(row[column], widths[column]) << " |";
                }
                os << '\n';
                };
            os << divider << '\n';
            printRow(headers);
            os << divider << '\n';
            for (const auto& row : rows) {
                printRow(row);
                os << divider << '\n';
            }
            if (rows.empty()) os << "Студентов пока нет.\n";
            return os.str();
        }

    } 


    DormSystem::DormSystem()
        : students_("students.txt", "# students.txt — студенты\n# STUDENT;id;login;hash;fio;active;course;age;faculty;score;petition;debt;priv_cat;priv_sub;settled;dorm\n"),
        admins_("admins.txt", "# admins.txt — администраторы\n# TAG;id;login;hash;fio;active;position;phone;email;edu;approved\n"),
        dorms_("dormitories.txt", "# dormitories.txt — общежития\n# DORM;number;address;head_fio;total_places;occupied;type\n"),
        requests_("requests.txt", "# requests.txt — заявки студентов на подтверждение\n# REQ;id;student_id;type;target_dorm;details;status;date;handled_by;admin_comment\n") {
    }

    void DormSystem::load() {
        lastWarning_.clear();
        int skipped = 0;
        skipped += admins_.load();
        skipped += dorms_.load();
        skipped += students_.load();
        skipped += requests_.load();
        if (skipped > 0)
            lastWarning_ = "Пропущено повреждённых записей в файлах: " + std::to_string(skipped) + ".";
        createDefaults();
        relink();
        save();
    }

    void DormSystem::save() const {
        admins_.save();
        dorms_.save();
        students_.save();
        requests_.save();
        tryRefreshStudentReport();
    }

    void DormSystem::refreshStudentReport() const {
        studentReportNeedsRefresh_ = true;
        const char* file = studentReportFile();
        const std::string temporary = std::string(file) + ".tmp";
        try {
            ReportBuffer(report::studentRegistry(*this)).saveTo(temporary);
#ifdef _WIN32
            const bool replaced = MoveFileExA(temporary.c_str(), file, MOVEFILE_REPLACE_EXISTING) != 0;
#else
            const bool replaced = std::rename(temporary.c_str(), file) == 0;
#endif
            if (!replaced) throw StorageException("Не удалось обновить файл отчёта: " + std::string(file));
        }
        catch (...) {
            std::remove(temporary.c_str());
            throw;
        }
        studentReportNeedsRefresh_ = false;
    }

    void DormSystem::tryRefreshStudentReport() const {
        // Отчёт производный. Если запись не удалась, повторяем при его открытии.
        try { refreshStudentReport(); }
        catch (const StorageException&) {}
    }

    std::string DormSystem::readStudentReport() const {
        if (studentReportNeedsRefresh_) refreshStudentReport();
        std::ifstream input(studentReportFile());
        if (!input) {
            refreshStudentReport();
            input.open(studentReportFile());
        }
        if (!input) throw StorageException("Не удалось открыть файл отчёта: " + std::string(studentReportFile()));
        std::ostringstream output;
        std::string line;
        while (std::getline(input, line)) output << line << '\n';
        if (input.bad() || !input.eof())
            throw StorageException("Ошибка чтения файла отчёта: " + std::string(studentReportFile()));
        return output.str();
    }

    void DormSystem::createDefaults() {
        if (!findAdminByLogin("admin")) {
            auto main = std::make_unique<MainAdmin>(nextAccountId(), "admin", "Главный Администратор");
            main->setPassword("admin123");
            main->setPhone("+375000000000");
            main->setEmail("admin@bsuir.by");
            admins_.add(std::move(main));
        }
        if (dorms_.empty()) {
            dorms_.add(std::make_unique<Dormitory>());
        }
    }

    void DormSystem::relink() {
        for (const auto& d : dorms_.all()) d->clearResidents();
        for (const auto& s : students_.all()) {
            if (!s->isSettled()) continue;
            Dormitory* d = findDorm(s->dormNumber());
            try {
                if (!d || d->isPlaceholder()) throw NotFoundException("Общежитие не найдено");
                *d += s.get();
            }
            catch (const DormException&) {
                s->evict();
            }
        }
    }

   
    User* DormSystem::login(const std::string& loginStr, const std::string& password) {
        if (util::trim(loginStr).empty()) throw AuthException("Введите логин");

        if (Admin* a = findAdminByLogin(loginStr)) {
            if (!a->checkPassword(password)) throw AuthException("Неверный логин или пароль");
            if (!a->active()) throw AuthException("Аккаунт заблокирован");
            if (!a->isApproved())
                throw AuthException("Ваша заявка ещё не подтверждена главным администратором");
            current_ = a;
            return a;
        }

        if (Student* s = findStudentByLogin(loginStr)) {
            if (!s->checkPassword(password)) throw AuthException("Неверный логин или пароль");
            if (!s->active()) throw AuthException("Аккаунт заблокирован");
            current_ = s;
            return s;
        }

        throw AuthException("Неверный логин или пароль");
    }

    bool DormSystem::loginExists(const std::string& loginStr) const {
        return findStudentByLogin(loginStr) != nullptr || findAdminByLogin(loginStr) != nullptr;
    }

    Student* DormSystem::findStudentByLogin(const std::string& loginStr) const {
        for (const auto& s : students_.all())
            if (util::equalsIgnoreCase(s->login(), loginStr)) return s.get();
        return nullptr;
    }

    Admin* DormSystem::findAdminByLogin(const std::string& loginStr) const {
        for (const auto& a : admins_.all())
            if (util::equalsIgnoreCase(a->login(), loginStr)) return a.get();
        return nullptr;
    }

    Dormitory* DormSystem::findDorm(int number) const {
        return dorms_.findById(number);
    }

    int DormSystem::nextAccountId() const {
        int m = std::max(students_.nextId(), admins_.nextId());
        for (const auto& r : requests_.all()) m = std::max(m, r->studentId() + 1);
        return m;
    }

    Student& DormSystem::registerStudent(std::unique_ptr<Student> student, const std::string& password,
        bool submitSettlementRequest) {
        if (loginExists(student->login()))
            throw ValidationException("Такой логин уже занят (регистр не учитывается)");
        const int studentId = nextAccountId();
        student->setId(studentId);
        student->setPassword(password);
        Student& ref = *student;
        students_.add(std::move(student));

        int requestId = 0;
        bool requestSaved = false;
        try {
            if (submitSettlementRequest) {
                requestId = enqueueRequest(studentId, RequestType::Settle, 0, "Подана при регистрации").id();
                requests_.save();
                requestSaved = true;
            }
            students_.save();
        }
        catch (...) {
            students_.remove(studentId);
            if (requestId != 0) requests_.remove(requestId);
            if (requestSaved) requests_.save();
            throw;
        }
        tryRefreshStudentReport();
        return ref;
    }

    Admin& DormSystem::registerAdmin(std::unique_ptr<Admin> admin, const std::string& password, bool autoApprove) {
        if (loginExists(admin->login()))
            throw ValidationException("Такой логин уже занят (регистр не учитывается)");
        admin->setId(nextAccountId());
        admin->setPassword(password);
        admin->setApproved(autoApprove);
        Admin& ref = *admin;
        admins_.add(std::move(admin));
        save();
        return ref;
    }

    void DormSystem::removeStudent(int studentId) {
        Student* s = students_.findById(studentId);
        if (!s) throw NotFoundException("Студент не найден");
        if (s->isSettled()) {
            if (Dormitory* d = findDorm(s->dormNumber())) d->removeResident(studentId);
        }
        requests_.removeIf([studentId](const std::unique_ptr<Request>& r) {
            return r->studentId() == studentId;
            });
        students_.remove(studentId);
        save();
    }

    void DormSystem::clearStudents() {
        for (const auto& d : dorms_.all()) d->clearResidents();
        students_.clear();
        requests_.clear();
        save();
    }

    void DormSystem::approveAdmin(int adminId, bool accept) {
        Admin* a = admins_.findById(adminId);
        if (!a) throw NotFoundException("Администратор не найден");
        if (accept) a->setApproved(true);
        else admins_.remove(adminId);
        save();
    }

    void DormSystem::removeAdmin(int adminId) {
        Admin* a = admins_.findById(adminId);
        if (!a) throw NotFoundException("Администратор не найден");
        if (a == current_) throw ValidationException("Нельзя удалить самого себя");
        if (a->canApproveAdmins()) throw ValidationException("Нельзя удалить главного администратора");
        admins_.remove(adminId);
        save();
    }

    void DormSystem::addDorm(std::unique_ptr<Dormitory> dorm) {
        if (findDorm(dorm->number()))
            throw ValidationException("Общежитие №" + std::to_string(dorm->number()) + " уже существует");
        dorms_.removeIf([](const std::unique_ptr<Dormitory>& d) { return d->isPlaceholder(); });
        dorms_.add(std::move(dorm));
        save();
    }

    void DormSystem::removeDorm(int number) {
        Dormitory* d = findDorm(number);
        if (!d || d->isPlaceholder()) throw NotFoundException("Общежитие не найдено");
        for (Student* st : d->residents()) {
            if (st) st->evict();
        }
        dorms_.remove(number);
        if (dorms_.empty()) dorms_.add(std::make_unique<Dormitory>());
        save();
    }

    void DormSystem::resetDorms() {
        dorms_.clear();
        dorms_.add(std::make_unique<Dormitory>());
        for (const auto& s : students_.all()) s->evict();
        save();
    }

    AllocationResult DormSystem::runAllocation() {
        PriorityStrategy strategy;
        AllocationResult res = strategy.allocate(students_, dorms_);
        save();
        return res;
    }

    void DormSystem::settleStudentManually(int studentId, int dormNumber) {
        Student* s = students_.findById(studentId);
        if (!s) throw NotFoundException("Студент не найден");
        if (!s->canBeSettled())
            throw ValidationException("Студент не может быть заселён: " + s->notSettledReason());
        Dormitory* target = findDorm(dormNumber);
        if (!target || target->isPlaceholder())
            throw NotFoundException("Общежитие №" + std::to_string(dormNumber) + " не найдено");
        if (s->isSettled() && s->dormNumber() == dormNumber)
            throw ValidationException("Студент уже заселён в общежитие №" + std::to_string(dormNumber));
        if (target->freePlaces() <= 0)
            throw NoPlacesException("В общежитии №" + std::to_string(dormNumber) + " нет свободных мест");

        if (s->isSettled()) {
            if (Dormitory* old = findDorm(s->dormNumber())) old->removeResident(s);
        }
        *target += s;
        s->settle(target->number());
        save();
    }

    void DormSystem::evictStudentManually(int studentId) {
        Student* s = students_.findById(studentId);
        if (!s) throw NotFoundException("Студент не найден");
        if (!s->isSettled()) throw ValidationException("Студент не заселён");
        if (Dormitory* d = findDorm(s->dormNumber())) d->removeResident(s);
        s->evict();
        save();
    }

    const Request& DormSystem::submitRequest(int studentId, RequestType type, int targetDorm,
        const std::string& details) {
        const Request& ref = enqueueRequest(studentId, type, targetDorm, details);
        save();
        return ref;
    }

    const Request& DormSystem::enqueueRequest(int studentId, RequestType type, int targetDorm,
        const std::string& details) {
        Student* s = students_.findById(studentId);
        if (!s) throw NotFoundException("Студент не найден");

        for (const auto& r : requests_.all()) {
            if (r->studentId() == studentId && r->type() == type && r->status() == RequestStatus::Pending) {
                throw ValidationException("У вас уже есть ожидающая заявка этого типа");
            }
        }

        if (type == RequestType::Settle && s->isSettled())
            throw ValidationException("Вы уже заселены (общежитие №" + std::to_string(s->dormNumber()) + ")");
        if ((type == RequestType::Transfer || type == RequestType::Evict) && !s->isSettled())
            throw ValidationException("Вы пока не заселены в общежитие");
        if (type == RequestType::Transfer && targetDorm == s->dormNumber())
            throw ValidationException("Вы уже проживаете в общежитии №" + std::to_string(targetDorm));

        if (targetDorm > 0) {
            Dormitory* d = findDorm(targetDorm);
            if (!d || d->isPlaceholder())
                throw NotFoundException("Общежитие №" + std::to_string(targetDorm) + " не найдено");
        }

        auto req = std::make_unique<Request>(requests_.nextId(), studentId, type, targetDorm,
            details, util::today());
        const Request& ref = *req;
        requests_.add(std::move(req));
        return ref;
    }

    void DormSystem::cancelRequest(int requestId, int studentId) {
        Request* r = requests_.findById(requestId);
        if (!r || r->studentId() != studentId) throw NotFoundException("Заявка не найдена");
        if (r->status() != RequestStatus::Pending)
            throw ValidationException("Можно отозвать только заявку в статусе «Ожидает подтверждения»");
        r->cancel();
        save();
    }

    void DormSystem::approveRequest(int requestId, const std::string& adminComment) {
        Request* r = requests_.findById(requestId);
        if (!r) throw NotFoundException("Заявка не найдена");
        if (r->status() != RequestStatus::Pending)
            throw ValidationException("Заявка уже обработана");
        Student* s = students_.findById(r->studentId());
        if (!s) throw NotFoundException("Студент по заявке не найден");

        std::string adminLogin = current_ ? current_->login() : "admin";

        if (r->type() == RequestType::Settle) {
            if (!s->canBeSettled())
                throw ValidationException("Заселение невозможно: " + s->notSettledReason());
            if (s->isSettled())
                throw ValidationException("Студент уже заселён в общежитие №" + std::to_string(s->dormNumber()));

            Dormitory* chosen = nullptr;
            if (r->targetDorm() > 0) {
                chosen = findDorm(r->targetDorm());
                if (!chosen || chosen->isPlaceholder())
                    throw NotFoundException("Указанное общежитие не найдено");
                if (chosen->freePlaces() <= 0)
                    throw NoPlacesException("В общежитии №" + std::to_string(chosen->number()) + " нет свободных мест");
            }
            else {
                std::vector<Dormitory*> ordered;
                for (const auto& d : dorms_.all())
                    if (!d->isPlaceholder()) ordered.push_back(d.get());
                std::sort(ordered.begin(), ordered.end(),
                    [](const Dormitory* a, const Dormitory* b) { return a->number() < b->number(); });
                for (Dormitory* d : ordered) {
                    if (d->freePlaces() > 0) { chosen = d; break; }
                }
                if (!chosen) throw NoPlacesException("Нет свободных мест ни в одном общежитии");
            }
            *chosen += s;
            s->settle(chosen->number());
        }
        else if (r->type() == RequestType::Transfer) {
            if (!s->isSettled()) throw ValidationException("Студент не заселён");
            Dormitory* target = findDorm(r->targetDorm());
            if (!target || target->isPlaceholder())
                throw NotFoundException("Целевое общежитие не найдено");
            if (target->freePlaces() <= 0)
                throw NoPlacesException("В общежитии №" + std::to_string(target->number()) + " нет свободных мест");
            if (Dormitory* old = findDorm(s->dormNumber())) old->removeResident(s->id());
            *target += s;
            s->settle(target->number());
        }
        else if (r->type() == RequestType::Evict) {
            if (!s->isSettled()) throw ValidationException("Студент уже не заселён");
            if (Dormitory* old = findDorm(s->dormNumber())) old->removeResident(s->id());
            s->evict();
        }
        else if (r->type() == RequestType::DataUpdate) {
            auto parts = util::split(r->details(), '|');
            if (parts.size() < 7) throw ValidationException("Некорректный формат данных в заявке");
            s->setCourse(util::toInt(parts[0]));
            s->record().setScore(util::toDouble(parts[1]));
            s->record().setPetition(parts[2] == "1");
            s->record().setDebt(parts[3] == "1");
            int cat = util::toInt(parts[4]);
            int sub = util::toInt(parts[5]);
            s->privilege().set(static_cast<PrivilegeCategory>(cat), sub);
        }

        r->approve(adminLogin, adminComment);
        save();
    }

    void DormSystem::rejectRequest(int requestId, const std::string& adminComment) {
        Request* r = requests_.findById(requestId);
        if (!r) throw NotFoundException("Заявка не найдена");
        if (r->status() != RequestStatus::Pending)
            throw ValidationException("Заявка уже обработана");
        std::string adminLogin = current_ ? current_->login() : "admin";
        r->reject(adminLogin, adminComment);
        save();
    }

    std::vector<const Request*> DormSystem::requestsForStudent(int studentId) const {
        return requests_.filter([studentId](const Request& r) { return r.studentId() == studentId; });
    }

    std::vector<const Request*> DormSystem::pendingRequests() const {
        return requests_.filter([](const Request& r) { return r.status() == RequestStatus::Pending; });
    }

} 
