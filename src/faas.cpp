#include "faas.h"
#include "recorder.h"

#include <fstream>
#include <sys/stat.h>
#include <cstdlib>
#include <cstring>

std::string faas::dir = ".";
std::ofstream faas::config_file;

void faas::set_output_dir(const char *dir) {
    faas::dir = dir;
    struct stat st;

    if (stat(dir, &st) == -1) {
        int status = system(("mkdir -p " + std::string(dir)).c_str()); // Creating a directory
        if (status != 0)
            std::cerr << "Could not create directory " << dir << "\nError: Returned " << status << std::endl;
        else
            std::cout << "Created directory " << dir << std::endl;
    }
}

std::string faas::get_output_dir() {
    return faas::dir;
}

void faas::print_stats(std::string file_prefix) {
    std::unordered_map<std::string, std::list<std::string>> stats_messages;
    for (auto &recorder: recorder::recorder_map) {
        if (stats_messages.find(recorder.second->module_name) == stats_messages.end()) {
            stats_messages[recorder.second->module_name] = std::list<std::string>();
        }
        stats_messages[recorder.second->module_name].push_back(recorder.second->get_stats());
    }

    std::string json = "{\"modules\":[";
    for (auto &stats_message: stats_messages) {
        json += "{\"name\":\"" + stats_message.first + "\",";
        json += "\"counters\":[";
        for (auto &stat: stats_message.second) {
            json += stat;
        }
        json.pop_back();
        json += "]},";
    }
    json.pop_back();
    json += "]}";

    std::string file_path = dir + "/" + file_prefix + ".json"; 
    std::ofstream avg_file(file_path.c_str(), std::ios::out);

    if (!avg_file.is_open()) {
        std::cerr << "Error: Failed to open file " << file_path << std::endl;
        return;
    }

    avg_file << json << std::endl;
    avg_file.close();

    int status = std::system(("cd " + dir + " && python3 -m json.tool " + file_prefix + ".json > " + file_prefix + ".pretty.json").c_str());
    if (status != 0)
        std::cerr << "Could not make json pretty\nError: Returned " << status << std::endl;
}

void faas::clear_stats() {
    for (auto &recorder: recorder::recorder_map) {
        recorder.second->clear_stats();
    }
}

void faas::run_simulation(sc_core::sc_time window, unsigned num_windows, unsigned num_warmup_windows) {
    if (window == sc_core::SC_ZERO_TIME) {
        sc_core::sc_start();
    } else {
        // Warming up
        std::cout << "Warming up..." << std::endl;
        for (unsigned i = 0; i < num_warmup_windows; i++) {
            sc_core::sc_start(window);
        }
        
        print_stats("warmup_stats");
        clear_stats();
        std::cout << "Stats cleared... Continuing simulation..." << std::endl;
        
        // Clear stats collected during warmup
        for (unsigned i = 0; i < num_windows; i++) {
            sc_core::sc_start(window);
        }
        sc_core::sc_stop();
    }

    print_stats("stats");
}

int faas::plot(std::string ofile_name, std::list<std::string> plot_list) {
    std::string plot_cmd = "../src/plot_scripts/plotter.py " + dir + "/" + ofile_name + " ";

    for (auto it = plot_list.begin(); it != plot_list.end(); it++) {
        recorder *rec = recorder::recorder_map[*it];
        plot_cmd += dir + "/" + rec->file_name + " " + rec->info + " " +
            rec->module_name + " ";
    }

    std::cout << "Plotting " << plot_cmd << std::endl;
    return system(plot_cmd.c_str());
}

int faas::event_plot(std::string ofile_name, std::list<std::string> plot_list, bool show) {
    std::string plot_cmd = "../src/plot_scripts/event_plotter.py " + dir + "/" + ofile_name + " ";

    for (auto it = plot_list.begin(); it != plot_list.end(); it++) {
        recorder *rec = recorder::recorder_map[*it];
        plot_cmd += dir + "/" + rec->file_name + " " + rec->module_name + " ";
    }

    if (show)
        plot_cmd += " show";

    std::cout << "Plotting " << plot_cmd << std::endl;
    return system(plot_cmd.c_str());
}
