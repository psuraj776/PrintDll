#pragma once
#include <string>
#include <optional>
#include <utility>

namespace PrintCapture {
namespace Core {

template <typename T>
class Result {
private:
    std::optional<T> value_;
    std::string error_;
    explicit Result(T value) : value_(std::move(value)) {}
    explicit Result(const std::string& msg) : error_(msg) {}

public:
    static Result Success(T value);
    static Result Error(const std::string& msg);
    bool IsSuccess();

};#pragma once
#include <string>
#include <optional>
#include <utility>  // for std::move

namespace PrintCapture {
namespace Core {

// Template class - holds either a value of type T, or an error string
template <typename T>
class Result {
public:
    // Factory methods (the ONLY way to create a Result)
    static Result Success(T value) {
        return Result(std::move(value));
    }

    static Result Error(std::string msg) {
        return Result(std::move(msg));
    }

    // Check the state
    bool IsSuccess() const { return value_.has_value(); }
    bool IsError() const { return !value_.has_value(); }

    // Get the value (only call if IsSuccess() is true!)
    const T& Value() const { return value_.value(); }
    T& Value() { return value_.value(); }

    // Get the error (only call if IsError() is true!)
    const std::string& ErrorMessage() const { return error_; }

    // Convenient bool conversion for if-checks
    explicit operator bool() const { return IsSuccess(); }

private:
    // Private constructors - force use of factory methods
    explicit Result(T value) : value_(std::move(value)) {}
    explicit Result(std::string error) : error_(std::move(error)) {}

    // Storage: either we have a value, or we don't
    std::optional<T> value_;
    std::string error_;  // Empty if IsSuccess()
};

// Specialization for void (no return value, just success/fail)
template <>
class Result<void> {
public:
    static Result Success() {
        return Result(true);
    }

    static Result Error(std::string msg) {
        return Result(std::move(msg));
    }

    bool IsSuccess() const { return success_; }
    bool IsError() const { return !success_; }
    const std::string& ErrorMessage() const { return error_; }

    explicit operator bool() const { return IsSuccess(); }

private:
    explicit Result(bool success) : success_(success) {}
    explicit Result(std::string error) : success_(false), error_(std::move(error)) {}

    bool success_;
    std::string error_;
};

} // namespace Core
} // namespace PrintCapture