#include "Entities.h"

namespace dorm {

    int Entity::totalCreated_ = 0;
    int Entity::liveObjects_ = 0;

    Entity::Entity(int id) : id_(id) {
        ++totalCreated_;
        ++liveObjects_;
    }
    Entity::Entity(const Entity& o) : id_(o.id_) {
        ++totalCreated_;
        ++liveObjects_;
    }
    Entity::~Entity() { --liveObjects_; }

    int Entity::created() { return totalCreated_; }
    int Entity::liveCount() { return liveObjects_; }

    int Entity::toInt(const std::string& s) {
        try {
            size_t p = 0;
            int v = std::stoi(s, &p);
            if (p != s.size()) throw 1;
            return v;
        }
        catch (...) {
            throw StorageException("Ожидалось целое число: '" + s + "'");
        }
    }

    double Entity::toDouble(const std::string& s) {
        std::string copy = s;
        for (char& ch : copy) if (ch == ',') ch = '.';
        try {
            size_t p = 0;
            double v = std::stod(copy, &p);
            if (p != copy.size()) throw 1;
            return v;
        }
        catch (...) {
            throw StorageException("Ожидалось число: '" + s + "'");
        }
    }

    void Entity::need(const std::vector<std::string>& f, size_t n) {
        if (f.size() < n) throw StorageException("Неверное число полей в записи");
    }

    std::istream& operator>>(std::istream& is, Entity& e) {
        std::string line;
        if (!std::getline(is, line)) return is;
        try {
            e.deserialize(util::split(util::trim(line)));
        }
        catch (const DormException&) {
            is.setstate(std::ios::failbit);
        }
        return is;
    }


    void Person::setFullName(const std::string& n) {
        std::string text = util::trim(n);
        if (!util::isValidName(text))
            throw ValidationException("ФИО: только буквы, пробел и дефис (до 60 символов)");
        fullName_ = text;
    }


    void User::setLogin(const std::string& l) {
        std::string text = util::trim(l);
        if (!util::isValidLogin(text))
            throw ValidationException("Логин: от 3 до 20 символов (латинские буквы, цифры и '_')");
        login_ = text;
    }

    void User::setPassword(const std::string& plain) {
        if (plain.empty()) throw ValidationException("Пароль не должен быть пустым");
        passHash_ = util::makePasswordHash(plain);
    }

    bool User::checkPassword(const std::string& plain) const {
        return !passHash_.empty() && util::verifyPassword(plain, passHash_);
    }

    Entity::FieldList User::describe() const {
        return {
            { "ID", std::to_string(id()) },
            { "ФИО", fullName_ },
            { "Логин", login_ },
            { "Роль", role() }
        };
    }

    AcademicRecord::AcademicRecord(double score, bool petition, bool debt)
        : score_(minScore()), petition_(petition), debt_(debt) {
        setScore(score);
    }

    void AcademicRecord::setScore(double value) {
        if (value < minScore() || value > maxScore())
            throw ValidationException("Средний балл должен быть от 4.0 до 10.0");
        score_ = value;
    }

    std::string Privilege::categoryName(PrivilegeCategory value) {
        switch (value) {
        case PrivilegeCategory::Extraordinary: return "Внеочередное";
        case PrivilegeCategory::Priority:      return "Первоочередное";
        case PrivilegeCategory::Foreign:       return "Иностранный гражданин";
        default:                               return "Нет";
        }
    }

    int Privilege::subtypeCount(PrivilegeCategory value) {
        if (value == PrivilegeCategory::Extraordinary) return 4;
        if (value == PrivilegeCategory::Priority) return 2;
        return 0;
    }

    std::string Privilege::subtypeName(PrivilegeCategory value, int subtypeNumber) {
        if (value == PrivilegeCategory::Extraordinary) {
            switch (subtypeNumber) {
            case 1: return "Чернобыльское удостоверение";
            case 2: return "Дети-сироты";
            case 3: return "Банк одарённой молодёжи";
            case 4: return "Целевое";
            }
        }
        else if (value == PrivilegeCategory::Priority) {
            switch (subtypeNumber) {
            case 1: return "Молодая семья";
            case 2: return "Из многодетной семьи";
            }
        }
        return "";
    }

