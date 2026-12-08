#include "sink.h"
#include "fifo.h"
#include "source_trace.h"
#include "server.h"
#include "socket_monitor.h"

class server_test_source: public source_trace {
public:
    server_test_source(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = 1;
        module_params["top.server_1"] = packet_data["packet_size"];
        module_params["top.server_2"] = packet_data["packet_size"] * 2;
    }
};

SC_MODULE(Top)
{
    server_test_source   *initiator;
    fifo        *fifo_1;
    server      *processor_1;
    fifo        *fifo_2;
    server      *processor_2;
    sink        *target;

    sc_core::sc_signal<bool> full_1, full_2;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new server_test_source("initiator", "traces/server_trace_test.csv", false, 10);
        fifo_1      = new fifo("fifo_1");
        processor_1 = new server("server_1", "4");
        fifo_2      = new fifo("fifo_2");
        processor_2 = new server("server_2", "4");
        target      = new sink("target", "-1");

        fifo_1->full(full_1);
        fifo_2->full(full_2);

        // Bind initiator socket to target socket
        initiator->socket.bind(fifo_1->target);
        fifo_1->initiator.bind(processor_1->target);
        processor_1->initiator.bind(fifo_2->target);
        fifo_2->initiator.bind(processor_2->target);
        processor_2->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator;
        delete fifo_1;
        delete processor_1;
        delete fifo_2;
        delete processor_2;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_DEBUG);
    rapidq::set_output_dir("./outputs/server_trace_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("server_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
