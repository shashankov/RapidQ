#include "rapidq.h"
#include "source_mm.h"
#include "server_flit.h"
#include "pipelined_server.h"
#include "parallel_server.h"
#include "fusion_server.h"
#include "replicate.h"
#include "fork_rr.h"
#include "route_modifier.h"
#include "route_modifier_rr.h"
#include "noc_utils/router.h"
#include "fifo.h"
#include "sink.h"
#include "trace.h"

#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>

SC_MODULE(UnitRoutingServerTop) {
    // A: server_flit (+ final cooldown test)
    source_mm *src_a, *src_cd;
    server_flit *srv_flit, *srv_cd;
    sink *dst_a, *dst_cd;

    // B: pipelined_server
    source_mm *src_b;
    pipelined_server *srv_pipe;
    sink *dst_b;

    // C: parallel_server
    source_mm *src_c;
    parallel_server *srv_par;
    sink *dst_c;

    // D: replicate + fusion_server
    source_mm *src_d;
    replicate *rep_d;
    fifo *fifo_d0, *fifo_d1;
    fusion_server *fuse_d;
    sink *dst_d;
    sc_signal<bool> full_d0, full_d1;

    // E: fork_rr
    source_mm *src_e;
    fork_rr *fork_e;
    sink *dst_e0, *dst_e1;
    sc_signal<bool> full_e0, full_e1;

    // F: route_modifier_rr + router + trace repeat/end
    source_mm *src_f0, *src_f1;
    route_modifier_rr *rm_f0;
    route_modifier *rm_f1;
    router *rtr_f;
    sink *dst_f0, *dst_f1;
    sc_signal<bool> rtr_buf0, rtr_buf1;

    SC_CTOR(UnitRoutingServerTop)
        : full_d0("full_d0"), full_d1("full_d1")
        , full_e0("full_e0"), full_e1("full_e1")
        , rtr_buf0("rtr_buf0"), rtr_buf1("rtr_buf1") {
        // A
        src_a = new source_mm("src_a", "2", 6);
        src_a->replace_distribution("constant", "2");
        srv_flit = new server_flit("srv_flit", "4");
        srv_flit->replace_distribution("constant", "4");
        dst_a = new sink("dst_a", "-1");
        src_a->socket.bind(srv_flit->target);
        srv_flit->initiator.bind(dst_a->socket);

        src_cd = new source_mm("src_cd", "1", 1);
        srv_cd = new server_flit("srv_cd", "0.2"); // 5s cooldown on single packet
        srv_cd->replace_distribution("constant", "0.2");
        dst_cd = new sink("dst_cd", "-1");
        src_cd->socket.bind(srv_cd->target);
        srv_cd->initiator.bind(dst_cd->socket);

        // B
        src_b = new source_mm("src_b", "2", 6);
        src_b->replace_distribution("constant", "2");
        srv_pipe = new pipelined_server("srv_pipe", 1, "4");
        srv_pipe->replace_distribution("constant", "4");
        dst_b = new sink("dst_b", "-1");
        src_b->socket.bind(srv_pipe->target);
        srv_pipe->initiator.bind(dst_b->socket);

        // C
        src_c = new source_mm("src_c", "2", 6);
        src_c->replace_distribution("constant", "2");
        srv_par = new parallel_server("srv_par", "1", 2);
        srv_par->replace_distribution("constant", "1");
        dst_c = new sink("dst_c", "-1");
        src_c->socket.bind(srv_par->target);
        srv_par->initiator.bind(dst_c->socket);

        // D
        src_d = new source_mm("src_d", "2", 4);
        src_d->replace_distribution("constant", "2");
        rep_d = new replicate("rep_d", 2);
        fifo_d0 = new fifo("fifo_d0");
        fifo_d1 = new fifo("fifo_d1");
        fuse_d = new fusion_server("fuse_d", "4", {1, 1});
        fuse_d->replace_distribution("constant", "4");
        dst_d = new sink("dst_d", "-1");

        fifo_d0->full(full_d0);
        fifo_d1->full(full_d1);
        src_d->socket.bind(rep_d->target);
        rep_d->initiators.bind(fifo_d0->target);
        rep_d->initiators.bind(fifo_d1->target);
        rep_d->blocked_sockets[0](full_d0);
        rep_d->blocked_sockets[1](full_d1);
        fifo_d0->initiator.bind(fuse_d->targets);
        fifo_d1->initiator.bind(fuse_d->targets);
        fuse_d->initiator.bind(dst_d->socket);

        // E
        src_e = new source_mm("src_e", "2", 6);
        src_e->replace_distribution("constant", "2");
        fork_e = new fork_rr("fork_e", 2);
        dst_e0 = new sink("dst_e0", "-1");
        dst_e1 = new sink("dst_e1", "-1");
        full_e0 = false;
        full_e1 = false;
        src_e->socket.bind(fork_e->target);
        fork_e->initiators.bind(dst_e0->socket);
        fork_e->initiators.bind(dst_e1->socket);
        fork_e->blocked_sockets[0](full_e0);
        fork_e->blocked_sockets[1](full_e1);

        // F
        src_f0 = new source_mm("src_f0", "2", 6);
        src_f0->replace_distribution("constant", "2");
        src_f1 = new source_mm("src_f1", "2", 2);
        src_f1->replace_distribution("constant", "2");
        rm_f0 = new route_modifier_rr("rm_f0", "top.rtr_f", {0, 1}, 1);
        rm_f1 = new route_modifier("rm_f1", {{"top.rtr_f", 1}});
        rtr_f = new router("rtr_f", -1, {0, 1}, 2, 2, -1, 1000.0);
        dst_f0 = new sink("dst_f0", "-1");
        dst_f1 = new sink("dst_f1", "-1");

        rtr_f->buffer_full[0](rtr_buf0);
        rtr_f->buffer_full[1](rtr_buf1);
        src_f0->socket.bind(rm_f0->target);
        src_f1->socket.bind(rm_f1->target);
        rm_f0->initiator.bind(rtr_f->targets[0]);
        rm_f1->initiator.bind(rtr_f->targets[1]);
        rtr_f->initiators[0].bind(dst_f0->socket);
        rtr_f->initiators[1].bind(dst_f1->socket);
    }

    ~UnitRoutingServerTop() {
        delete src_a; delete srv_flit; delete dst_a;
        delete src_cd; delete srv_cd; delete dst_cd;
        delete src_b; delete srv_pipe; delete dst_b;
        delete src_c; delete srv_par; delete dst_c;
        delete src_d; delete rep_d; delete fifo_d0; delete fifo_d1; delete fuse_d; delete dst_d;
        delete src_e; delete fork_e; delete dst_e0; delete dst_e1;
        delete src_f0; delete src_f1; delete rm_f0; delete rm_f1; delete rtr_f; delete dst_f0; delete dst_f1;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_NONE);
    const std::string out_dir = "./outputs/unit_routing_server_out";
    rapidq::set_output_dir(out_dir.c_str());
    sc_set_time_resolution(1, SC_MS);
    rapidq::set_global_seed(7);

    const std::string trc_path = out_dir + "/unit.trc";
    {
        std::ofstream tf(trc_path);
        tf << "setmod top.rtr_f.delay_element_0\n";
        tf << "setprop throughput\n";
        tf << "wmode det\n";
        tf << "repeat 1\n";
        tf << "0.5s 10\n";
        tf << "end\n";
    }

    UnitRoutingServerTop top("top");
    trace t("unit_trc", trc_path.c_str());
    rapidq::initialize_graph("unit_routing_server");
    rapidq::run_simulation(sc_time(20, SC_SEC));
    rapidq::create_graph();

    // A: server_flit throughput, non-zero utilization, and final cooldown completion
    assert(recorder::get_recorder("top.srv_flit_throughput")->get_stat("count") == 6.0);
    assert(recorder::get_recorder("top.srv_flit_utilization")->get_stat("time average") > 0.0);
    assert(recorder::get_recorder("top.srv_cd_throughput")->get_stat("count") == 1.0);
    assert(sc_time_stamp() >= sc_time(5, SC_SEC));
    assert(recorder::get_recorder("top.srv_cd_utilization")->get_stat("time average") > 0.99);

    // B: pipelined_server utilization, throughput, count
    assert(recorder::get_recorder("top.srv_pipe_throughput")->get_stat("count") == 6.0);
    assert(recorder::get_recorder("top.srv_pipe_utilization")->get_stat("time average") > 0.0);

    // C: parallel_server all 6 packets received at sink
    assert(recorder::get_recorder("top.dst_c_total latency")->get_stat("count") == 6.0);

    // D: replicate + fusion_server fused all 4 pairs
    assert(recorder::get_recorder("top.fuse_d_throughput")->get_stat("count") == 4.0);
    assert(recorder::get_recorder("top.dst_d_total latency")->get_stat("count") == 4.0);

    // E: fork_rr splits 6 packets evenly 3 and 3
    assert(recorder::get_recorder("top.fork_e_fork_counter_0")->get_stat("count") == 3.0);
    assert(recorder::get_recorder("top.fork_e_fork_counter_1")->get_stat("count") == 3.0);

    // F: router + route_modifier_rr + route_modifier + trace
    // src_f0 sends 6 packets round-robin (3 -> port 0, 3 -> port 1); src_f1 sends 2 packets (-> port 1)
    assert(recorder::get_recorder("top.dst_f0_total latency")->get_stat("count") == 3.0);
    assert(recorder::get_recorder("top.dst_f1_total latency")->get_stat("count") == 5.0);

    std::cout << "unit_routing_server_test PASSED" << std::endl;
    return 0;
}
