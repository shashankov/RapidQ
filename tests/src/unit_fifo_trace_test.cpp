#include "faas.h"
#include "source_trace.h"
#include "fifo.h"
#include "fifo_flit.h"
#include "fork_overflow.h"
#include "sink.h"

#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

class subsec_trace_source : public source_trace {
public:
    unsigned long sent_count() const { return total_packets_sent; }
    unsigned long dropped_count() const { return total_packets_dropped; }

    subsec_trace_source(sc_core::sc_module_name name, std::string filename, bool is_open_system)
        : source_trace(name, filename, is_open_system, 2) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
                        std::unordered_map<std::string, double>& module_params) override {
        module_params["top.subsec_src"] = packet_data["interval"];
        module_params["top.subsec_sink"] = packet_data["service"];
    }
};

class overflow_unit_source : public source_trace {
public:
    overflow_unit_source(sc_core::sc_module_name name, std::string filename, bool is_open_system)
        : source_trace(name, filename, is_open_system, 2) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
                        std::unordered_map<std::string, double>& module_params) override {
        module_params["top.ov_src"] = packet_data["interval"];
        module_params["top.ov_fifo_1"] = packet_data["sz"];
        module_params["top.ov_fifo_2"] = packet_data["sz"];
        module_params["top.ov_sink_1"] = packet_data["service"];
        module_params["top.ov_sink_2"] = packet_data["service"];
    }
};

class flit_unit_source : public source_trace {
public:
    flit_unit_source(sc_core::sc_module_name name, std::string filename, bool is_open_system)
        : source_trace(name, filename, is_open_system, 2) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
                        std::unordered_map<std::string, double>& module_params) override {
        module_params["top.flit_src"] = packet_data["interval"];
        module_params["top.flit_fifo"] = packet_data["sz"];
        module_params["top.flit_sink"] = packet_data["service"];
    }
};

