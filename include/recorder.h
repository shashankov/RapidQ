#pragma once

#include "systemc"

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
        TIME_AVERAGE,
        MAX,
        MIN,
        VAR,
        STD,
        COUNT,
        THROUGHPUT
    };

    enum class data_type {
        SC_TIME,
        DOUBLE,
        TAVG,
        STRING,
        UINT
    };

private:

    typedef struct {
        double old_value = 0;
        double tavg_value = 0;
        sc_core::sc_time time = sc_core::SC_ZERO_TIME;
        sc_core::sc_time start_time = sc_core::SC_ZERO_TIME;
    } tavg_t;

    static std::string dir;

    static const std::unordered_map<stat_type, std::string> stat_string;
    static const std::unordered_map<std::string, stat_type> string_stat;
    static std::unordered_map<std::string, recorder*> recorder_map;
    static bool first_stats_call;

    int verbosity;
    std::string info, module_name, file_name;
    std::ofstream ofile;

    data_type dtype;
    std::unordered_map<stat_type, std::shared_ptr<void>> stats_list;
    unsigned count = 0;

    static double to_double(void* data, data_type type);
    static void reset_data(void *result, data_type type);
    static void from_double(double data, void* result, data_type type);

    double get_stat(stat_type stat) const;

public:
    recorder(std::string module_name, std::string info, int verbosity, data_type type = data_type::STRING);
    ~recorder();

    static void set_output_dir(const char *dir);
    static inline std::string get_output_dir() { return recorder::dir; }

    static inline recorder* get_recorder(std::string name) {
        if (recorder_map.find(name) == recorder_map.end()) SC_REPORT_ERROR("recorder not found", name.c_str());
        return recorder_map.at(name);
    }
    static inline std::unordered_map<std::string, recorder*>::const_iterator recorder_map_begin() {
        return recorder_map.begin();
    }
    static inline std::unordered_map<std::string, recorder*>::const_iterator recorder_map_end() {
        return recorder_map.end();
    }

    static void print_average_stats(std::string module_name, std::list<std::pair<std::string, std::string>> stats);

    template <typename T>
    void add_stats(std::vector<recorder::stat_type> types) {
        for (auto &type: types) {
            if (stats_list.find(type) != stats_list.end()) {
                SC_REPORT_WARNING("stat already exists", stat_string.at(type).c_str());
            }
            switch (type) {
                case stat_type::MEAN: {
                    stats_list[type] = std::make_shared<T>();
                    reset_data(stats_list[type].get(), dtype);
                    break;
                }
                case stat_type::TIME_AVERAGE: {
                    stats_list[type] = std::make_shared<tavg_t>();
                    reset_data(stats_list[type].get(), data_type::TAVG);
                    break;
                }
                case stat_type::COUNT:
                    stats_list[type] = std::make_shared<bool>(1);
                    break;
                case stat_type::THROUGHPUT:
                    stats_list[type] = std::make_shared<sc_core::sc_time>();
                    *((sc_core::sc_time *) stats_list[type].get()) = sc_core::sc_time_stamp();
                    break;
                case stat_type::VAR: {
                    stats_list[type] = std::make_shared<double>(0);
                    break;
                }
                case stat_type::STD: {
                    stats_list[type] = std::make_shared<bool>(1);
                    break;
                }
                case stat_type::MAX: {
                    stats_list[type] = std::make_shared<T>();
                    reset_data(stats_list[type].get(), dtype);
                    break;
                }
                default:
                    SC_REPORT_ERROR("unknown stat type", stat_string.at(type).c_str());
            }
        }
    }

    void validate_stats() const;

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
                case stat_type::THROUGHPUT:
                    break;
                case stat_type::VAR:
                    *((double *)stat.second.get()) +=
                        pow(to_double((void *)&val, this->dtype), 2);
                    break;
                case stat_type::STD:
                    break;
                case stat_type::MAX:
                    if (val > *((T *)stat.second.get())) {
                        *((T *)stat.second.get()) = val;
                    }
                    break;
                default:
                    SC_REPORT_WARNING("Unsupported stat type", stat_string.at(stat.first).c_str());
            }
        }
    }

    void record_event(sc_core::sc_time time_val, uint64_t val, std::string msg = "") {
        typedef uint64_t T;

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
                case stat_type::TIME_AVERAGE: {
                    tavg_t *tavg = (tavg_t *)stat.second.get();
                    tavg->tavg_value += tavg->old_value * (time_val - tavg->time).to_seconds();
                    tavg->old_value = val;
                    tavg->time = time_val;
                    break;
                }
                case stat_type::COUNT:
                case stat_type::THROUGHPUT:
                    break;
                case stat_type::VAR:
                    *((double *)stat.second.get()) +=
                        pow(to_double((void *)&val, this->dtype), 2);
                    break;
                case stat_type::STD:
                    break;
                case stat_type::MAX:
                    if (val > *((T *)stat.second.get())) {
                        *((T *)stat.second.get()) = val;
                    }
                    break;
                default:
                    SC_REPORT_WARNING("Unsupported stat type", stat_string.at(stat.first).c_str());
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

    std::string get_stats() const;
    inline std::string get_module_name() const { return module_name; }
    inline std::string get_info() const { return info; }
    inline std::string get_file_name() const { return file_name; }
    inline double get_stat(std::string stat) const {
        if (string_stat.find(stat) == string_stat.end()) {
            SC_REPORT_ERROR("unknown stat type", stat.c_str());
        }
        return get_stat(string_stat.at(stat));
    }

    void clear_stats();
    void close_file();
};