    void Privilege::set(PrivilegeCategory category) {
        if (subtypeCount(category) > 0)
            throw ValidationException("Для данной категории требуется указать вид льготы");
        set(category, 0);
    }

    void Privilege::set(PrivilegeCategory category, int subtype) {
        if (category == PrivilegeCategory::None) { clear(); return; }
        int count = subtypeCount(category);
        if (count == 0) subtype = 0;
        else if (subtype < 1 || subtype > count) throw ValidationException("Неверный вид льготы");
        category_ = category;
        subtype_ = subtype;
    }

    std::string Privilege::toString() const {
        if (!isSet()) return "Нет";
        std::string res = categoryName(category_);
        if (subtype_ > 0) res += " (" + subtypeName(category_, subtype_) + ")";
        return res;
    }


    const int Student::NOT_SETTLED;

    Student::Student(int id, const std::string& login, const std::string& fullName)
        : User(id, "", "", "") {
        setLogin(login);
        setFullName(fullName);
    }

    void Student::setCourse(int value) {
        if (value < 1 || value > 5) throw ValidationException("Курс должен быть от 1 до 5");
        course_ = value;
    }

    void Student::setAge(int value) {
        if (value < 1 || value > 100) throw ValidationException("Введите возраст от 1 до 100");
        if (value < 16)
            throw ValidationException("Вы ещё не можете являться студентом данного ВУЗа. Ждём вас в ближайшем будущем!");
        age_ = value;
    }

    void Student::setFaculty(const std::string& value) {
        std::string text = util::trim(value);
        if (!util::isValidName(text)) throw ValidationException("Факультет: только буквы, пробел и дефис");
        faculty_ = text;
    }

    int Student::getPriority() const {
        if (course_ == 1) return 1;
        if (record_.hasDebt()) return NOT_SETTLED;
        if (age_ < 18) return 2;
        if (privilege_.isSet()) {
            if (privilege_.category() == PrivilegeCategory::Foreign) return 3;
            if (privilege_.category() == PrivilegeCategory::Extraordinary) return 4;
            return 5;
        }
        if (record_.score() >= AcademicRecord::settleScore())
            return record_.hasPetition() ? 6 : 7;
        return NOT_SETTLED;
    }

    std::string Student::notSettledReason() const {
        if (record_.hasDebt() && course_ != 1) return "Академическая задолженность";
        if (!canBeSettled()) return "Балл ниже 8.0, льгот нет";
        return "Нет свободных мест";
    }

    Entity::FieldList Student::describe() const {
        FieldList f = User::describe();
        f.emplace_back("Возраст", std::to_string(age_));
        f.emplace_back("Курс", std::to_string(course_));
        f.emplace_back("Факультет", faculty_);
        f.emplace_back("Средний балл", util::fmt(record_.score(), 2));
        f.emplace_back("Ходатайка", record_.hasPetition() ? "Да" : "Нет");
        f.emplace_back("Акад. задолженность", record_.hasDebt() ? "Да" : "Нет");
        f.emplace_back("Льготы", privilege_.toString());
        f.emplace_back("Приоритет заселения", canBeSettled() ? std::to_string(getPriority()) : "Не подлежит");
        f.emplace_back("Статус заселения", settled_ ? "Заселён (общежитие №" + std::to_string(dormNumber_) + ")" : "Не заселён");
        return f;
    }

    std::string Student::serialize() const {
        return "STUDENT;" + std::to_string(id()) + ";" + login_ + ";" + passHash_ + ";" + fullName_ + ";" +
            (active_ ? "1" : "0") + ";" + std::to_string(course_) + ";" + std::to_string(age_) + ";" + faculty_ + ";" +
            util::fmt(record_.score(), 2) + ";" + (record_.hasPetition() ? "1" : "0") + ";" +
            (record_.hasDebt() ? "1" : "0") + ";" + std::to_string(static_cast<int>(privilege_.category())) + ";" +
            std::to_string(privilege_.subtype()) + ";" + (settled_ ? "1" : "0") + ";" + std::to_string(dormNumber_);
    }

