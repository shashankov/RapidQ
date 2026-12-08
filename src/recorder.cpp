#include "recorder.h"
#include <fstream>
#include <sstream>
#include <sys/stat.h>

std::unordered_map<std::string, recorder*> recorder::recorder_map;
bool recorder::first_stats_call = true;
std::string recorder::dir = ".";

double recorder::to_double(void* data, data_type type) {
    switch (type) {
        case data_type::SC_TIME:
            return ((sc_core::sc_time*)data)->to_seconds();
        case data_type::TAVG:
            return ((tavg_t*)data)->tavg_value;
        case data_type::DOUBLE:
            return *((double*)data);
        case data_type::STRING:
            SC_REPORT_ERROR("data type cannot be converted to double", "string");
            return -1;
        case data_type::UINT:
            return static_cast<double>(*((uint64_t*)data));
        default:
            SC_REPORT_ERROR("unknown data type", "unknown");
            return -1;
    }
}

void recorder::reset_data(void *result, data_type type) {
    switch (type) {
        case data_type::SC_TIME:
            *((sc_core::sc_time*)result) = sc_core::SC_ZERO_TIME;
            break;
        case data_type::DOUBLE:
            *((double*)result) = 0;
            break;
        case data_type::TAVG:
            ((tavg_t*)result)->tavg_value = 0;
            ((tavg_t*)result)->time = sc_core::sc_time_stamp();
            ((tavg_t*)result)->start_time = sc_core::sc_time_stamp();
            break;
        case data_type::STRING:
            *((std::string*)result) = "";
            break;
        case data_type::UINT:
            *((uint64_t*)result) = 0;
            break;
        default:
            SC_REPORT_ERROR("unknown data type", "unknown");
            break;
    }
}

void recorder::from_double(double data, void* result, data_type type) {
    switch (type) {
        case data_type::SC_TIME:
            *((sc_core::sc_time *)result) = sc_core::sc_time::from_seconds(data);
            break;
        case data_type::DOUBLE:
            *((double *)result) = data;
            break;
        case data_type::TAVG:
            SC_REPORT_ERROR("data type cannot be converted from double", "time average type");
            break;
        case data_type::STRING:
            SC_REPORT_ERROR("data type cannot be converted from double", "string");
            break;
        case data_type::UINT:
            *((uint64_t *)result) = (uint64_t)data;
            break;
        default:
            SC_REPORT_ERROR("unknown data type", "unknown");
            break;
    }
}

const std::unordered_map<recorder::stat_type, std::string> recorder::stat_string = {
    {recorder::stat_type::SUM, "sum"},
    {recorder::stat_type::MEAN, "mean"},
    {recorder::stat_type::TIME_AVERAGE, "time average"},
    {recorder::stat_type::MAX, "max"},
    {recorder::stat_type::MIN, "min"},
    {recorder::stat_type::VAR, "var"},
    {recorder::stat_type::STD, "std"},
    {recorder::stat_type::COUNT, "count"},
    {recorder::stat_type::THROUGHPUT, "throughput"}
};

const std::unordered_map<recorder::modifier_type, std::string> recorder::mod_string = {
    {recorder::modifier_type::NONE, "none"},
    {recorder::modifier_type::GT, "greater than"},
    {recorder::modifier_type::LT, "less than"}
};

const std::unordered_map<std::string, recorder::stat_type> recorder::string_stat = {
    {"sum", recorder::stat_type::SUM},
    {"mean", recorder::stat_type::MEAN},
    {"time average", recorder::stat_type::TIME_AVERAGE},
    {"max", recorder::stat_type::MAX},
    {"min", recorder::stat_type::MIN},
    {"var", recorder::stat_type::VAR},
    {"std", recorder::stat_type::STD},
    {"count", recorder::stat_type::COUNT},
    {"throughput", recorder::stat_type::THROUGHPUT}
};

