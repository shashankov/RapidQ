#include "source_trace.h"
#include "fifo_flit.h"
#include "server_flit.h"
#include "replicate.h"
#include "fusion_server.h"
#include "fork_dd.h"
#include "fork_overflow.h"
#include "merge.h"
#include "sink.h"

#include <unordered_map>

#define MAX_UNROLL 64

class render_source: public source_trace {
    std::unordered_map<int, int> latency_function = {
        {1, 17 + 7},
        {2, 18 + 7},
        {4, 18 + 7},
        {8, 21 + 7},
        {16, 25 + 7},
        {32, 27 + 7},
        {64, 38 + 7}
    };
    std::vector<double> mod_sizes;
    uint64_t count = 0;
public:
    render_source(sc_core::sc_module_name name, std::string filename, std::string mod_sizes_filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {
        std::ifstream mod_sizes_file(mod_sizes_filename);
        if (!mod_sizes_file.is_open()) {
            std::cout << "Could not open file " << mod_sizes_filename << std::endl;
            exit(1);
        }
        double mod_size;
        while (mod_sizes_file >> mod_size) {
            mod_sizes.push_back(mod_size);
        }
        if (mod_sizes.empty()) {
            std::cerr << "Error: Empty mod_sizes file " << mod_sizes_filename << std::endl;
            exit(1);
        }
    }

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = 1;

        module_params["top.raster_fifo"] = 1;
        module_params["top.raster_server"] = packet_data["max_index"] / packet_data["line_width"] * std::max(4.0, ceil(packet_data["line_width"] / mod_sizes[0]));
        count += packet_data["max_index"] / packet_data["line_width"] * std::max(4.0, ceil(packet_data["line_width"] / mod_sizes[0]));
        module_params["top.zculling_fifo"] = 0;
        for (unsigned i = 1; i < MAX_UNROLL; i++) {
            module_params["top.zculling_fifo"] += packet_data["count" + std::to_string(i)] * ceil(i / mod_sizes[0]);
            // module_params["top.zculling_fifo"] += packet_data["count" + std::to_string(i)] * (i / mod_sizes[0]);
        }
        module_params["top.zculling_fifo"] = std::max(1.0, module_params["top.zculling_fifo"]);
        if (module_params["top.zculling_fifo"] == module_params["top.raster_server"]) {
            std::cout << "Warning: Z-Culling FIFO throughput less than Raster Server throughput: "
                << module_params["top.zculling_fifo"] << " < " << module_params["top.raster_server"] << std::endl;
        }

        module_params["top.zculling_server"] = (module_params["top.zculling_fifo"] + this->latency_function[(int) round(mod_sizes[0])] + packet_data["eof"] * 1920 * 1080 / mod_sizes[0]);

        if (packet_data["eof"] == 1) {
            std::cout << "Total Raster Time: " << count << " seconds" << std::endl;
        }
    }
};

std::string trace_file_name;

SC_MODULE(Top)
{
    render_source   *initiator;

    fifo_flit             *raster_fifo;
    server_flit      *raster_server;
    fifo_flit             *zculling_fifo;
    server_flit      *zculling_server;
    sink             *sink_module;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> raster_full, zculling_full;

    Top(::sc_core::sc_module_name name, std::string trace_filename, std::string mod_sizes_filename, std::string fifo_sizes_filename) : ::sc_core::sc_module(name) {
        initiator   = new render_source("initiator", trace_file_name, mod_sizes_filename, false);

        std::ifstream fifo_sizes_file(fifo_sizes_filename);
        if (!fifo_sizes_file.is_open()) {
            std::cout << "Could not open file " << fifo_sizes_filename << std::endl;
            exit(1);
        }
        unsigned zculling_fifo_size;
        if (!(fifo_sizes_file >> zculling_fifo_size)) {
            std::cerr << "Error: Failed to read zculling_fifo_size from " << fifo_sizes_filename << std::endl;
            exit(1);
        }

        raster_fifo = new fifo_flit("raster_fifo", -1, 1);
        raster_server = new server_flit("raster_server");
        zculling_fifo = new fifo_flit("zculling_fifo", zculling_fifo_size, 1);
        zculling_server = new server_flit("zculling_server");
        sink_module = new sink("sink_module", "-1");

        // Connect components
        initiator->socket.bind(raster_fifo->target);
        raster_fifo->full.bind(raster_full);
        raster_fifo->initiator.bind(raster_server->target);
        raster_server->initiator.bind(zculling_fifo->target);
        zculling_fifo->full.bind(zculling_full);
        zculling_fifo->initiator.bind(zculling_server->target);
        zculling_server->initiator.bind(sink_module->socket);

        // raster_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
    }

    ~Top() {
        delete initiator;

        delete raster_fifo;
        delete raster_server;
        delete zculling_fifo;
        delete zculling_server;
        delete sink_module;
    }
};

int sc_main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <trace_file> <mod_sizes_file> <fifo_sizes_file>" << std::endl;
        return 1;
    }
    trace_file_name = argv[1];

    // Get file name without extension and path
    std::string trace_file_name_str = trace_file_name;
    size_t last_slash = trace_file_name_str.find_last_of("/");
    if (last_slash != std::string::npos) {
        trace_file_name_str = trace_file_name_str.substr(last_slash + 1);
    }
    size_t last_dot = trace_file_name_str.find_last_of(".");
    if (last_dot != std::string::npos) {
        trace_file_name_str = trace_file_name_str.substr(0, last_dot);
    }

    sc_report_handler::set_verbosity_level(SC_LOW);
    rapidq::set_output_dir(("./outputs/3d_rendering/" + trace_file_name_str).c_str());
    sc_set_time_resolution(1, SC_NS);
    rapidq::set_global_seed(time(NULL));

    Top top("top", trace_file_name, argv[2], argv[3]);
    rapidq::initialize_graph("3d_rendering");

    rapidq::run_simulation();

    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