    void Student::deserialize(const std::vector<std::string>& f) {
        need(f, 16);
        if (f[0] != "STUDENT") throw StorageException("Ожидалась запись STUDENT");
        setId(toInt(f[1]));
        setLogin(f[2]);
        passHash_ = f[3];
        if (passHash_.find('$') == std::string::npos) throw StorageException("Некорректный хеш пароля");
        setFullName(f[4]);
        active_ = (f[5] == "1");
        setCourse(toInt(f[6]));
        setAge(toInt(f[7]));
        setFaculty(f[8]);
        record_.setScore(toDouble(f[9]));
        record_.setPetition(f[10] == "1");
        record_.setDebt(f[11] == "1");
        int cat = toInt(f[12]);
        if (cat < 0 || cat > 3) throw StorageException("Некорректная категория льготы");
        privilege_.set(static_cast<PrivilegeCategory>(cat), toInt(f[13]));
        int dormNum = toInt(f[15]);
        if (dormNum < 0) throw StorageException("Некорректный номер общежития");
        if (f[14] == "1" && dormNum > 0) settle(dormNum);
        else evict();
    }

    std::unique_ptr<Student> Student::fromLine(const std::string& line) {
        return parseEntity<Student>(line);
    }

    bool operator<(const Student& a, const Student& b) {
        if (a.getPriority() != b.getPriority()) return a.getPriority() < b.getPriority();
        return a.record_.score() > b.record_.score();
    }

    bool operator==(const Student& a, const Student& b) { return a.id() == b.id(); }


    Admin::Admin(int id, const std::string& login, const std::string& fullName)
        : User(id, "", "", "") {
        setLogin(login);
        setFullName(fullName);
    }

    void Admin::setPosition(const std::string& value) {
        std::string text = util::trim(value);
        if (util::contains(text, "студент") || util::contains(text, "student"))
            throw ValidationException("Сперва закончите высшее учреждение. Лучший ВУЗ — БГУИР!");
        if (!util::isValidName(text) || util::visualLen(text) > 40)
            throw ValidationException("Должность: только буквы, пробел и дефис (до 40 символов)");
        position_ = text;
    }

    void Admin::setPhone(const std::string& value) {
        std::string text = util::trim(value);
        if (!util::isValidPhone(text))
            throw ValidationException("Телефон: только цифры и '+' в начале, от 7 до 16 символов");
        phone_ = text;
    }

    void Admin::setEmail(const std::string& value) {
        std::string text = util::trim(value);
        if (!util::isValidEmail(text)) throw ValidationException("Некорректный адрес электронной почты");
        email_ = text;
    }

    void Admin::setEducation(Education value) {
        if (value == Education::Secondary)
            throw ValidationException("Вы не можете быть администратором. Требуется высшее образование.");
        education_ = value;
    }

    std::string Admin::educationName(Education value) {
        return value == Education::Higher ? "Высшее" : "Среднее";
    }

    Entity::FieldList Admin::describe() const {
        FieldList f = User::describe();
        f.emplace_back("Должность", position_);
        f.emplace_back("Телефон", phone_);
        f.emplace_back("Email", email_);
        f.emplace_back("Образование", educationName(education_));
        f.emplace_back("Статус", approved_ ? "Подтверждён" : "Ожидает подтверждения");
        return f;
    }

    std::string Admin::serialize() const {
        return tag() + ";" + std::to_string(id()) + ";" + login_ + ";" + passHash_ + ";" + fullName_ + ";" +
            (active_ ? "1" : "0") + ";" + position_ + ";" + phone_ + ";" + email_ + ";" +
            (education_ == Education::Higher ? "2" : "1") + ";" + (approved_ ? "1" : "0");
    }

    void Admin::deserialize(const std::vector<std::string>& f) {
        need(f, 11);
        if (f[0] != tag()) throw StorageException("Некорректный тег администратора");
        setId(toInt(f[1]));
        setLogin(f[2]);
        passHash_ = f[3];
        if (passHash_.find('$') == std::string::npos) throw StorageException("Некорректный хеш пароля");
        setFullName(f[4]);
        active_ = (f[5] == "1");
        setPosition(f[6]);
        setPhone(f[7]);
        setEmail(f[8]);
        int edu = toInt(f[9]);
        if (edu != 1 && edu != 2) throw StorageException("Некорректное образование");
        education_ = (edu == 2) ? Education::Higher : Education::Secondary;
        approved_ = (f[10] == "1");
    }

