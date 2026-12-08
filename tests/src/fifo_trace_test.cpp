#include "sink.h"
#include "fifo.h"
#include "source_trace.h"
#include <cassert>

class fifo_test_source: public source_trace {
public:
    fifo_test_source(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = packet_data["packet_size"];
        module_params["top.fifo"] = packet_data["packet_size"];
        module_params["top.target"] = 1;
    }
};


SC_MODULE(Top)
{
    source_trace *initiator;
    fifo   *fifo_inst;
    sink   *target;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool> full;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new fifo_test_source("initiator", "traces/fifo_trace_test.csv", false, 10);
        fifo_inst   = new fifo("fifo", 50);
        target      = new sink("target", "-1");

        fifo_inst->full(full);

        // Bind initiator socket to target socket
        initiator->socket.bind(fifo_inst->target);
        fifo_inst->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator;
        delete fifo_inst;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_DEBUG);
    faas::set_output_dir("./outputs/fifo_trace_out");
    sc_set_time_resolution(10, SC_US);
    faas::set_global_seed(time(NULL));

    Top top("top");

    faas::initialize_graph("fifo_test");

    faas::run_simulation(sc_time(1000000000, SC_SEC));
    faas::create_graph();

    assert(recorder::get_recorder("top.initiator_throughput")->get_stat("count") == 10.0);
    assert(recorder::get_recorder("top.fifo_flit_count")->get_stat("count") == 10.0);
    assert(recorder::get_recorder("top.target_throughput")->get_stat("count") == 10.0);

    // faas::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // faas::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // faas::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
