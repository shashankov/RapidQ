#include "rapidq.h"

#include "rapidq_module.h"

#include <fstream>
#include <sys/stat.h>
#include <cstdlib>
#include <cstring>

std::string rapidq::dir = ".";
// std::ofstream rapidq::config_file;

bool rapidq::tracking_on = false;
std::string rapidq::tracked_stat;
recorder *rapidq::tracked_recorder;
std::shared_ptr<recorder> rapidq::tracked_stat_recorder;
double (*rapidq::tracked_stat_func)(double) = NULL;

bool rapidq::graph_on = false;
GVC_t *rapidq::gvc = nullptr;
Agraph_t *rapidq::g = nullptr;
std::string rapidq::graph_file_name = "";
unsigned rapidq::graph_depth = -1;

uint64_t rapidq::global_seed = 0;

void rapidq::set_output_dir(const char *dir) {
    rapidq::dir = dir;
    struct stat st;

    if (stat(dir, &st) == -1) {
        int status = system(("mkdir -p " + std::string(dir)).c_str()); // Creating a directory
        if (status != 0)
            std::cerr << "Could not create directory " << dir << "\nError: Returned " << status << std::endl;
        else
            std::cout << "Created directory " << dir << std::endl;
    }

    recorder::set_output_dir(dir);
}

void rapidq::set_tracked_stat(std::string module_name, std::string metric, std::string stat, double (*stat_func)(double)) {
    std::string recorder_name = module_name + "_" + metric;

    tracking_on = true;
    tracked_stat = stat;
    tracked_recorder = recorder::get_recorder(recorder_name);
    tracked_stat_func = stat_func;

    tracked_stat_recorder = std::make_shared<recorder>("rapidq", "mean_" +
        recorder_name, sc_core::SC_MEDIUM, recorder::data_type::DOUBLE);
    tracked_stat_recorder->add_stats<double>({recorder::stat_type::SUM, recorder::stat_type::MEAN,
        recorder::stat_type::VAR, recorder::stat_type::STD});
}

void rapidq::print_stats(std::string file_prefix) {
    std::unordered_map<std::string, std::list<std::string>> stats_messages;
    for (auto recorder_it = recorder::recorder_map_begin(); recorder_it != recorder::recorder_map_end(); ++recorder_it) {
        if (stats_messages.find(recorder_it->second->get_module_name()) == stats_messages.end()) {
            stats_messages[recorder_it->second->get_module_name()] = std::list<std::string>();
        }
        stats_messages[recorder_it->second->get_module_name()].push_back(recorder_it->second->get_stats());
    }

    std::string json = "{";
    json += "\"seed\": " + std::to_string(rapidq::global_seed) + ",";

    json += "\"modules\":[";
    for (auto &stats_message: stats_messages) {
        json += "{\"name\":\"" + stats_message.first + "\",";
        json += "\"counters\":[";
        for (auto &stat: stats_message.second) {
            json += stat;
        }
        if (!stats_message.second.empty()) json.pop_back();
        json += "]},";
    }
    if (!stats_messages.empty()) json.pop_back();
    json += "]}";

    std::string file_path = dir + "/" + file_prefix + ".json";
    std::ofstream avg_file(file_path.c_str(), std::ios::out);

    if (!avg_file.is_open()) {
        std::cerr << "Error: Failed to open file " << file_path << std::endl;
        return;
    }

    avg_file << json << std::endl;
    avg_file.close();

    int status = std::system(("cd " + dir + " && python3 -m json.tool " +
        file_prefix + ".json > " + file_prefix + ".pretty.json").c_str());
    if (status != 0)
        std::cerr << "Could not make json pretty\nError: Returned " << status << std::endl;
}

void rapidq::clear_stats() {
    for (auto recorder_it = recorder::recorder_map_begin(); recorder_it != recorder::recorder_map_end(); ++recorder_it) {
        recorder_it->second->clear_stats();
    }
}

void rapidq::run_simulation(sc_core::sc_time window, unsigned num_windows, unsigned num_warmup_windows, bool windowed_stats) {
    if (window == sc_core::SC_ZERO_TIME) {
        sc_core::sc_start();
    } else {
        if (num_warmup_windows != 0) {
            // Warming up
            std::cout << "Warming up..." << std::endl;
            for (unsigned i = 0; i < num_warmup_windows; i++) {
                sc_core::sc_start(window);
                if (tracking_on) {
                    tracked_stat_recorder->record_event(sc_core::sc_time_stamp(),
                        tracked_stat_func(tracked_recorder->get_stat(tracked_stat)));
                    tracked_recorder->clear_stats();
                }
            }

            print_stats("warmup_stats");

            // Clear stats collected during warmup
            clear_stats();
            std::cout << "Stats cleared... Continuing simulation..." << std::endl;
        } else {
            std::cout << "Skipping warmup..." << std::endl;
        }

        for (unsigned i = 0; i < num_windows; i++) {
            if (windowed_stats && i > 0) {
                clear_stats();
            }
            sc_core::sc_start(window);
            if (tracking_on) {
                tracked_stat_recorder->record_event(sc_core::sc_time_stamp(),
                    tracked_stat_func(tracked_recorder->get_stat(tracked_stat)));
                tracked_recorder->clear_stats();
            }

            if (windowed_stats) {
                print_stats("stats_" + std::to_string(i));
            }

            if (rapidq_module::are_all_modules_done()) {
                break; // All modules are done
            }
        }
        if (sc_core::sc_get_status() != sc_core::SC_STOPPED) {
            sc_core::sc_stop();
        }
    }

    print_stats("stats");
}


