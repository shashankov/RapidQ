#pragma once

#include <string>
#include <sstream>

template <typename T>
class property {
    std::string name;
    T value;

public:
    // Constructor
    property(const std::string& name, const T& value) : name(name), value(value) {}

    // Getter
    operator T() {
        return this->value;
    }

    std::string to_string() {
        std::stringstream ss;
        ss << this->value;

        return ss.str();
    }

    // Setter
    void set(const T& value) {
        this->value = value;
    }

};