    std::unique_ptr<Admin> Admin::fromLine(const std::string& line) {
        auto f = util::split(line);
        if (f.size() < 11) throw StorageException("Неверное число полей администратора");
        if (f[0] == "MAIN") return parseEntity<MainAdmin>(line);
        return parseEntity<Admin>(line);
    }

    MainAdmin::MainAdmin(int id, const std::string& login, const std::string& fullName)
        : Admin(id, login, fullName) {
        setApproved(true);
        setPosition("Главный администратор");
    }


    Dormitory::Dormitory(int number, const std::string& address, const std::string& headFio,
        int totalPlaces, DormType type)
        : Entity(number) {
        if (number < 1 || number > 999)
            throw ValidationException("Номер общежития должен быть от 1 до 999");
        setAddress(address);
        setHeadFio(headFio);
        setTotalPlaces(totalPlaces);
        setType(type);
    }

    void Dormitory::setAddress(const std::string& value) {
        std::string text = util::trim(value);
        if (text.empty() || util::visualLen(text) > 80)
            throw ValidationException("Адрес: от 1 до 80 символов");
        address_ = text;
    }

    void Dormitory::setHeadFio(const std::string& value) {
        std::string text = util::trim(value);
        if (!util::isValidName(text))
            throw ValidationException("ФИО заведующей: только буквы, пробел и дефис");
        headFio_ = text;
    }

    void Dormitory::setTotalPlaces(int value) {
        if (value < 1 || value > 10000)
            throw ValidationException("Количество мест: от 1 до 10000");
        if (value < occupiedPlaces())
            throw ValidationException("Мест не может быть меньше, чем уже занято");
        totalPlaces_ = value;
    }

    void Dormitory::setType(DormType value) {
        if (value == DormType::None) throw ValidationException("Выберите тип общежития");
        type_ = value;
    }

    std::string Dormitory::typeName(DormType value) {
        if (value == DormType::Block) return "Блочный";
        if (value == DormType::Corridor) return "Коридорный";
        return "0";
    }

    Dormitory& Dormitory::operator+=(Student* student) {
        if (!student) throw ValidationException("Некорректный студент");
        if (freePlaces() <= 0)
            throw NoPlacesException("В общежитии №" + std::to_string(number()) + " нет свободных мест");
        residents_.push_back(student);
        return *this;
    }

    void Dormitory::removeResident(int studentId) {
        for (auto it = residents_.begin(); it != residents_.end();) {
            if (!*it || (*it)->id() == studentId) it = residents_.erase(it);
            else ++it;
        }
    }

    void Dormitory::removeResident(const Student* student) {
        if (student) removeResident(student->id());
    }

    Entity::FieldList Dormitory::describe() const {
        return {
            { "Номер", std::to_string(number()) },
            { "Адрес", address_ },
            { "Заведующая", headFio_ },
            { "Тип", typeName(type_) },
            { "Всего мест", std::to_string(totalPlaces_) },
            { "Занято", std::to_string(occupiedPlaces()) },
            { "Свободно", std::to_string(freePlaces()) }
        };
    }

    std::string Dormitory::serialize() const {
        return "DORM;" + std::to_string(number()) + ";" + address_ + ";" + headFio_ + ";" +
            std::to_string(totalPlaces_) + ";" + std::to_string(occupiedPlaces()) + ";" +
            std::to_string(static_cast<int>(type_));
    }

    void Dormitory::deserialize(const std::vector<std::string>& f) {
        need(f, 7);
        if (f[0] != "DORM") throw StorageException("Ожидалась запись DORM");
        int num = toInt(f[1]);
        int places = toInt(f[4]);
        int t = toInt(f[6]);
        if (num < 0 || num > 999 || t < 0 || t > 2)
            throw StorageException("Повреждённая запись общежития");
        if (num == 0) {
            setId(0); address_ = f[2]; headFio_ = f[3]; totalPlaces_ = 0; type_ = DormType::None;
            return;
        }
        setId(num);
        setAddress(f[2]);
        setHeadFio(f[3]);
        setTotalPlaces(places);
        setType(static_cast<DormType>(t));
    }

    std::unique_ptr<Dormitory> Dormitory::fromLine(const std::string& line) {
        return parseEntity<Dormitory>(line);
    }


