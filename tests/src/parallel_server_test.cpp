#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "parallel_server.h"
#include "socket_monitor.h"

SC_MODULE(Top)
{
    source_mm           *initiator;
    fifo                *fifo_1;
    parallel_server     *processor_1;
    fifo                *fifo_2;
    parallel_server     *processor_2;
    sink                *target;

    sc_core::sc_signal<bool> full_1, full_2;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new source_mm("initiator", 6, -1, 100000);
        fifo_1      = new fifo("fifo_1");
        processor_1 = new parallel_server("server_1", 2, 2);
        fifo_2      = new fifo("fifo_2");
        processor_2 = new parallel_server("server_2", 2, 2);
        target      = new sink("target", -1);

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
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    recorder::set_output_dir("./outputs/parallel_server_out");

    Top top("top");
    // trace t("src_trace", "src.tr");

    if (argc == 2) {
        sc_start(sc_time(atof(argv[1]), SC_SEC));
    } else {
        sc_start(sc_time(10000, SC_SEC));
    }
    sc_stop();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
