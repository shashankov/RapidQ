#pragma once

#include <string>
#include <sstream>

#include "systemc"
#include "recorder.h"

template <typename T>
class property {
    std::string name;
    T value;

    recorder property_recorder;

public:
    // Constructor
    property(const std::string& name, const T& value,
        const std::string& file_prefix)
        : name(name)
        , value(value)
        , property_recorder(file_prefix, name, sc_core::SC_FULL) {}

    // Getter
    operator T&() {
        return this->value;
    }

    std::string to_string() {
        std::stringstream ss;
        ss << this->value;

        return ss.str();
    }

    // Setter
    void set(const T& value) {
        property_recorder.record_event(sc_core::sc_time_stamp(), this->value, this->to_string());
        this->value = value;

        property_recorder.record_event(sc_core::sc_time_stamp(), value, this->to_string());
    }

};

template <typename T>
class property_unrecorded {
    std::string name;
    T value;

public:
    // Constructor
    property_unrecorded(const std::string& name, const T& value,
        const std::string& file_prefix)
        : name(name)
        , value(value) {}

    // Getter
    operator T&() {
        return this->value;
    }

    // Setter
    void set(const T& value) {
        this->value = value;
    }

};
