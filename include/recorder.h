#pragma once

#include "systemc"

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <unordered_map>
#include <list>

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

class recorder {
    static std::string dir;
    static std::unordered_map<std::string, recorder*> recorder_map;

    static std::ofstream config_file;
    static bool first_stats_call;

    int verbosity;
    std::string info, module_name, file_name;
    std::ofstream ofile;

public:
    recorder(std::string prefix, std::string info, int verbosity);
    ~recorder();

    static void set_output_dir(const char *dir);
    static int plot(std::string ofile_name, std::list<std::string> plot_list);
    static int event_plot(std::string ofile_name, std::list<std::string> plot_list, bool show = false);

    static void print_average_stats(std::string module_name, std::list<std::pair<std::string, std::string>> stats);

    void record_event(sc_core::sc_time time_val, std::string msg);
    void close_file();
};
