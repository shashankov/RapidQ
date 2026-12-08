#include "source_trace.h"
#include "fifo.h"
#include "server_flit.h"
#include "replicate.h"
#include "fusion_server.h"
#include "fork_dd.h"
#include "fork_overflow.h"
#include "merge.h"
#include "sink.h"

class pigasus_source: public source_trace {
public:
    pigasus_source(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = packet_data["packet_size"] * 64 / 256.0;

        module_params["top.fpm_flit_fifo"] = packet_data["packet_size"] * 64 / 256;
        module_params["top.fpm_flit_server"] = packet_data["packet_size"] * 64 / 256;

        module_params["top.fpm_len_rule_server"] = 0;
        for (int i = 0; i < 8; i++) {
            module_params["top.fpm_len_rule_server"] = (module_params["top.fpm_len_rule_server"] < packet_data["sm_widerules_" + std::to_string(i)]) ? packet_data["sm_widerules_" + std::to_string(i)] : module_params["top.fpm_len_rule_server"];
        }
        module_params["top.fpm_len_rule_server"] = floor(module_params["top.fpm_len_rule_server"] / 32);
    }
};

std::string trace_file_name;

SC_MODULE(Top)
{
    pigasus_source   *initiator;

    fifo             *fpm_flit_fifo;
    server_flit      *fpm_flit_server;
    sink             *fpm_len_rule_server;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_flit_full, fpm_len_full[8], pg_rule_full, nfpm_flit_full, nfpm_rule_full, cpu_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_fork_blocked[2], pg_fork_blocked[2], nfpm_fork_blocked[2], cpu_fork_blocked[2];

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new pigasus_source("initiator", trace_file_name, false);

        fpm_flit_fifo = new fifo("fpm_flit_fifo", -1, ceil(184.0*64/256));
        fpm_flit_server = new server_flit("fpm_flit_server");
        fpm_len_rule_server = new sink("fpm_len_rule_server");

        // Connect components
        initiator->socket.bind(fpm_flit_fifo->target);
        fpm_flit_fifo->full.bind(fpm_flit_full);
        fpm_flit_fifo->initiator.bind(fpm_flit_server->target);
        fpm_flit_server->initiator.bind(fpm_len_rule_server->socket);
    }

    ~Top() {
        delete initiator;

        delete fpm_flit_fifo;
        delete fpm_flit_server;
        delete fpm_len_rule_server;
    }
};

int sc_main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <trace_file>" << std::endl;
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
    rapidq::set_output_dir(("./outputs/test_fifo/" + trace_file_name_str).c_str());
    sc_set_time_resolution(10, SC_MS);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("pigasus");

    rapidq::run_simulation();

    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
