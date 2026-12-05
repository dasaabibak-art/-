#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Repository.h"

namespace dorm {

    
    class SortStrategy {
    public:
        virtual ~SortStrategy() = default;
        virtual bool less(const Student* a, const Student* b) const = 0;
        virtual std::string name() const = 0;
    };

    template <typename Cmp>
    class LambdaSort : public SortStrategy {
    public:
        LambdaSort(std::string n, Cmp c) : name_(std::move(n)), cmp_(std::move(c)) {}
        bool less(const Student* a, const Student* b) const override { return cmp_(a, b); }
        std::string name() const override { return name_; }

    private:
        std::string name_;
        Cmp cmp_;
    };

    template <typename Cmp>
    std::unique_ptr<SortStrategy> makeSort(const std::string& n, Cmp c) {
        return std::make_unique<LambdaSort<Cmp>>(n, c);
    }

    std::vector<std::unique_ptr<SortStrategy>> allSortStrategies();

   
    struct AllocationResult {
        std::vector<const Student*> settled;
        std::vector<std::pair<const Student*, std::string>> rejected;
    };

    class AllocationStrategy {
    public:
        virtual ~AllocationStrategy() = default;
        virtual bool before(const Student& a, const Student& b) const = 0;
        virtual std::string name() const = 0;

        // Шаблонный метод
        AllocationResult allocate(Repository<Student>& students, Repository<Dormitory>& dorms) const;
    };

    class PriorityStrategy : public AllocationStrategy {
    public:
        bool before(const Student& a, const Student& b) const override { return a < b; }
        std::string name() const override { return "По приоритету и среднему баллу"; }
    };

    
    class ReportBuffer {
    public:
        ReportBuffer();
        explicit ReportBuffer(const std::string& s);
        ReportBuffer(const ReportBuffer& o);
        ReportBuffer(ReportBuffer&& o) noexcept;
        ReportBuffer& operator=(ReportBuffer o) noexcept;
        ~ReportBuffer();

        const char* c_str() const { return data_ ? data_ : ""; }
        std::size_t size() const { return size_; }
        void saveTo(const std::string& file) const;
        friend std::ostream& operator<<(std::ostream& os, const ReportBuffer& r) { return os << r.c_str(); }

    private:
        char* data_;
        std::size_t size_;
    };

   
    namespace report {
        std::string allocation(const AllocationResult& res, const Repository<Dormitory>& dorms,
            const std::string& strategyName);
        std::string certificate(const Student& student, const Dormitory* dorm);
        std::string summary(const Repository<Student>& students, const Repository<Dormitory>& dorms);
    } 

    
    class DormSystem {
    public:
        static DormSystem& instance() {
            static DormSystem s;
            return s;
        }

        DormSystem(const DormSystem&) = delete;
        DormSystem& operator=(const DormSystem&) = delete;

        Repository<Student>& students() { return students_; }
        Repository<Admin>& admins() { return admins_; }
        Repository<Dormitory>& dorms() { return dorms_; }
        Repository<Request>& requests() { return requests_; }
        const Repository<Student>& students() const { return students_; }
        const Repository<Admin>& admins() const { return admins_; }
        const Repository<Dormitory>& dorms() const { return dorms_; }
        const Repository<Request>& requests() const { return requests_; }

        User* currentUser() const { return current_; }
        Student* currentStudent() const { return dynamic_cast<Student*>(current_); }
        Admin* currentAdmin() const { return dynamic_cast<Admin*>(current_); }
        const std::string& lastWarning() const { return lastWarning_; }

        void load();
        void save() const;
        void relink();

        static constexpr const char* studentReportFile() { return "students_report.txt"; }
        void refreshStudentReport() const;
        std::string readStudentReport() const;

       
        User* login(const std::string& login, const std::string& password);
        void logout() { current_ = nullptr; }

        bool loginExists(const std::string& login) const;
        Student* findStudentByLogin(const std::string& login) const;
        Admin* findAdminByLogin(const std::string& login) const;
        Dormitory* findDorm(int number) const;
        int nextAccountId() const;


        Student& registerStudent(std::unique_ptr<Student> student, const std::string& password,
            bool submitSettlementRequest = false);
        Admin& registerAdmin(std::unique_ptr<Admin> admin, const std::string& password, bool autoApprove = false);
        void removeStudent(int studentId);
        void clearStudents();

        void approveAdmin(int adminId, bool accept);
        void removeAdmin(int adminId);

        
        void addDorm(std::unique_ptr<Dormitory> dorm);
        void removeDorm(int number);
        void resetDorms();

        
        AllocationResult runAllocation();
        void settleStudentManually(int studentId, int dormNumber);
        void evictStudentManually(int studentId);

        
        const Request& submitRequest(int studentId, RequestType type, int targetDorm, const std::string& details);
        void cancelRequest(int requestId, int studentId);
        void approveRequest(int requestId, const std::string& adminComment);
        void rejectRequest(int requestId, const std::string& adminComment);

        std::vector<const Request*> requestsForStudent(int studentId) const;
        std::vector<const Request*> pendingRequests() const;

    private:
        DormSystem();
        void createDefaults();
        const Request& enqueueRequest(int studentId, RequestType type, int targetDorm, const std::string& details);
        void tryRefreshStudentReport() const;

        Repository<Student> students_;
        Repository<Admin> admins_;
        Repository<Dormitory> dorms_;
        Repository<Request> requests_;
        User* current_ = nullptr;
        std::string lastWarning_;
        mutable bool studentReportNeedsRefresh_ = true;
    };

} 
