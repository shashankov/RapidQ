#pragma once

#include "systemc"

#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <initializer_list>
#include <list>
#include <memory>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <type_traits>

class recorder {
public:
    enum class stat_type {
        MEAN            = 0,
        TIME_AVERAGE    = 1,
        MAX             = 2,
        MIN             = 3,
        VAR             = 4,
        STD             = 5,
        COUNT           = 6,
        THROUGHPUT      = 7,
        SUM             = 8
    };

    enum class modifier_type {
        NONE            = 10,
        GT              = 11,
        LT              = 12
    };

    struct stat_key {
        stat_type type;
        modifier_type mod;
        double param;

        bool operator==(const stat_key& other) const {
            if (type != other.type || mod != other.mod) return false;
            if (mod == modifier_type::NONE) return true;
            return param == other.param;
        }
    };

    class stat_mod_hash {
    public:
        std::size_t operator()(const stat_key &key) const {
            std::size_t h = std::hash<unsigned>()(static_cast<unsigned>(key.type));
            h ^= std::hash<int>()(static_cast<int>(key.mod)) << 1;
            if (key.mod != modifier_type::NONE) {
                h ^= std::hash<double>()(key.param) << 2;
            }
            return h;
        }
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

    typedef struct {
        sc_core::sc_time t_val = sc_core::SC_ZERO_TIME;
        double d_val = 0;
        uint64_t u_val = 0;
        bool initialized = false;
    } min_t;

    static std::string dir;

    static const std::unordered_map<stat_type, std::string> stat_string;
    static const std::unordered_map<modifier_type, std::string> mod_string;
    static const std::unordered_map<std::string, stat_type> string_stat;
    static std::unordered_map<std::string, recorder*> recorder_map;
    static bool first_stats_call;

    int verbosity;
    std::string info, module_name, file_name;
    std::ofstream ofile;

    data_type dtype;
    std::unordered_map<stat_key, std::shared_ptr<void>, stat_mod_hash> stats_list;

    static double to_double(void* data, data_type type);
    static void reset_data(void *result, data_type type);
    static void from_double(double data, void* result, data_type type);

    static inline double value_to_double(const sc_core::sc_time& v) { return v.to_seconds(); }
    template <typename T>
    static inline typename std::enable_if<std::is_arithmetic<T>::value, double>::type
    value_to_double(const T& v) { return static_cast<double>(v); }
    template <typename T>
    static inline typename std::enable_if<!std::is_arithmetic<T>::value && !std::is_same<T, sc_core::sc_time>::value, double>::type
    value_to_double(const T&) { return 0.0; }

    static inline sc_core::sc_time value_to_sc_time(const sc_core::sc_time& v) { return v; }
    template <typename T>
    static inline typename std::enable_if<std::is_arithmetic<T>::value, sc_core::sc_time>::type
    value_to_sc_time(const T& v) {
        return sc_core::sc_time::from_seconds(static_cast<double>(v));
    }
    template <typename T>
    static inline typename std::enable_if<!std::is_arithmetic<T>::value && !std::is_same<T, sc_core::sc_time>::value, sc_core::sc_time>::type
    value_to_sc_time(const T&) { return sc_core::SC_ZERO_TIME; }

    std::shared_ptr<void> allocate_for_dtype() const {
        switch (dtype) {
            case data_type::SC_TIME:
                return std::make_shared<sc_core::sc_time>(sc_core::SC_ZERO_TIME);
            case data_type::DOUBLE:
            case data_type::TAVG:
                return std::make_shared<double>(0.0);
            case data_type::UINT:
                return std::make_shared<uint64_t>(0);
            case data_type::STRING:
                return std::make_shared<std::string>("");
            default:
                SC_REPORT_ERROR("unknown data type", "unknown");
                return nullptr;
        }
    }

    double get_stat(stat_type stat, modifier_type mod = modifier_type::NONE, double param = 0.0) const;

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
    template <typename T = unsigned, typename MOD_DATA_T = unsigned>
    void add_stat(recorder::stat_type type, recorder::modifier_type mod = recorder::modifier_type::NONE , std::initializer_list<MOD_DATA_T> params = {}) {
        double param_val = 0.0;
        switch (mod) {
            case modifier_type::GT:
            case modifier_type::LT:
                if (params.size() != 1) {
                    SC_REPORT_ERROR("invalid number of parameters", "1");
                }
                param_val = value_to_double(*params.begin());
                break;
            case modifier_type::NONE:
                break;
            default:
                SC_REPORT_ERROR("unknown modifier type", mod_string.at(mod).c_str());
                break;
        }

        if (type != stat_type::COUNT) {
            stat_key count_key{stat_type::COUNT, mod, param_val};
            if (stats_list.find(count_key) == stats_list.end()) {
                stats_list[count_key] = std::make_shared<uint64_t>(0);
            }
        }

        if (type == stat_type::MEAN || type == stat_type::VAR) {
            stat_key sum_key{stat_type::SUM, mod, param_val};
            if (stats_list.find(sum_key) == stats_list.end()) {
                stats_list[sum_key] = allocate_for_dtype();
            }
        } else if (type == stat_type::STD) {
            stat_key sum_key{stat_type::SUM, mod, param_val};
            if (stats_list.find(sum_key) == stats_list.end()) {
                stats_list[sum_key] = allocate_for_dtype();
            }
            stat_key var_key{stat_type::VAR, mod, param_val};
            if (stats_list.find(var_key) == stats_list.end()) {
                stats_list[var_key] = std::make_shared<double>(0.0);
            }
        }

        stat_key key{type, mod, param_val};
        if (stats_list.find(key) != stats_list.end()) {
            SC_REPORT_WARNING("stat already exists", stat_string.at(type).c_str());
        }
        switch (type) {
            case stat_type::SUM:
            case stat_type::MAX:
                stats_list[key] = allocate_for_dtype();
                break;
            case stat_type::MIN:
                stats_list[key] = std::make_shared<min_t>();
                break;
            case stat_type::MEAN:
            case stat_type::STD:
                stats_list[key] = std::make_shared<bool>(true);
                break;
            case stat_type::TIME_AVERAGE: {
                stats_list[key] = std::make_shared<tavg_t>();
                reset_data(stats_list[key].get(), data_type::TAVG);
                break;
            }
            case stat_type::COUNT:
                stats_list[key] = std::make_shared<uint64_t>(0);
                break;
            case stat_type::THROUGHPUT:
                stats_list[key] = std::make_shared<sc_core::sc_time>(sc_core::sc_time_stamp());
                break;
            case stat_type::VAR:
                stats_list[key] = std::make_shared<double>(0.0);
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", stat_string.at(type).c_str());
        }
    }