    Request::Request(int id, int studentId, RequestType type, int targetDorm,
        std::string details, std::string date)
        : Entity(id), studentId_(studentId), type_(type), targetDorm_(targetDorm),
        details_(std::move(details)), status_(RequestStatus::Pending), createdDate_(std::move(date)) {
    }

    void Request::approve(const std::string& adminLogin, const std::string& comment) {
        status_ = RequestStatus::Approved;
        handledBy_ = adminLogin;
        adminComment_ = comment;
    }

    void Request::reject(const std::string& adminLogin, const std::string& comment) {
        status_ = RequestStatus::Rejected;
        handledBy_ = adminLogin;
        adminComment_ = comment;
    }

    std::string Request::typeName(RequestType t) {
        switch (t) {
        case RequestType::Settle:     return "Заселение";
        case RequestType::Transfer:   return "Переселение";
        case RequestType::Evict:      return "Выселение";
        case RequestType::DataUpdate: return "Обновление данных/льгот";
        }
        return "Неизвестно";
    }

    std::string Request::statusName(RequestStatus s) {
        switch (s) {
        case RequestStatus::Pending:   return "Ожидает подтверждения";
        case RequestStatus::Approved:  return "Подтверждена";
        case RequestStatus::Rejected:  return "Отклонена";
        case RequestStatus::Cancelled: return "Отозвана";
        }
        return "Неизвестно";
    }

    std::string Request::readableDetails() const {
        if (type_ != RequestType::DataUpdate) return details_.empty() ? "-" : details_;
        auto parts = util::split(details_, '|');
        if (parts.size() < 7) return details_;
        std::ostringstream os;
        os << "Курс=" << parts[0] << ", Балл=" << parts[1]
            << ", Ходат.=" << (parts[2] == "1" ? "Да" : "Нет")
            << ", Долг=" << (parts[3] == "1" ? "Да" : "Нет");
        int cat = 0, sub = 0;
        try { cat = std::stoi(parts[4]); sub = std::stoi(parts[5]); }
        catch (...) {}
        Privilege p;
        try { p.set(static_cast<PrivilegeCategory>(cat), sub); }
        catch (...) {}
        os << ", Льгота=" << p.toString();
        if (!parts[6].empty()) os << " (" << parts[6] << ")";
        return os.str();
    }

    Entity::FieldList Request::describe() const {
        return {
            { "ID заявки", std::to_string(id()) },
            { "ID студента", std::to_string(studentId_) },
            { "Тип", typeName(type_) },
            { "Общежитие", targetDorm_ > 0 ? "№" + std::to_string(targetDorm_) : "Любое свободное" },
            { "Детали", readableDetails() },
            { "Дата подачи", createdDate_ },
            { "Статус", statusName(status_) },
            { "Администратор", handledBy_.empty() ? "-" : handledBy_ },
            { "Ответ админа", adminComment_.empty() ? "-" : adminComment_ }
        };
    }

    std::string Request::serialize() const {
        return "REQ;" + std::to_string(id()) + ";" + std::to_string(studentId_) + ";" +
            std::to_string(static_cast<int>(type_)) + ";" + std::to_string(targetDorm_) + ";" +
            details_ + ";" + std::to_string(static_cast<int>(status_)) + ";" +
            createdDate_ + ";" + handledBy_ + ";" + adminComment_;
    }

    void Request::deserialize(const std::vector<std::string>& f) {
        need(f, 10);
        if (f[0] != "REQ") throw StorageException("Ожидалась запись REQ");
        setId(toInt(f[1]));
        studentId_ = toInt(f[2]);
        int t = toInt(f[3]);
        int s = toInt(f[6]);
        if (t < 1 || t > 4 || s < 0 || s > 3) throw StorageException("Некорректные поля заявки");
        type_ = static_cast<RequestType>(t);
        targetDorm_ = toInt(f[4]);
        details_ = f[5];
        status_ = static_cast<RequestStatus>(s);
        createdDate_ = f[7];
        handledBy_ = f[8];
        adminComment_ = f[9];
    }

    std::unique_ptr<Request> Request::fromLine(const std::string& line) {
        return parseEntity<Request>(line);
    }

} 
