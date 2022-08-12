#pragma once

#include "systemc"
#include "faas.h"

#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <list>
#include <memory>

class recorder {
public:
    enum class stat_type {
        MEAN,
        MAX,
        MIN,
        VAR,
        STD,
        COUNT
    };

    enum class data_type {
        SC_TIME,
        DOUBLE,
        STRING
    };

private:
    friend class faas;

    static std::unordered_map<stat_type, std::string> stat_string;
    static std::unordered_map<std::string, recorder*> recorder_map;
    static bool first_stats_call;

    int verbosity;
    std::string info, module_name, file_name;
    std::ofstream ofile;

    data_type dtype;
    std::unordered_map<stat_type, std::shared_ptr<void>> stats_list;
    unsigned count = 0;

    double to_double(void* data);
    void from_double(double data, void* result);

public:

    recorder(std::string prefix, std::string info, int verbosity, data_type type = data_type::STRING);
    ~recorder();

    static void print_average_stats(std::string module_name, std::list<std::pair<std::string, std::string>> stats);

    template <typename T>
    void add_stats(std::vector<recorder::stat_type> types) {
        for (auto &type: types) {
            if (stats_list.find(type) != stats_list.end()) {
                SC_REPORT_ERROR("stat already exists", stat_string[type].c_str());
            }
            switch (type) {
                case stat_type::MEAN: {
                    T* new_T = new T;
                    stats_list[type] = std::shared_ptr<T>(new_T);
                    from_double(0, stats_list[type].get());
                    break;
                }
                case stat_type::COUNT:
                    stats_list[type] = std::shared_ptr<bool>(new bool(1));
                    break;
                default:
                    SC_REPORT_ERROR("unknown stat type", stat_string[type].c_str());
            }
        }
    }

    template <typename T>
    void record_event(sc_core::sc_time time_val, T val, std::string msg = "") {
        if (verbosity <= sc_core::sc_report_handler::get_verbosity_level()) {
                ofile << time_val.to_seconds() << "," << val;
                if (msg != "") ofile << "," << msg;
                ofile << "\n";
        }

        count++;
        for (auto &stat: stats_list) {
            switch (stat.first) {
                case stat_type::MEAN:
                    *((T *)stat.second.get()) += val;
                    break;
                case stat_type::COUNT:
                    break;
                default:
                    SC_REPORT_WARNING("Unsupported stat type", stat_string[stat.first].c_str());
            }
        }
    }

    void record_event(sc_core::sc_time time_val, std::string val, std::string msg = "") {
        if (verbosity <= sc_core::sc_report_handler::get_verbosity_level()) {
                ofile << time_val.to_seconds() << "," << val;
                if (msg != "") ofile << "," << msg;
                ofile << "\n";
        }
    }

    std::string get_stats();
    void clear_stats();
    void close_file();
};
