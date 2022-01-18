#pragma once

#include "systemc"
#include <iostream>
#include <fstream>

class trace: public sc_core::sc_module {
private:
    std::ifstream file;

    char line[256];
    unsigned line_number = 0;

    void trace_process();

public:
    SC_HAS_PROCESS(trace);

    trace(sc_core::sc_module_name name, const char *file_name);
};