    template <typename T>
    void add_stats(std::initializer_list<recorder::stat_type> types) {
        for (auto &type: types) {
            add_stat<T>(type, modifier_type::NONE);
        }
    }


    void validate_stats() const;

    template <typename T>
    void record_event(sc_core::sc_time time_val, T val, std::string msg = "") {
        record_event<T, T>(time_val, val, val, msg);
    }

    template <typename T>
    void record_event(sc_core::sc_time time_val, T val, const char* msg) {
        record_event<T, T>(time_val, val, val, std::string(msg ? msg : ""));
    }

    template <typename T, typename MOD_DATA_T = T>
    void record_event(sc_core::sc_time time_val, T val, MOD_DATA_T mod_val, std::string msg = "") {
        if (verbosity <= sc_core::sc_report_handler::get_verbosity_level()) {
            ofile << time_val.to_seconds() << "," << val;
            if (msg != "") ofile << "," << msg;
            ofile << "\n";
        }

        double mod_double = value_to_double(mod_val);
        double val_double = value_to_double(val);

        for (auto &stat: stats_list) {
            switch (stat.first.mod) {
                case modifier_type::GT:
                    if (mod_double <= stat.first.param) {
                        continue;
                    }
                    break;
                case modifier_type::LT:
                    if (mod_double >= stat.first.param) {
                        continue;
                    }
                    break;
                case modifier_type::NONE:
                default:
                    break;
            }

            switch (stat.first.type) {
                case stat_type::SUM:
                    switch (dtype) {
                        case data_type::SC_TIME:
                            *((sc_core::sc_time *)stat.second.get()) += value_to_sc_time(val);
                            break;
                        case data_type::DOUBLE:
                        case data_type::TAVG:
                            *((double *)stat.second.get()) += val_double;
                            break;
                        case data_type::UINT:
                            *((uint64_t *)stat.second.get()) += static_cast<uint64_t>(val_double);
                            break;
                        default:
                            break;
                    }
                    break;
                case stat_type::MEAN:
                    break;
                case stat_type::TIME_AVERAGE: {
                    tavg_t *tavg = (tavg_t *)stat.second.get();
                    tavg->tavg_value += tavg->old_value * (time_val - tavg->time).to_seconds();
                    tavg->old_value = val_double;
                    tavg->time = time_val;
                    break;
                }
                case stat_type::COUNT:
                    *((uint64_t *)stat.second.get()) += 1;
                    break;
                case stat_type::THROUGHPUT:
                    break;
                case stat_type::VAR:
                    *((double *)stat.second.get()) += val_double * val_double;
                    break;
                case stat_type::STD:
                    break;
                case stat_type::MAX:
                    switch (dtype) {
                        case data_type::SC_TIME: {
                            sc_core::sc_time t_val = value_to_sc_time(val);
                            if (t_val > *((sc_core::sc_time *)stat.second.get())) {
                                *((sc_core::sc_time *)stat.second.get()) = t_val;
                            }
                            break;
                        }
                        case data_type::DOUBLE:
                        case data_type::TAVG:
                            if (val_double > *((double *)stat.second.get())) {
                                *((double *)stat.second.get()) = val_double;
                            }
                            break;
                        case data_type::UINT: {
                            uint64_t u_val = static_cast<uint64_t>(val_double);
                            if (u_val > *((uint64_t *)stat.second.get())) {
                                *((uint64_t *)stat.second.get()) = u_val;
                            }
                            break;
                        }
                        default:
                            break;
                    }
                    break;
                case stat_type::MIN: {
                    min_t *m = (min_t *)stat.second.get();
                    switch (dtype) {
                        case data_type::SC_TIME: {
                            sc_core::sc_time t_val = value_to_sc_time(val);
                            if (!m->initialized || t_val < m->t_val) {
                                m->t_val = t_val;
                                m->initialized = true;
                            }
                            break;
                        }
                        case data_type::DOUBLE:
                        case data_type::TAVG:
                            if (!m->initialized || val_double < m->d_val) {
                                m->d_val = val_double;
                                m->initialized = true;
                            }
                            break;
                        case data_type::UINT: {
                            uint64_t u_val = static_cast<uint64_t>(val_double);
                            if (!m->initialized || u_val < m->u_val) {
                                m->u_val = u_val;
                                m->initialized = true;
                            }
                            break;
                        }
                        default:
                            break;
                    }
                    break;
                }
                default:
                    SC_REPORT_WARNING("Unsupported stat type", stat_string.at(stat.first.type).c_str());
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
    void flush();
    void close_file();
};
