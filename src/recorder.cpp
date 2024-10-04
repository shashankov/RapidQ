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
            return *((unsigned*)data);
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
            ((tavg_t*)result)->start_time = sc_core::sc_time_stamp();
            break;
        case data_type::STRING:
            *((std::string*)result) = "";
            break;
        case data_type::UINT:
            *((unsigned*)result) = 0;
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
            *((unsigned *)result) = (unsigned)data;
            break;
        default:
            SC_REPORT_ERROR("unknown data type", "unknown");
            break;
    }
}

const std::unordered_map<recorder::stat_type, std::string> recorder::stat_string = {
    {recorder::stat_type::MEAN, "mean"},
    {recorder::stat_type::TIME_AVERAGE, "time average"},
    {recorder::stat_type::MAX, "max"},
    {recorder::stat_type::MIN, "min"},
    {recorder::stat_type::VAR, "var"},
    {recorder::stat_type::STD, "std"},
    {recorder::stat_type::COUNT, "count"},
    {recorder::stat_type::THROUGHPUT, "throughput"}
};

const std::unordered_map<std::string, recorder::stat_type> recorder::string_stat = {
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
        switch (stat.first) {
            case stat_type::MEAN:
            case stat_type::TIME_AVERAGE:
                break;
            case stat_type::VAR:
                if (stats_list.find(stat_type::MEAN) == stats_list.end()) {
                    SC_REPORT_ERROR("stat missing", "mean is required for variance");
                }
                break;
            case stat_type::STD:
                if (stats_list.find(stat_type::VAR) == stats_list.end()) {
                    SC_REPORT_ERROR("stat missing", "variance is required for standard deviation");
                }
                break;
            case stat_type::COUNT:
            case stat_type::THROUGHPUT:
            case stat_type::MAX:
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", "unknown");
                break;
        }
    }
}

double recorder::get_stat(stat_type stat) const {
    if (stats_list.find(stat) == stats_list.end()) {
        SC_REPORT_ERROR("stat not added", stat_string.at(stat).c_str());
    }

    switch(stat) {
        case stat_type::MEAN:
            return (count == 0) ? 0 : (to_double(stats_list.at(stat).get(), this->dtype)/count);
        case stat_type::TIME_AVERAGE: {
            tavg_t *tavg = (tavg_t*)stats_list.at(stat).get();
            return (count == 0) ? 0 : (to_double(stats_list.at(stat).get(), data_type::TAVG)
                / (sc_core::sc_time_stamp() - tavg->start_time).to_seconds());
        }
        case stat_type::COUNT:
            return (count);
        case stat_type::THROUGHPUT: {
            sc_core::sc_time *start_time = (sc_core::sc_time *) stats_list.at(stat).get();
            return (count == 0) ? 0 : (count / (sc_core::sc_time_stamp() - *start_time).to_seconds());
        }
        case stat_type::VAR: {
            double xsquare = *((double *) (stats_list.at(stat).get()))/count;
            double mean = to_double(stats_list.at(stat_type::MEAN).get(), this->dtype)/count;
            return count == 0 ? 0 : (xsquare - mean*mean);
        }
        case stat_type::STD: {
            double var = get_stat(stat_type::VAR);
            return sqrt(var);
        }
        case stat_type::MAX:
            return to_double(stats_list.at(stat).get(), this->dtype);
        default:
            SC_REPORT_ERROR("unknown stat type", stat_string.at(stat).c_str());
    }

    return 0;
}

std::string recorder::get_stats() const {
    std::string json = "{";
    json += "\"name\":\"" + info + "\",";
    json += "\"stats\":[";
    if (stats_list.empty()) json += ",";
    for (auto &stat: stats_list) {
        json += "{\"type\":\"" + stat_string.at(stat.first) + "\",";
        json += "\"value\":" + std::to_string(get_stat(stat.first)) + "},";
    }
    json.pop_back();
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
    count = 0;
    for (auto &stat: stats_list) {
        switch(stat.first) {
            case stat_type::MEAN:
                reset_data(stat.second.get(), this->dtype);
                break;
            case stat_type::TIME_AVERAGE:
                reset_data(stat.second.get(), data_type::TAVG);
                break;
            case stat_type::VAR:
                reset_data(stat.second.get(), data_type::DOUBLE);
                break;
            case stat_type::THROUGHPUT:
                *((sc_core::sc_time *) stat.second.get()) = sc_core::sc_time_stamp();
            case stat_type::COUNT:
            case stat_type::STD:
                break;
            default:
                SC_REPORT_ERROR("unknown stat type", stat_string.at(stat.first).c_str());
        }
    }
}

void recorder::close_file() {
    ofile.close();
}
