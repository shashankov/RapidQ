#pragma once

#include <string>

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

    // Setter
    void set(const T& value) {
        this->value = value;
    }

};