recorder::recorder(std::string module_name, std::string info, int verbosity, data_type type)
    : verbosity(verbosity)
    , info(info)
    , module_name(module_name)
    , file_name(module_name + "_" + info + ".dat")
    , dtype(type) {

    if (verbosity <= sc_core::sc_report_handler::get_verbosity_level()) {
        ofile.open((dir + "/" + file_name).c_str());

        if (!ofile.is_open()) {
            std::cerr << "Error: Failed to open file " << file_name << std::endl;
            exit(1);
        }
    }

    recorder_map[module_name + "_" + info] = this;
}

recorder::~recorder() {
    ofile.close();

    auto it = recorder_map.find(module_name + "_" + info);
    if (it != recorder_map.end() && it->second == this) {
        recorder_map.erase(it);
    }

    stats_list.clear();
}

void recorder::set_output_dir(const char *dir) {
    recorder::dir = dir;
    struct stat st;

    if (stat(dir, &st) == -1) {
        int status = system(("mkdir -p " + std::string(dir)).c_str()); // Creating a directory
        if (status != 0)
            std::cerr << "Could not create directory " << dir << "\nError: Returned " << status << std::endl;
        else
            std::cout << "Created directory " << dir << std::endl;
    }
}

void recorder::validate_stats() const {
    for (auto& stat : stats_list) {
        switch (stat.first.type) {
            case stat_type::SUM:
                break;
            case stat_type::MEAN:
                if (stats_list.find(stat_key{stat_type::SUM, stat.first.mod, stat.first.param}) == stats_list.end()) {
                    SC_REPORT_ERROR("stat missing", "sum is required for mean");
                }
                break;
            case stat_type::TIME_AVERAGE:
                break;
            case stat_type::VAR:
                if (stats_list.find(stat_key{stat_type::SUM, stat.first.mod, stat.first.param}) == stats_list.end()) {
                    SC_REPORT_ERROR("stat missing", "sum is required for variance");
                }
                break;
            case stat_type::STD:
                if (stats_list.find(stat_key{stat_type::VAR, stat.first.mod, stat.first.param}) == stats_list.end()) {
                    SC_REPORT_ERROR("stat missing", "variance is required for standard deviation");
                }
                break;
            case stat_type::COUNT:
            case stat_type::THROUGHPUT:
            case stat_type::MAX:
            case stat_type::MIN:
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", "unknown");
                break;
        }
    }
}

double recorder::get_stat(stat_type stat, modifier_type mod, double param) const {
    double key_param = (mod == modifier_type::NONE) ? 0.0 : param;
    stat_key key{stat, mod, key_param};
    if (stats_list.find(key) == stats_list.end()) {
        SC_REPORT_ERROR("stat not added", stat_string.at(stat).c_str());
    }

    stat_key count_key{stat_type::COUNT, mod, key_param};
    if (stats_list.find(count_key) == stats_list.end()) {
        SC_REPORT_ERROR("stat not added", "count");
    }

    uint64_t count = *((uint64_t *) stats_list.at(count_key).get());
    switch(stat) {
        case stat_type::SUM:
            return to_double(stats_list.at(key).get(), this->dtype);
        case stat_type::MEAN:
            return (count == 0) ? 0 : to_double(stats_list.at(stat_key{stat_type::SUM, mod, key_param}).get(), this->dtype) / count;
        case stat_type::TIME_AVERAGE: {
            tavg_t *tavg = (tavg_t*)stats_list.at(key).get();
            double elapsed = (sc_core::sc_time_stamp() - tavg->start_time).to_seconds();
            if (elapsed <= 0) return 0;
            double total_area = tavg->tavg_value + tavg->old_value * (sc_core::sc_time_stamp() - tavg->time).to_seconds();
            return total_area / elapsed;
        }
        case stat_type::COUNT:
            return static_cast<double>(count);
        case stat_type::THROUGHPUT: {
            sc_core::sc_time *start_time = (sc_core::sc_time *) stats_list.at(key).get();
            double elapsed = (sc_core::sc_time_stamp() - *start_time).to_seconds();
            return (count == 0 || elapsed <= 0) ? 0 : (count / elapsed);
        }
        case stat_type::VAR: {
            if (count == 0) return 0;
            double xsquare = *((double *) (stats_list.at(key).get())) / count;
            double mean = to_double(stats_list.at(stat_key{stat_type::SUM, mod, key_param}).get(), this->dtype) / count;
            return std::max(0.0, xsquare - mean * mean);
        }
        case stat_type::STD: {
            double var = get_stat(stat_type::VAR, mod, key_param);
            return sqrt(var);
        }
        case stat_type::MAX:
            return to_double(stats_list.at(key).get(), this->dtype);
        case stat_type::MIN: {
            min_t *m = (min_t *) stats_list.at(key).get();
            if (!m->initialized) return 0;
            switch (this->dtype) {
                case data_type::SC_TIME:
                    return m->t_val.to_seconds();
                case data_type::DOUBLE:
                case data_type::TAVG:
                    return m->d_val;
                case data_type::UINT:
                    return static_cast<double>(m->u_val);
                default:
                    return 0;
            }
        }
        default:
            SC_REPORT_ERROR("unknown stat type", stat_string.at(stat).c_str());
    }

    return 0;
}

