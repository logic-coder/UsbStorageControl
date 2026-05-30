#pragma once

#include <windows.h>

namespace UsbStorageControl {

class RegKey {
public:
    RegKey() = default;
    explicit RegKey(HKEY value) : value_(value) {}
    ~RegKey() { reset(); }

    RegKey(const RegKey&) = delete;
    RegKey& operator=(const RegKey&) = delete;

    RegKey(RegKey&& other) noexcept : value_(other.value_) {
        other.value_ = nullptr;
    }

    RegKey& operator=(RegKey&& other) noexcept {
        if (this != &other) {
            reset();
            value_ = other.value_;
            other.value_ = nullptr;
        }
        return *this;
    }

    HKEY get() const { return value_; }
    HKEY* put() {
        reset();
        return &value_;
    }
    explicit operator bool() const { return value_ != nullptr; }

    void reset(HKEY value = nullptr) {
        if (value_) {
            RegCloseKey(value_);
        }
        value_ = value;
    }

private:
    HKEY value_ = nullptr;
};

class ServiceHandle {
public:
    ServiceHandle() = default;
    explicit ServiceHandle(SC_HANDLE value) : value_(value) {}
    ~ServiceHandle() { reset(); }

    ServiceHandle(const ServiceHandle&) = delete;
    ServiceHandle& operator=(const ServiceHandle&) = delete;

    ServiceHandle(ServiceHandle&& other) noexcept : value_(other.value_) {
        other.value_ = nullptr;
    }

    ServiceHandle& operator=(ServiceHandle&& other) noexcept {
        if (this != &other) {
            reset();
            value_ = other.value_;
            other.value_ = nullptr;
        }
        return *this;
    }

    SC_HANDLE get() const { return value_; }
    explicit operator bool() const { return value_ != nullptr; }

    void reset(SC_HANDLE value = nullptr) {
        if (value_) {
            CloseServiceHandle(value_);
        }
        value_ = value;
    }

private:
    SC_HANDLE value_ = nullptr;
};

}  // namespace UsbStorageControl