SC_MODULE(UnitFifoTraceTop) {
    subsec_trace_source *subsec_src;
    sink *subsec_sink;

    overflow_unit_source *ov_src;
    fork_overflow *ov_fork;
    fifo *ov_fifo_1, *ov_fifo_2;
    sink *ov_sink_1, *ov_sink_2;
    sc_signal<bool, SC_MANY_WRITERS> ov_full_1, ov_full_2;

    flit_unit_source *flit_src;
    fifo_flit *flit_fifo;
    sink *flit_sink;
    sc_signal<bool> flit_full;

    UnitFifoTraceTop(sc_module_name name, const std::string& out_dir)
        : sc_module(name), ov_full_1("ov_full_1"), ov_full_2("ov_full_2"), flit_full("flit_full") {
        // Pipeline 1: sub-second open-system trace with trailing blank lines
        subsec_src = new subsec_trace_source("subsec_src", out_dir + "/subsec.csv", true);
        subsec_sink = new sink("subsec_sink", "1");
        subsec_sink->replace_distribution("constant", "1");
        subsec_src->socket.bind(subsec_sink->socket);

        // Pipeline 2: fifo::full backpressure into fork_overflow
        ov_src = new overflow_unit_source("ov_src", out_dir + "/overflow.csv", false);
        ov_fork = new fork_overflow("ov_fork", 2);
        ov_fifo_1 = new fifo("ov_fifo_1", 4, 1); // almost_full_threshold = 3
        ov_fifo_2 = new fifo("ov_fifo_2", -1, 0);
        ov_sink_1 = new sink("ov_sink_1", "0.2"); // 5s per packet
        ov_sink_1->replace_distribution("constant", "0.2");
        ov_sink_2 = new sink("ov_sink_2", "1");
        ov_sink_2->replace_distribution("constant", "1");

        ov_fifo_1->full(ov_full_1);
        ov_fifo_2->full(ov_full_2);
        ov_src->socket.bind(ov_fork->target);
        ov_fork->initiators.bind(ov_fifo_1->target);
        ov_fifo_1->initiator.bind(ov_sink_1->socket);
        ov_fork->initiators.bind(ov_fifo_2->target);
        ov_fifo_2->initiator.bind(ov_sink_2->socket);
        ov_fork->blocked_sockets[0](ov_full_1);
        ov_fork->blocked_sockets[1](ov_full_2);

        // Pipeline 3: fifo_flit with capacity < almost_full_offset + add_stat + fractional intervals
        flit_src = new flit_unit_source("flit_src", out_dir + "/flit.csv", false);
        flit_fifo = new fifo_flit("flit_fifo", 2, 10); // tests underflow guard
        flit_fifo->add_stat<sc_time>("latency", recorder::stat_type::COUNT, recorder::modifier_type::GT, {sc_time(1, SC_SEC)});
        flit_sink = new sink("flit_sink", "1");
        flit_sink->replace_distribution("constant", "1");
        flit_fifo->full(flit_full);
        flit_src->socket.bind(flit_fifo->target);
        flit_fifo->initiator.bind(flit_sink->socket);
    }

    ~UnitFifoTraceTop() {
        delete subsec_src;
        delete subsec_sink;
        delete ov_src;
        delete ov_fork;
        delete ov_fifo_1;
        delete ov_fifo_2;
        delete ov_sink_1;
        delete ov_sink_2;
        delete flit_src;
        delete flit_fifo;
        delete flit_sink;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_NONE);
    const std::string out_dir = "./outputs/unit_fifo_trace_out";
    faas::set_output_dir(out_dir.c_str());
    sc_set_time_resolution(1, SC_MS);
    faas::set_global_seed(1);

    // Write deterministic test traces (including trailing blank lines for EOF check)
    {
        std::ofstream f(out_dir + "/subsec.csv");
        f << "interval,service\n0.25,1.0\n0.25,1.0\n0.25,1.0\n0.25,1.0\n\n";
    }
    {
        std::ofstream f(out_dir + "/overflow.csv");
        f << "interval,sz,service\n";
        for (int i = 0; i < 8; i++) {
            f << "0.1,2,5.0\n";
        }
    }
    {
        std::ofstream f(out_dir + "/flit.csv");
        f << "interval,sz,service\n0.25,2,0.5\n0.25,2,0.5\n0.25,2,0.5\n\n";
    }

    // Verify faas_mm_interface clears trace_extension and routing_extension on free()
    {
        struct mm_probe : public faas_module {
            static void check() {
                tlm::tlm_generic_payload* t = faas_module::mm.malloc();
                auto* te = new trace_extension();
                te->params[99] = 42.0;
                t->set_extension(te);
                auto* re = new routing_extension();
                re->routes[88] = 3;
                t->set_extension(re);
                t->release();

                tlm::tlm_generic_payload* t2 = faas_module::mm.malloc();
                trace_extension* te2 = nullptr;
                routing_extension* re2 = nullptr;
                t2->get_extension(te2);
                t2->get_extension(re2);
                assert(te2 == nullptr || te2->params.empty());
                assert(re2 == nullptr || re2->routes.empty());
                t2->release();
            }
        };
        mm_probe::check();
    }

    UnitFifoTraceTop top("top", out_dir);
    faas::run_simulation(sc_time(100, SC_SEC));

    // Assert sub-second trace: 4 rows total -> no 5th phantom EOF packet; fractional drops recorded
    assert(top.subsec_src->sent_count() + top.subsec_src->dropped_count() == 4);
    assert(top.subsec_src->dropped_count() >= 1);
    double drop_sum = recorder::get_recorder("top.subsec_src_drop_rate")->get_stat("sum");
    assert(drop_sum > 0.0);

    // Assert sink throughput & utilization are populated
    assert(recorder::get_recorder("top.subsec_sink_throughput")->get_stat("throughput") > 0.0);
    assert(recorder::get_recorder("top.subsec_sink_utilization")->get_stat("time average") > 0.0);

    // Assert fifo::full backpressure routed packets to ov_fifo_2
    double ov1_count = recorder::get_recorder("top.ov_fork_fork_counter_0")->get_stat("count");
    double ov2_count = recorder::get_recorder("top.ov_fork_fork_counter_1")->get_stat("count");
    assert(ov1_count + ov2_count == 8.0);
    assert(ov2_count > 0.0);

    // Assert fifo_flit completed all 3 packets cleanly
    assert(recorder::get_recorder("top.flit_fifo_latency")->get_stat("count") == 3.0);

    std::cout << "unit_fifo_trace_test PASSED" << std::endl;
    return 0;
}
