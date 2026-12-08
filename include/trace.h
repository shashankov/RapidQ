#pragma once

#include "systemc"
#include <iostream>
#include <fstream>
#include <random>
#include <list>

#include "rapidq_module.h"

class trace: public sc_core::sc_module {
private:
    enum class cmd {
        COMMENT,
        WAITMODE,
        SETDIR,
        SETPREFIX,
        SETMOD,
        SETPROP,
        SETVAL,
        VAL,
        SETALL,
        CLRMOD,
        CLRPROP,
        REPEAT,
        END,
        ERROR
    };

    enum class wait_mode {
        DET,
        STC_EXP,
        ERROR
    };

    std::ifstream file;
    std::string file_name;

    char line[256] = {};
    char* saveptr = nullptr;
    unsigned line_number = 0;

    std::string mod_name, prop_name;
    bool mod_set = false, prop_set = false;
    wait_mode curr_wmode = wait_mode::DET;

    cmd parse_command(const char* token);
    wait_mode set_wait_mode(const char* token);

    sc_core::sc_event reset_event;
    void trace_process();
    void open_file();

    std::default_random_engine generator;
    void wait_advanced(sc_core::sc_time wait_time);

    static std::vector<trace*> traces;

public:
    SC_HAS_PROCESS(trace);

    trace(sc_core::sc_module_name name, const char *file_name);

public:
    static std::list<double> read_double_csv_util(const std::string& csv);
    static std::list<float> read_float_csv_util(const std::string& csv);

    static void reset_traces();
};

// TODO:
// Add ability to set file and dir name through traces
