#include "sink.h"
#include "fifo_flit.h"
#include "source_trace.h"
#include "server.h"
#include "socket_monitor.h"
#include "fork_overflow.h"
#include <cassert>

class overflow_test_source: public source_trace {
public:
    overflow_test_source(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = packet_data["source"];
        module_params["top.fifo_1"] = packet_data["fifo_1"];
        module_params["top.fifo_2"] = packet_data["fifo_2"];
        module_params["top.server_1"] = packet_data["server_1"];
        module_params["top.server_2"] = packet_data["server_2"];
    }
};

SC_MODULE(Top)
{
    overflow_test_source    *initiator;
    fork_overflow           *overflow;
    fifo_flit               *fifo_1;
    sink                    *processor_1;
    fifo_flit               *fifo_2;
    sink                    *processor_2;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> full_1, full_2;

    SC_CTOR(Top) : full_1("full_1"), full_2("full_2") {

        // Instantiate components
        initiator   = new overflow_test_source("initiator", "traces/overflow_flit_test.csv", false, 10);
        overflow    = new fork_overflow("overflow", 2);
        fifo_1      = new fifo_flit("fifo_1", -1, 0);
        processor_1 = new sink("server_1", "4");
        fifo_2      = new fifo_flit("fifo_2", -1);
        processor_2 = new sink("server_2", "4");

        fifo_1->full(full_1);
        fifo_2->full(full_2);

        // Bind initiator socket to target socket
        initiator->socket.bind(overflow->target);
        overflow->initiators.bind(fifo_1->target);
        fifo_1->initiator.bind(processor_1->socket);
        overflow->initiators.bind(fifo_2->target);
        fifo_2->initiator.bind(processor_2->socket);

        // Bind fork to the blocked signals
        overflow->blocked_sockets[0](full_1);
        overflow->blocked_sockets[1](full_2);
    }

    ~Top() {
        delete initiator;
        delete overflow;
        delete fifo_1;
        delete processor_1;
        delete fifo_2;
        delete processor_2;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_DEBUG);
    rapidq::set_output_dir("./outputs/overflow_flit_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("overflow_flit_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }

    double f0 = recorder::get_recorder("top.overflow_fork_counter_0")->get_stat("count");
    double f1 = recorder::get_recorder("top.overflow_fork_counter_1")->get_stat("count");
    assert(f0 + f1 == 15.0);
    assert(recorder::get_recorder("top.fifo_1_latency")->get_stat("count") == f0);
    assert(recorder::get_recorder("top.fifo_2_latency")->get_stat("count") == f1);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
