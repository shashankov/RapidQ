#include "source_trace.h"
#include "fifo_flit.h"
#include "server_flit.h"
#include "replicate.h"
#include "fusion_server.h"
#include "fork_dd.h"
#include "fork_overflow.h"
#include "merge.h"
#include "sink.h"

class pigasus_source: public source_trace {
    std::vector<double> mod_sizes;
public:
    pigasus_source(sc_core::sc_module_name name, std::string filename, std::string mod_sizes_filename,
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
        module_params["top.initiator"] = packet_data["packet_size"] * 64 / 256.0;

        module_params["top.flit_fifo"] = packet_data["packet_work"] * 64 / 256.0;
        module_params["top.flit_server"] = packet_data["packet_work"] * 64 / 128.0 / mod_sizes[0];
        std::cout << "Flit server work: " << module_params["top.flit_server"] << " Flit FIFO size: " << module_params["top.flit_fifo"] << std::endl;
    }
};

std::string trace_file_name;

SC_MODULE(Top)
{
    pigasus_source   *initiator;

    fifo_flit        *flit_fifo;
    server_flit      *flit_server;
    sink             *sink_module;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_flit_full;

    Top(::sc_core::sc_module_name name, std::string trace_filename, std::string mod_sizes_filename, std::string fifo_sizes_filename) : ::sc_core::sc_module(name) {
        // Read FIFO sizes from file
        std::vector<uint64_t> fifo_sizes;
        std::ifstream fifo_sizes_file(fifo_sizes_filename);
        if (!fifo_sizes_file.is_open()) {
            std::cout << "Could not open FIFO sizes file " << fifo_sizes_filename << std::endl;
            std::cout << "Using default FIFO sizes" << std::endl;

            fifo_sizes = std::vector<uint64_t>(1, -1);
        } else {
            uint64_t fifo_size;
            while (fifo_sizes_file >> fifo_size) {
                fifo_sizes.push_back(fifo_size);
            }
            if (fifo_sizes.empty()) {
                std::cerr << "Error: Empty fifo_sizes file " << fifo_sizes_filename << std::endl;
                exit(1);
            }
        }

        initiator   = new pigasus_source("initiator", trace_file_name, mod_sizes_filename, true);

        flit_fifo = new fifo_flit("flit_fifo", fifo_sizes[0], 0);
        flit_server = new server_flit("flit_server");
        sink_module = new sink("sink_module", "-1");

        // Connect components
        initiator->socket.bind(flit_fifo->target);
        flit_fifo->full.bind(fpm_flit_full);
        flit_fifo->initiator.bind(flit_server->target);
        flit_server->initiator.bind(sink_module->socket);
    }

    ~Top() {
        delete initiator;

        delete flit_fifo;
        delete flit_server;
        delete sink_module;
    }
};

int sc_main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <trace_file> <mod_sizes_file> [fifo_sizes_file]" << std::endl;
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
    rapidq::set_output_dir(("./outputs/paper_example/" + trace_file_name_str).c_str());
    sc_set_time_resolution(10, SC_MS);
    rapidq::set_global_seed(time(NULL));

    Top top("top", trace_file_name, argv[2], (argc > 3 ? argv[3] : ""));
    rapidq::initialize_graph("example");

    rapidq::run_simulation();

    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
