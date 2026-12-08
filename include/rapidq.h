#pragma once

#include <graphviz/gvc.h>

#include "systemc"
#include "recorder.h"

#include <iostream>
#include <list>
#include <iomanip>

#define MODEL_REPORT(VERB) {std::ostringstream ss;           \
    ss << "@";                                              \
    ss.fill('0');                                           \
    ss.width(16);                                           \
    ss << std::fixed << std::setprecision(0) <<             \
    (sc_core::sc_time_stamp().to_seconds()*1E12) << " ps: ";\
    ss.fill(' ');                                           \
    ss.width(20);                                           \
    ss << this->name() << ": ";                             \
    if (sc_core::sc_report_handler::get_verbosity_level() >= VERB)   \
        std::cout << ss.str().c_str();}                     \
    if (sc_core::sc_report_handler::get_verbosity_level() >= VERB)   \
        std::cout

class rapidq {
    friend class rapidq_module;
    friend class crossbar;
    friend class double_ring;
    friend class source;
    friend class source_mm;
    friend class closed_sys_source;
    friend class clocked_source;
    friend class sink;
    friend class clocked_sink;
    friend class socket_monitor;
    friend class fork;
    friend class fork_overflow;
    friend class fork_rr;
    friend class fork_dd;
    friend class fork_burst;
    friend class fifo;
    friend class merge;
    friend class server;
    friend class route_modifier;
    friend class parallel_server;
    friend class crossbar;
    friend class routing_table;
    friend class router;
    friend class double_ring;
    friend class mesh_2d;

    static uint64_t global_seed;

    static std::string dir;
    // static std::ofstream config_file;

    static bool tracking_on;
    static std::string tracked_stat;
    static recorder *tracked_recorder;
    static std::shared_ptr<recorder> tracked_stat_recorder;
    static double (*tracked_stat_func)(double);

    static bool graph_on;
    static GVC_t *gvc;
    static std::string graph_file_name;
    static unsigned graph_depth;

    static Agraph_t *g;

public:
    static void set_output_dir(const char *dir);
    static inline std::string get_output_dir() { return dir; }

    static void set_tracked_stat(std::string module_name, std::string metric, std::string stat, double (*stat_func)(double) = [] (double x) { return x; });

    static void print_stats(std::string file_name);
    static void clear_stats();

    static void run_simulation(sc_core::sc_time window = sc_core::SC_ZERO_TIME, unsigned num_windows = 1, unsigned num_warmup_windows = 0, bool windowed_stats = false);
    static void run_simulation_interactive(sc_core::sc_time window = sc_core::SC_ZERO_TIME, unsigned num_warmup_windows = 0);

    static int plot(std::string ofile_name, std::list<std::string> plot_list);
    static int event_plot(std::string ofile_name, std::list<std::string> plot_list, bool show = false);

    static void initialize_graph(std::string graph_name, unsigned depth = -1);
    static void create_graph();
    static inline bool is_graph_on() { return graph_on; };
    static inline unsigned get_graph_depth() { return graph_depth; };

    static inline void set_global_seed(uint64_t seed) { global_seed = seed; }
    static inline uint64_t get_global_seed() { return global_seed; }
};
