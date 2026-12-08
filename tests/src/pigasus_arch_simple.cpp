#include "sink.h"
#include "fifo.h"
#include "merge.h"
#include "source.h"
#include "source_mm.h"
#include "server.h"
#include "fork_dd.h"

SC_MODULE(Top)
{
    source_mm   *ethernet;
    fifo        *reassembler_fast_fifo;
    fifo        *reassembler_slow_fifo;
    server      *reassembler_fast;
    server      *reassembler_slow;
    merge       *reassembler_merge;
    fork_dd     *reassembler_fork;

    fifo        *fpm_fifo;
    server      *fpm;
    fork_dd     *fpm_output_fork;
    sink        *fpm_sink;
    fifo        *nfpm_fifo;
    server      *nfpm;
    fork_dd     *nfpm_output_fork;
    sink        *nfpm_sink;

    fifo        *cpu_fifo;
    sink        *cpu_sink;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> reassembler_fast_full,
        reassembler_slow_full, fpm_full, fpm_sink_full, nfpm_full,
        nfpm_sink_full, cpu_full;

    SC_CTOR(Top)
    : reassembler_fast_full("reassembler_fast_full")
    , reassembler_slow_full("reassembler_slow_full")
    , fpm_full("fpm_full")
    , fpm_sink_full("fpm_sink_full")
    , nfpm_full("nfpm_full")
    , nfpm_sink_full("nfpm_sink_full")
    , cpu_full("cpu_full") {

        // Instantiate components
        ethernet                = new source_mm("ethernet", "10");
        reassembler_fast_fifo   = new fifo("reassembler_fast_fifo", -1);
        reassembler_slow_fifo   = new fifo("reassembler_slow_fifo", -1);
        reassembler_fast        = new server("reassembler_fast", "9");
        reassembler_slow        = new server("reassembler_slow", "4");
        reassembler_merge       = new merge("reassembler_merge");
        reassembler_fork        = new fork_dd("reassembler_fork", 2, {0.8, 0.2});
        fpm_fifo                = new fifo("fpm_fifo", -1);
        fpm                     = new server("fpm", "11");
        fpm_output_fork         = new fork_dd("fpm_output_fork", 2, {0.2, 0.8});
        fpm_sink                = new sink("fpm_sink", "-1");
        nfpm_fifo               = new fifo("nfpm_fifo", -1);
        nfpm                    = new server("nfpm", "3");
        nfpm_output_fork        = new fork_dd("nfpm_output_fork", 2, {0.2, 0.8});
        nfpm_sink               = new sink("nfpm_sink", "-1");
        cpu_fifo                = new fifo("cpu_fifo", -1);
        cpu_sink                = new sink("cpu_sink", "0.5");

        ethernet->socket.bind(reassembler_fork->target);
        reassembler_fast_fifo->full(reassembler_fast_full);
        reassembler_slow_fifo->full(reassembler_slow_full);
        reassembler_fork->blocked_sockets[0](reassembler_fast_full);
        reassembler_fork->blocked_sockets[1](reassembler_slow_full);
        reassembler_fork->initiators.bind(reassembler_fast_fifo->target);
        reassembler_fork->initiators.bind(reassembler_slow_fifo->target);
        reassembler_fast_fifo->initiator.bind(reassembler_fast->target);
        reassembler_slow_fifo->initiator.bind(reassembler_slow->target);
        reassembler_fast->initiator.bind(reassembler_merge->targets);
        reassembler_slow->initiator.bind(reassembler_merge->targets);
        // reassembler_merge->initiator.bind(fpm_sink->socket);
        reassembler_merge->initiator.bind(fpm_fifo->target);
        fpm_fifo->full(fpm_full);
        fpm_fifo->initiator.bind(fpm->target);
        fpm->initiator.bind(fpm_output_fork->target);
        fpm_output_fork->blocked_sockets[0](nfpm_full);
        fpm_output_fork->blocked_sockets[1](fpm_sink_full);
        fpm_output_fork->initiators.bind(nfpm_fifo->target);
        fpm_output_fork->initiators.bind(fpm_sink->socket);
        nfpm_fifo->full(nfpm_full);
        fpm_sink_full.write(false);
        nfpm_fifo->initiator.bind(nfpm->target);
        nfpm->initiator.bind(nfpm_output_fork->target);
        nfpm_output_fork->blocked_sockets[0](cpu_full);
        nfpm_output_fork->blocked_sockets[1](nfpm_sink_full);
        nfpm_output_fork->initiators.bind(cpu_fifo->target);
        nfpm_output_fork->initiators.bind(nfpm_sink->socket);
        cpu_fifo->full(cpu_full);
        nfpm_sink_full.write(false);
        cpu_fifo->initiator.bind(cpu_sink->socket);
    }

    ~Top() {
        delete ethernet;
        delete reassembler_fast_fifo;
        delete reassembler_slow_fifo;
        delete reassembler_fast;
        delete reassembler_slow;
        delete reassembler_merge;
        delete reassembler_fork;
        delete fpm_fifo;
        delete fpm;
        delete fpm_output_fork;
        delete fpm_sink;
        delete nfpm_fifo;
        delete nfpm;
        delete nfpm_output_fork;
        delete nfpm_sink;
        delete cpu_fifo;
        delete cpu_sink;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    rapidq::set_output_dir("./outputs/pigasus_simple_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");

    rapidq::initialize_graph("pigasus_simple");
    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(100000, SC_SEC));
    }
    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
