#pragma once
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "Util.h"

namespace dorm {

    enum class Role { Student, Admin, MainAdmin };
    enum class Education { Secondary = 1, Higher = 2 };
    enum class DormType { None = 0, Block = 1, Corridor = 2 };
    enum class PrivilegeCategory { None = 0, Extraordinary = 1, Priority = 2, Foreign = 3 };
    enum class RequestType { Settle = 1, Transfer = 2, Evict = 3, DataUpdate = 4 };
    enum class RequestStatus { Pending = 0, Approved = 1, Rejected = 2, Cancelled = 3 };


    class Entity {
    public:
        using FieldList = std::vector<std::pair<std::string, std::string>>;

        explicit Entity(int id = 0);
        Entity(const Entity& o);
        Entity& operator=(const Entity&) = default;
        virtual ~Entity();

        int id() const noexcept { return id_; }
        void setId(int id) { id_ = id; }

        virtual std::string serialize() const = 0;
        virtual void deserialize(const std::vector<std::string>& fields) = 0;
        virtual FieldList describe() const = 0;

        static int created();
        static int liveCount();

        friend std::ostream& operator<<(std::ostream& os, const Entity& e) { return os << e.serialize(); }
        friend std::istream& operator>>(std::istream& is, Entity& e);

    protected:
        static int toInt(const std::string& s);
        static double toDouble(const std::string& s);
        static void need(const std::vector<std::string>& f, size_t n);

    private:
        int id_;
        static int totalCreated_;
        static int liveObjects_;
    };

    template <typename T>
    std::unique_ptr<T> parseEntity(const std::string& line) {
        auto p = std::make_unique<T>();
        std::istringstream is(line);
        if (!(is >> *p)) throw StorageException("Ќеверный формат записи: " + line);
        return p;
    }


    class Person : public Entity {
    public:
        Person(int id = 0, std::string name = "") : Entity(id), fullName_(std::move(name)) {}
        const std::string& fullName() const { return fullName_; }
        void setFullName(const std::string& n);
        virtual std::string role() const = 0;

    protected:
        std::string fullName_;
    };


    class User : public Person {
    public:
        User(int id = 0, std::string login = "", std::string hash = "", std::string name = "")
            : Person(id, std::move(name)), login_(std::move(login)), passHash_(std::move(hash)) {
        }

        const std::string& login() const { return login_; }
        void setLogin(const std::string& l);
        bool active() const { return active_; }
        void setActive(bool a) { active_ = a; }
        void setPassword(const std::string& plain);
        bool checkPassword(const std::string& plain) const;

        virtual Role getRole() const = 0;
        virtual bool isAdmin() const { return false; }
        virtual bool canApproveAdmins() const { return false; }

        FieldList describe() const override;

    protected:
        std::string login_;
        std::string passHash_;
        bool active_ = true;
    };


    class AcademicRecord {
    public:
        explicit AcademicRecord(double score = 4.0, bool petition = false, bool debt = false);

        double score() const { return score_; }
        void setScore(double value); // 4.0..10.0
        bool hasPetition() const { return petition_; }
        void setPetition(bool value) { petition_ = value; }
        bool hasDebt() const { return debt_; }
        void setDebt(bool value) { debt_ = value; }

        static double minScore() { return 4.0; }
        static double maxScore() { return 10.0; }
        static double settleScore() { return 8.0; }

    private:
        double score_;
        bool petition_;
        bool debt_;
    };


    class Privilege {
    public:
        Privilege() = default;

        bool isSet() const { return category_ != PrivilegeCategory::None; }
        PrivilegeCategory category() const { return category_; }
        int subtype() const { return subtype_; }
        void set(PrivilegeCategory category);
        void set(PrivilegeCategory category, int subtype);
        void clear() { category_ = PrivilegeCategory::None; subtype_ = 0; }
        std::string toString() const;

        static std::string categoryName(PrivilegeCategory value);
        static std::string subtypeName(PrivilegeCategory value, int subtypeNumber);
        static int subtypeCount(PrivilegeCategory value);

    private:
        PrivilegeCategory category_ = PrivilegeCategory::None;
        int subtype_ = 0;
    };


    class Student : public User {
    public:
        static const int NOT_SETTLED = 99;

        Student() = default;
        Student(int id, const std::string& login, const std::string& fullName);

        int course() const { return course_; }
        void setCourse(int value);
        int age() const { return age_; }
        void setAge(int value);
        const std::string& faculty() const { return faculty_; }
        void setFaculty(const std::string& value);

        AcademicRecord& record() { return record_; }
        const AcademicRecord& record() const { return record_; }
        Privilege& privilege() { return privilege_; }
        const Privilege& privilege() const { return privilege_; }

        // ѕриоритеты заселени€: 1 Ч 1 курс, 2 Ч до 18 лет, 3 Ч иностранцы,
        // 4 Ч внеочередное, 5 Ч первоочередное, 6 Ч балл + ходатайка, 7 Ч балл; 99 Ч не засел€ют
        int getPriority() const;
        bool canBeSettled() const { return getPriority() != NOT_SETTLED; }
        std::string notSettledReason() const;

