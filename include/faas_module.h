#pragma once

#include "systemc"

#include "property.h"
#include "report.h"
#include "trace.h"

#include <iostream>
#include <unordered_map>

class faas_module: public sc_core::sc_module {
private:
    friend class trace;

protected:
    enum module_type {
        FAAS_SOURCE,
        FAAS_SINK,
        FAAS_FIFO,
        FAAS_MONITOR
    };

    static std::unordered_map<std::string, std::pair<module_type, faas_module*>> module_map;
    volatile void set_property(std::string name, std::string value);

public:
    faas_module(sc_core::sc_module_name name);
};
