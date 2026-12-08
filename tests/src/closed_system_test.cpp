#include "fifo.h"
#include "closed_sys_source.h"
#include "server.h"
#include "socket_monitor.h"
#include <cassert>

SC_MODULE(Top)
{
    closed_sys_source   *initiator;
    fifo        *fifo_1;
    server      *processor_1;
    fifo        *fifo_2;
    server      *processor_2;

    sc_core::sc_signal<bool> full_1, full_2;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new closed_sys_source("initiator", 1, -1, 100);
        fifo_1      = new fifo("fifo_1");
        processor_1 = new server("server_1", "2");
        fifo_2      = new fifo("fifo_2");
        processor_2 = new server("server_2", "4");

        fifo_1->full(full_1);
        fifo_2->full(full_2);

        // Bind initiator socket to target socket
        initiator->initiator.bind(fifo_1->target);
        fifo_1->initiator.bind(processor_1->target);
        processor_1->initiator.bind(fifo_2->target);
        fifo_2->initiator.bind(processor_2->target);
        processor_2->initiator.bind(initiator->target);
    }

    ~Top() {
        delete initiator;
        delete fifo_1;
        delete processor_1;
        delete fifo_2;
        delete processor_2;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    rapidq::set_output_dir("./outputs/closed_system_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("closed_system_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }
    rapidq::create_graph();

    assert(recorder::get_recorder("top.initiator_send_throughput")->get_stat("count") > 0.0);
    assert(recorder::get_recorder("top.initiator_recv_throughput")->get_stat("count") > 0.0);
    assert(recorder::get_recorder("top.server_1_utilization")->get_stat("time average") > 0.0);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
