#include "recorder.h"
#include <fstream>
#include <sstream>

std::unordered_map<std::string, recorder*> recorder::recorder_map;
bool recorder::first_stats_call = true;

double recorder::to_double(void* data) {
    switch (dtype) {
        case data_type::SC_TIME:
            return ((sc_core::sc_time*)data)->to_seconds();
        case data_type::DOUBLE:
            return *((double*)data);
        case data_type::STRING:
            SC_REPORT_ERROR("data type cannot be converted to double", "string");
            return -1;
        default:
            SC_REPORT_ERROR("unknown data type", "unknown");
            return -1;
    }
}

void recorder::from_double(double data, void* result) {
    switch (dtype) {
            case data_type::SC_TIME:
                *((sc_core::sc_time *)result) = sc_core::sc_time::from_seconds(data);
                break;
            case data_type::DOUBLE:
                *((double *)result) = data;
                break;
            case data_type::STRING:
                SC_REPORT_ERROR("data type cannot be converted from double", "string");
                break;
            default:
                SC_REPORT_ERROR("unknown data type", "unknown");
                break;
        }
    }

std::unordered_map<recorder::stat_type, std::string> recorder::stat_string = {
    {recorder::stat_type::MEAN, "mean"},
    {recorder::stat_type::MAX, "max"},
    {recorder::stat_type::MIN, "min"},
    {recorder::stat_type::VAR, "var"},
    {recorder::stat_type::STD, "std"},
    {recorder::stat_type::COUNT, "count"}
};

recorder::recorder(std::string module_name, std::string info, int verbosity, data_type type)
    : verbosity(verbosity)
    , info(info)
    , module_name(module_name)
    , file_name(module_name + "_" + info + ".dat")
    , dtype(type) {

    if (verbosity >= sc_core::sc_report_handler::get_verbosity_level()) {
        std::string dir = faas::get_output_dir();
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

    stats_list.clear();
}

std::string recorder::get_stats() {
    std::string json = "{";
    json += "\"name\":\"" + info + "\",";
    json += "\"stats\":[";
    if (stats_list.empty()) json += ",";
    for (auto &stat: stats_list) {
        json += "{\"type\":\"" + stat_string[stat.first] + "\",";
        json += "\"value\":";
        switch(stat.first) {
            case stat_type::MEAN:
                json += std::to_string(to_double(stat.second.get())/count);
                break;
            case stat_type::COUNT:
                json += std::to_string(count);
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", stat_string[stat.first].c_str());
        }
        json += "},";
    }
    json.pop_back();
    json += "]},";
    return json;
}

void recorder::print_average_stats(std::string module_name, std::list<std::pair<std::string, std::string>> stats) {
    // std::cout << module_name << " " << stats.size() << std::endl;
    std::string dir = faas::get_output_dir();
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
    count = 0;
    for (auto &stat: stats_list) {
        switch(stat.first) {
            case stat_type::MEAN:
                from_double(0, stat.second.get());
                break;
            case stat_type::COUNT:
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", stat_string[stat.first].c_str());
        }
    }
}

void recorder::close_file() {
    ofile.close();
}
