#pragma once
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include <stdexcept>
#include <string>

namespace dorm {

    class DormException : public std::runtime_error {
    public:
        explicit DormException(const std::string& msg) : std::runtime_error(msg) {}
        virtual std::string type() const { return "Ошибка"; }
    };

    class AuthException : public DormException {        
    public:
        using DormException::DormException;
        std::string type() const override { return "Ошибка авторизации"; }
    };

    class ValidationException : public DormException {  
    public:
        using DormException::DormException;
        std::string type() const override { return "Некорректные данные"; }
    };

    class NotFoundException : public DormException {   
    public:
        using DormException::DormException;
        std::string type() const override { return "Не найдено"; }
    };

    class StorageException : public DormException {     
    public:
        using DormException::DormException;
        std::string type() const override { return "Ошибка файла"; }
    };

    class InputException : public DormException {      
    public:
        using DormException::DormException;
        std::string type() const override { return "Ошибка ввода"; }
    };

    class NoPlacesException : public DormException {    
    public:
        using DormException::DormException;
        std::string type() const override { return "Нет мест"; }
    };

} 
