#pragma once
#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "Entities.h"

namespace dorm {

    template <typename T>
    class Repository {
    public:
        Repository(std::string file, std::string header)
            : file_(std::move(file)), header_(std::move(header)) {
        }

        void add(std::unique_ptr<T> p) { items_.push_back(std::move(p)); }

        T* findById(int id) const {
            for (const auto& p : items_)
                if (p->id() == id) return p.get();
            return nullptr;
        }

        template <typename Pred>
        T* findFirst(Pred pred) const {
            for (const auto& p : items_)
                if (pred(*p)) return p.get();
            return nullptr;
        }

        bool remove(int id) {
            auto it = std::find_if(items_.begin(), items_.end(),
                [id](const std::unique_ptr<T>& p) { return p->id() == id; });
            if (it == items_.end()) return false;
            items_.erase(it);
            return true;
        }

        template <typename Pred>
        int removeIf(Pred pred) {
            int removed = 0;
            for (auto it = items_.begin(); it != items_.end();) {
                if (pred(*it)) { it = items_.erase(it); ++removed; }
                else ++it;
            }
            return removed;
        }

        int nextId() const {
            int m = 0;
            for (const auto& p : items_) m = std::max(m, p->id());
            return m + 1;
        }

        std::size_t size() const { return items_.size(); }
        bool empty() const { return items_.empty(); }
        void clear() { items_.clear(); }
        const std::vector<std::unique_ptr<T>>& all() const { return items_; }

        template <typename Pred>
        std::vector<const T*> filter(Pred pred) const {
            std::vector<const T*> r;
            for (const auto& p : items_)
                if (pred(*p)) r.push_back(p.get());
            return r;
        }

        template <typename Pred>
        std::vector<T*> filterMut(Pred pred) const {
            std::vector<T*> r;
            for (const auto& p : items_)
                if (pred(*p)) r.push_back(p.get());
            return r;
        }

        int load() {
            items_.clear();
            std::ifstream f(file_);
            if (!f) return 0;
            std::string line;
            int n = 0, skipped = 0;
            while (std::getline(f, line)) {
                if (++n == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3); // BOM
                line = util::trim(line);
                if (line.empty() || line[0] == '#') continue;
                try {
                    items_.push_back(T::fromLine(line));
                }
                catch (const DormException& e) {
                    ++skipped;
                    std::cerr << file_ << ":" << n << " пропущена: " << e.what() << '\n';
                }
            }
            if (f.bad()) throw StorageException("Ошибка чтения файла: " + file_);
            return skipped;
        }

        void save() const {
            std::ofstream f(file_);
            if (!f) throw StorageException("Не удалось открыть файл для записи: " + file_);
            f << header_;
            for (const auto& p : items_) f << *p << '\n';
            f.close();
            if (!f) throw StorageException("Ошибка записи в файл: " + file_);
        }

    private:
        std::vector<std::unique_ptr<T>> items_;
        std::string file_, header_;
    };

} 

