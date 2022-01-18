#pragma once

#include "systemc"
#include <sstream>
#include <iomanip>

#define MODEL_REPORT(VERB) std::ostringstream ss;           \
    ss << "@";                                              \
    ss.fill('0');                                           \
    ss.width(16);                                           \
    ss << std::fixed << std::setprecision(0) <<             \
    (sc_core::sc_time_stamp().to_seconds()*1E12) << " ps: ";\
    ss.fill(' ');                                           \
    ss.width(20);                                           \
    ss << this->name() << ": ";                             \
    if (sc_core::sc_report_handler::get_verbosity_level() >= VERB)   \
        std::cout << ss.str().c_str()

// void print_timed_report(const char* name, string msg, sc_verbosity verbosity) {
//     if (sc_report_handler::get_verbosity_level() >= verbosity) {
//         ostringstream ss;

//         ss << "@";
//         ss.fill('0');
//         ss.width(16);
//         ss << sc_time_stamp().to_double();
//         ss << sc_get_time_resolution() << ": ";

//         ss.fill(' ');
//         ss.width(20);
//         ss << name;
//         ss << ": " << msg;

//         cout << ss.str().c_str() << endl;
//     }
// }