        bool isSettled() const { return settled_; }
        int dormNumber() const { return dormNumber_; }
        void settle(int number) { settled_ = true; dormNumber_ = number; }
        void evict() { settled_ = false; dormNumber_ = 0; }

        Role getRole() const override { return Role::Student; }
        std::string role() const override { return "—тудент"; }
        FieldList describe() const override;

        std::string serialize() const override;
        void deserialize(const std::vector<std::string>& f) override;
        static std::unique_ptr<Student> fromLine(const std::string& line);

        friend bool operator<(const Student& a, const Student& b);
        friend bool operator==(const Student& a, const Student& b);

    private:
        int course_ = 1;
        int age_ = 16;
        std::string faculty_ = "-";
        AcademicRecord record_;
        Privilege privilege_;
        bool settled_ = false;
        int dormNumber_ = 0;
    };


    class Admin : public User {
    public:
        Admin() = default;
        Admin(int id, const std::string& login, const std::string& fullName);

        const std::string& position() const { return position_; }
        void setPosition(const std::string& value);
        const std::string& phone() const { return phone_; }
        void setPhone(const std::string& value);
        const std::string& email() const { return email_; }
        void setEmail(const std::string& value);
        Education education() const { return education_; }
        void setEducation(Education value);
        static std::string educationName(Education value);

        bool isApproved() const { return approved_; }
        void setApproved(bool value) { approved_ = value; }

        bool isAdmin() const override { return true; }
        Role getRole() const override { return Role::Admin; }
        std::string role() const override { return "јдминистратор"; }
        FieldList describe() const override;

        std::string serialize() const override;
        void deserialize(const std::vector<std::string>& f) override;
        static std::unique_ptr<Admin> fromLine(const std::string& line);

    protected:
        virtual std::string tag() const { return "ADMIN"; }

    private:
        std::string position_ = "јдминистратор";
        std::string phone_ = "+375000000000";
        std::string email_ = "admin@bsuir.by";
        Education education_ = Education::Higher;
        bool approved_ = false;
    };


    class MainAdmin : public Admin {
    public:
        MainAdmin() { setApproved(true); }
        MainAdmin(int id, const std::string& login, const std::string& fullName);

        bool canApproveAdmins() const override { return true; }
        Role getRole() const override { return Role::MainAdmin; }
        std::string role() const override { return "√лавный администратор"; }

    protected:
        std::string tag() const override { return "MAIN"; }
    };

    class Dormitory : public Entity {
    public:
        Dormitory() = default; // нулева€ запись (id = 0)
        Dormitory(int number, const std::string& address, const std::string& headFio,
            int totalPlaces, DormType type);

        int number() const { return id(); }
        bool isPlaceholder() const { return id() == 0; }
        const std::string& address() const { return address_; }
        void setAddress(const std::string& value);
        const std::string& headFio() const { return headFio_; }
        void setHeadFio(const std::string& value);
        int totalPlaces() const { return totalPlaces_; }
        void setTotalPlaces(int value);
        DormType type() const { return type_; }
        void setType(DormType value);
        static std::string typeName(DormType value);

        int occupiedPlaces() const { return static_cast<int>(residents_.size()); }
        int freePlaces() const { return totalPlaces_ - occupiedPlaces(); }

        Dormitory& operator+=(Student* student); // заселение; бросает NoPlacesException
        void removeResident(int studentId);
        void removeResident(const Student* student);
        void clearResidents() { residents_.clear(); }
        const std::vector<Student*>& residents() const { return residents_; }

        FieldList describe() const override;
        std::string serialize() const override;
        void deserialize(const std::vector<std::string>& f) override;
        static std::unique_ptr<Dormitory> fromLine(const std::string& line);

    private:
        std::string address_ = "0";
        std::string headFio_ = "0";
        int totalPlaces_ = 0;
        DormType type_ = DormType::None;
        std::vector<Student*> residents_; 
    };


    class Request : public Entity {
    public:
        Request() = default;
        Request(int id, int studentId, RequestType type, int targetDorm,
            std::string details, std::string date);

        int studentId() const { return studentId_; }
        RequestType type() const { return type_; }
        int targetDorm() const { return targetDorm_; }
        const std::string& details() const { return details_; }
        RequestStatus status() const { return status_; }
        const std::string& createdDate() const { return createdDate_; }
        const std::string& adminComment() const { return adminComment_; }
        const std::string& handledBy() const { return handledBy_; }

        void approve(const std::string& adminLogin, const std::string& comment);
        void reject(const std::string& adminLogin, const std::string& comment);
        void cancel() { status_ = RequestStatus::Cancelled; }

        static std::string typeName(RequestType t);
        static std::string statusName(RequestStatus s);
        std::string readableDetails() const;

        FieldList describe() const override;
        std::string serialize() const override;
        void deserialize(const std::vector<std::string>& f) override;
        static std::unique_ptr<Request> fromLine(const std::string& line);

    private:
        int studentId_ = 0;
        RequestType type_ = RequestType::Settle;
        int targetDorm_ = 0;
        std::string details_;
        RequestStatus status_ = RequestStatus::Pending;
        std::string createdDate_;
        std::string adminComment_;
        std::string handledBy_;
    };

} 