void rapidq::run_simulation_interactive(sc_core::sc_time window, unsigned num_warmup_windows) {
    if (window == sc_core::SC_ZERO_TIME) {
        SC_REPORT_ERROR("rapidq", "Interactive mode is not supported for zero time window");
    } else {
        if (num_warmup_windows != 0) {
            // Warming up
            std::cout << "Warming up..." << std::endl;
            for (unsigned i = 0; i < num_warmup_windows; i++) {
                sc_core::sc_start(window);
                if (tracking_on) {
                    tracked_stat_recorder->record_event(sc_core::sc_time_stamp(),
                        tracked_stat_func(tracked_recorder->get_stat(tracked_stat)));
                    tracked_recorder->clear_stats();
                }
            }

            print_stats("warmup_stats");

            // Clear stats collected during warmup
            clear_stats();
            std::cout << "Stats cleared... Continuing simulation..." << std::endl;
        } else {
            std::cout << "Skipping warmup..." << std::endl;
        }

        unsigned num_windows = 1;
        while (true) {
            for (unsigned i = 0; i < num_windows; i++) {
                sc_core::sc_start(window);
                if (tracking_on) {
                    tracked_stat_recorder->record_event(sc_core::sc_time_stamp(),
                        tracked_stat_func(tracked_recorder->get_stat(tracked_stat)));
                    tracked_recorder->clear_stats();
                }
            }

            print_stats("stats");

            std::cout << "Continue for how many more windows? (0 to exit) ";
            std::cin >> num_windows;
            if (num_windows == 0) {
                break;
            }

            for (auto recorder_it = recorder::recorder_map_begin(); recorder_it != recorder::recorder_map_end(); ++recorder_it) {
                recorder_it->second->clear_stats();
            }
        }
        if (sc_core::sc_get_status() != sc_core::SC_STOPPED) {
            sc_core::sc_stop();
        }
    }

    print_stats("stats");
}

static std::string resolve_plot_script(const std::string& script_name) {
    struct stat st;
    std::string local = "./src/plot_scripts/" + script_name;
    if (stat(local.c_str(), &st) == 0) return local;
    std::string parent = "../src/plot_scripts/" + script_name;
    if (stat(parent.c_str(), &st) == 0) return parent;
#ifdef RAPIDQ_PLOT_SCRIPTS_DIR
    return std::string(RAPIDQ_PLOT_SCRIPTS_DIR) + "/" + script_name;
#else
    return parent;
#endif
}

int rapidq::plot(std::string ofile_name, std::list<std::string> plot_list) {
    std::string plot_cmd = resolve_plot_script("plotter.py") + " " + dir + "/" + ofile_name + " ";

    for (auto it = plot_list.begin(); it != plot_list.end(); it++) {
        recorder *rec = recorder::get_recorder(*it);
        rec->flush();
        plot_cmd += dir + "/" + rec->get_file_name() + " " + rec->get_info() + " " +
            rec->get_module_name() + " ";
    }

    std::cout << "Plotting " << plot_cmd << std::endl;
    return system(plot_cmd.c_str());
}

int rapidq::event_plot(std::string ofile_name, std::list<std::string> plot_list, bool show) {
    std::string plot_cmd = resolve_plot_script("event_plotter.py") + " " + dir + "/" + ofile_name + " ";

    for (auto it = plot_list.begin(); it != plot_list.end(); it++) {
        recorder *rec = recorder::get_recorder(*it);
        rec->flush();
        plot_cmd += dir + "/" + rec->get_file_name() + " " + rec->get_module_name() + " ";
    }

    if (show)
        plot_cmd += " show";

    std::cout << "Plotting " << plot_cmd << std::endl;
    return system(plot_cmd.c_str());
}

void rapidq::initialize_graph(std::string graph_name, unsigned depth) {
    graph_on = true;
    graph_file_name = graph_name;
    graph_depth = depth;

    gvc = gvContext();
    g = agopen((char *)graph_name.c_str(), Agdirected, NULL);
    agsafeset(g, (char *)"rankdir", (char *)"LR", (char *)"TD");
}

void rapidq::create_graph() {
    if (graph_on) {
        gvLayout(gvc, g, "sfdp");
        gvRenderFilename(gvc, g, "svg", (dir + "/" + graph_file_name + ".svg").c_str());
        gvFreeLayout(gvc, g);
        agclose(g);
        gvFreeContext(gvc);
    } else {
        std::cerr << "No graph to create" << std::endl;
    }
}