std::string recorder::get_stats() const {
    validate_stats();
    std::string json = "{";
    json += "\"name\":\"" + info + "\",";
    json += "\"stats\":[";
    for (auto &stat: stats_list) {
        json += "{\"type\":\"" + stat_string.at(stat.first.type) + "\",";
        json += "\"modifier\":\"" + mod_string.at(stat.first.mod) + "\",";
        double val = get_stat(stat.first.type, stat.first.mod, stat.first.param);
        // Check if value is valid number
        if (std::isnan(val)) {
            json += "\"value\":\"NaN\"},";
        } else if (std::isinf(val)) {
            json += "\"value\":\"Inf\"},";
        } else {
            json += "\"value\":" + std::to_string(val) + "},";
        }
    }
    if (!stats_list.empty()) json.pop_back();
    json += "]},";
    return json;
}

void recorder::print_average_stats(std::string module_name, std::list<std::pair<std::string, std::string>> stats) {
    // std::cout << module_name << " " << stats.size() << std::endl;
    std::ofstream avg_file((dir + "/" + "stats.dat").c_str(), (first_stats_call ? std::ios::out : std::ios::app));
    first_stats_call = false;

    if (!avg_file.is_open()) {
        std::cerr << "Error: Failed to open file " << dir + "/" + "stats.dat" << std::endl;
        return;
    }

    std::stringstream ss;
    ss << "############ " << module_name << " ############\n";
    for (auto it = stats.begin(); it != stats.end(); it++) {
        ss << it->first << ": " << it->second << "\n";
    }
    avg_file << ss.str() << std::endl;
    avg_file.close();
}

void recorder::clear_stats() {
    for (auto &stat: stats_list) {
        switch(stat.first.type) {
            case stat_type::SUM:
                reset_data(stat.second.get(), this->dtype);
                break;
            case stat_type::MEAN:
                break;
            case stat_type::TIME_AVERAGE:
                reset_data(stat.second.get(), data_type::TAVG);
                break;
            case stat_type::VAR:
                reset_data(stat.second.get(), data_type::DOUBLE);
                break;
            case stat_type::THROUGHPUT:
                *((sc_core::sc_time *) stat.second.get()) = sc_core::sc_time_stamp();
                break;
            case stat_type::MAX:
                reset_data(stat.second.get(), this->dtype);
                break;
            case stat_type::MIN:
                *((min_t *) stat.second.get()) = min_t();
                break;
            case stat_type::COUNT:
                reset_data(stat.second.get(), data_type::UINT);
                break;
            case stat_type::STD:
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", stat_string.at(stat.first.type).c_str());
        }
    }
}

void recorder::flush() {
    if (ofile.is_open()) {
        ofile.flush();
    }
}

void recorder::close_file() {
    ofile.close();
}
