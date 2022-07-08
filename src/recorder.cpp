#include "recorder.h"
#include <sys/stat.h>
#include <cstring>
#include <cstdlib>

std::string recorder::dir = ".";
std::ofstream recorder::config_file;
std::unordered_map<std::string, recorder*> recorder::recorder_map;
bool recorder::first_stats_call = true;

recorder::recorder(std::string module_name, std::string info, int verbosity)
    : verbosity(verbosity)
    , info(info)
    , module_name(module_name)
    , file_name(module_name + "_" + info + ".dat") {

    struct stat st;
    if (stat(dir.c_str(), &st) == -1) {
        int status = system(("mkdir -p " + dir).c_str()); // Creating a directory
        if (status == -1)
            std::cerr << "Error : " << strerror(errno) << std::endl;
        else
            std::cout << "Created directory " << dir << std::endl;
    }

    ofile.open((dir + "/" + file_name).c_str());

    if (!ofile.is_open()) {
        std::cerr << "Error: Failed to open file " << file_name << std::endl;
        exit(1);
    }

    recorder_map[module_name + "_" + info] = this;
}

recorder::~recorder() {
    ofile.close();
}

void recorder::record_event(sc_core::sc_time time_val, std::string msg) {
    if (verbosity <= sc_core::sc_report_handler::get_verbosity_level()) {
        ofile << time_val.to_seconds() << " " << msg << "\n";
    }
}

void recorder::set_output_dir(const char *dir) {
    recorder::dir = dir;
}

int recorder::plot(std::string ofile_name, std::list<std::string> plot_list) {
    std::string plot_cmd = "../src/plot_scripts/plotter.py " + dir + "/" + ofile_name + " ";

    for (auto it = plot_list.begin(); it != plot_list.end(); it++) {
        recorder *rec = recorder_map[*it];
        plot_cmd += dir + "/" + rec->file_name + " " + rec->info + " " +
            rec->module_name + " ";
    }

    std::cout << "Plotting " << plot_cmd << std::endl;
    return system(plot_cmd.c_str());
}

int recorder::event_plot(std::string ofile_name, std::list<std::string> plot_list, bool show) {
    std::string plot_cmd = "../src/plot_scripts/event_plotter.py " + dir + "/" + ofile_name + " ";

    for (auto it = plot_list.begin(); it != plot_list.end(); it++) {
        recorder *rec = recorder_map[*it];
        plot_cmd += dir + "/" + rec->file_name + " " + rec->module_name + " ";
    }

    if (show)
        plot_cmd += " show";

    std::cout << "Plotting " << plot_cmd << std::endl;
    return system(plot_cmd.c_str());
}

void recorder::print_average_stats(std::string module_name, std::list<std::pair<std::string, std::string>> stats) {
    // std::cout << "Opening file " << dir + "/" + "stats.dat" << std::endl;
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

void recorder::close_file() {
    ofile.close();
}