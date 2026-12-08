#include "sink.h"
#include "fifo.h"
#include "noc_utils/crossbar.h"
#include "merge.h"
#include "source_mm.h"
#include "fusion_server.h"
#include "replicate.h"
#include "server.h"
#include "noc_utils/mesh_2d.h"
#include "route_modifier.h"
#include "route_modifier.h"
#include "dummy_source.h"
#include "dummy_sink.h"

#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>

unsigned noc_locations[25] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};

SC_MODULE(Top)
{
    source_mm       *static_source;
    route_modifier  *static_source_route;
    fifo            *static_server0_fifo;
    server          *static_server0;
    route_modifier  *static_server0_route;
    fifo            *static_server1_fifo;
    server          *static_server1;
    route_modifier  *static_server1_route;
    fifo            *static_server2_fifo;
    server          *static_server2;
    route_modifier  *static_server2_route;
    fifo            *static_sink_fifo;
    sink            *static_sink;

    source_mm       *dispatcher_0;
    source_mm       *dispatcher_1;
    source_mm       *dispatcher_2;
    source_mm       *dispatcher_3;

    route_modifier  *dispatcher_0_route;
    route_modifier  *dispatcher_1_route;
    route_modifier  *dispatcher_2_route;
    route_modifier  *dispatcher_3_route;

    mesh_2d         *noc;

    crossbar        *server_mvm01_crossbar;
    crossbar        *server_mvm02_crossbar;
    crossbar        *server_mvm03_crossbar;

    fifo            *server_mvm00_fifo;
    fifo            *server_mvm01_fifo_0;
    fifo            *server_mvm01_fifo_1;
    fifo            *server_mvm02_fifo_0;
    fifo            *server_mvm02_fifo_1;
    fifo            *server_mvm03_fifo_0;
    fifo            *server_mvm03_fifo_1;

    server          *server_mvm00;
    fusion_server   *server_mvm01;
    fusion_server   *server_mvm02;
    fusion_server   *server_mvm03;

    route_modifier  *server_mvm00_route;
    route_modifier  *server_mvm01_route;
    route_modifier  *server_mvm02_route;

    replicate       *server_mvm03_replicate;
    route_modifier  *server_mvm03_route_0;
    route_modifier  *server_mvm03_route_1;
    route_modifier  *server_mvm03_route_2;
    merge           *server_mvm03_merge;

    crossbar        *server_mvm11_crossbar;
    crossbar        *server_mvm12_crossbar;

             fifo            *server_mvm10_fifo;
    fifo            *server_mvm11_fifo_0;
    fifo            *server_mvm11_fifo_1;
    fifo            *server_mvm12_fifo_0;
    fifo            *server_mvm12_fifo_1;

    server          *server_mvm10;
    fusion_server   *server_mvm11;
    fusion_server   *server_mvm12;

    route_modifier  *server_mvm10_route;
    route_modifier  *server_mvm11_route;

    replicate       *server_mvm12_replicate;
    route_modifier  *server_mvm12_route_0;
    route_modifier  *server_mvm12_route_1;
    merge           *server_mvm12_merge;

    crossbar        *server_mvm21_crossbar;

    fifo            *server_mvm20_fifo;
    fifo            *server_mvm21_fifo_0;
    fifo            *server_mvm21_fifo_1;

    server          *server_mvm20;
    fusion_server   *server_mvm21;

    route_modifier  *server_mvm20_route;

    replicate       *server_mvm21_replicate;
    route_modifier  *server_mvm21_route_0;
    route_modifier  *server_mvm21_route_1;
    merge           *server_mvm21_merge;

    crossbar        *server_mvm31_crossbar;

    fifo            *server_mvm30_fifo;
    fifo            *server_mvm31_fifo_0;
    fifo            *server_mvm31_fifo_1;

    server          *server_mvm30;
    fusion_server   *server_mvm31;

    route_modifier  *server_mvm30_route;
    route_modifier  *server_mvm31_route;

    sink            *collector;

    sc_vector<dummy_source> dummy_sources;
    sc_vector<dummy_sink> dummy_sinks;

    sc_core::sc_signal<bool> rst;
    sc_vector<sc_core::sc_signal<bool, SC_MANY_WRITERS>> fifo_full;
    sc_vector<sc_core::sc_signal<bool, SC_MANY_WRITERS>> noc_full;

    SC_CTOR(Top)
    : dummy_sources("dummy_sources", 1 + 5)
    , dummy_sinks("dummy_sinks", 4 + 5)
    , fifo_full("fifo_full", 18 + 4)
    , noc_full("noc_full", 25) {

        // Instantiate components
        static_source = new source_mm("static_source", "2");
        static_source_route = new route_modifier("static_source_route", {{"top.noc", noc_locations[17]}});
        static_server0_fifo = new fifo("static_server0_fifo");
        static_server0 = new server("static_server0", "4");
        static_server0_route = new route_modifier("static_server0_route", {{"top.noc", noc_locations[18]}});
        static_server1_fifo = new fifo("static_server1_fifo");
        static_server1 = new server("static_server1", "4");
        static_server1_route = new route_modifier("static_server1_route", {{"top.noc", noc_locations[19]}});
        static_server2_fifo = new fifo("static_server2_fifo");
        static_server2 = new server("static_server2", "4");
        static_server2_route = new route_modifier("static_server2_route", {{"top.noc", noc_locations[20]}});
        static_sink_fifo = new fifo("static_sink_fifo");
        static_sink = new sink("static_sink", "-1");

        dispatcher_0 = new source_mm("dispatcher_0", "2");
        dispatcher_1 = new source_mm("dispatcher_1", "2");
        dispatcher_2 = new source_mm("dispatcher_2", "2");
        dispatcher_3 = new source_mm("dispatcher_3", "2");

        dispatcher_0_route = new route_modifier("dispatcher_0_route", {{"top.noc", noc_locations[4]}});
        dispatcher_1_route = new route_modifier("dispatcher_1_route", {{"top.noc", noc_locations[5]}, {"top.server_mvm01_crossbar", 0}});
        dispatcher_2_route = new route_modifier("dispatcher_2_route", {{"top.noc", noc_locations[6]}, {"top.server_mvm02_crossbar", 0}});
        dispatcher_3_route = new route_modifier("dispatcher_3_route", {{"top.noc", noc_locations[7]}, {"top.server_mvm03_crossbar", 0}});

        noc = new mesh_2d("noc", 5, 5, -1, 8);

        server_mvm01_crossbar = new crossbar("server_mvm01_crossbar");
        server_mvm02_crossbar = new crossbar("server_mvm02_crossbar");
        server_mvm03_crossbar = new crossbar("server_mvm03_crossbar");

        server_mvm00_fifo = new fifo("server_mvm00_fifo");
        server_mvm01_fifo_0 = new fifo("server_mvm01_fifo_0");
        server_mvm01_fifo_1 = new fifo("server_mvm01_fifo_1");
        server_mvm02_fifo_0 = new fifo("server_mvm02_fifo_0");
        server_mvm02_fifo_1 = new fifo("server_mvm02_fifo_1");
        server_mvm03_fifo_0 = new fifo("server_mvm03_fifo_0");
        server_mvm03_fifo_1 = new fifo("server_mvm03_fifo_1");

        server_mvm00 = new server("server_mvm00", "4");
        server_mvm01 = new fusion_server("server_mvm01", "4");
        server_mvm02 = new fusion_server("server_mvm02", "4");
        server_mvm03 = new fusion_server("server_mvm03", "4");

        server_mvm00_route = new route_modifier("server_mvm00_route", {{"top.noc", noc_locations[5]}, {"top.server_mvm01_crossbar", 1}});
        server_mvm01_route = new route_modifier("server_mvm01_route", {{"top.noc", noc_locations[6]}, {"top.server_mvm02_crossbar", 1}});
        server_mvm02_route = new route_modifier("server_mvm02_route", {{"top.noc", noc_locations[7]}, {"top.server_mvm03_crossbar", 1}});

        server_mvm03_replicate = new replicate("server_mvm03_replicate", 3);
        server_mvm03_route_0 = new route_modifier("server_mvm03_route_0", {{"top.noc", noc_locations[8]}});
        server_mvm03_route_1 = new route_modifier("server_mvm03_route_1", {{"top.noc", noc_locations[9]}, {"top.server_mvm11_crossbar", 0}});
        server_mvm03_route_2 = new route_modifier("server_mvm03_route_2", {{"top.noc", noc_locations[10]}, {"top.server_mvm12_crossbar", 0}});
        server_mvm03_merge = new merge("server_mvm03_merge");

        server_mvm11_crossbar = new crossbar("server_mvm11_crossbar");
        server_mvm12_crossbar = new crossbar("server_mvm12_crossbar");

        server_mvm10_fifo = new fifo("server_mvm10_fifo");
        server_mvm11_fifo_0 = new fifo("server_mvm11_fifo_0");
        server_mvm11_fifo_1 = new fifo("server_mvm11_fifo_1");
        server_mvm12_fifo_0 = new fifo("server_mvm12_fifo_0");
        server_mvm12_fifo_1 = new fifo("server_mvm12_fifo_1");

        server_mvm10 = new server("server_mvm10", "4");
        server_mvm11 = new fusion_server("server_mvm11", "4");
        server_mvm12 = new fusion_server("server_mvm12", "4");

        server_mvm10_route = new route_modifier("server_mvm10_route", {{"top.noc", noc_locations[9]}, {"top.server_mvm11_crossbar", 1}});
        server_mvm11_route = new route_modifier("server_mvm11_route", {{"top.noc", noc_locations[10]}, {"top.server_mvm12_crossbar", 1}});

        server_mvm12_replicate = new replicate("server_mvm12_replicate", 2);
        server_mvm12_route_0 = new route_modifier("server_mvm12_route_0", {{"top.noc", noc_locations[11]}});
        server_mvm12_route_1 = new route_modifier("server_mvm12_route_1", {{"top.noc", noc_locations[12]}, {"top.server_mvm21_crossbar", 0}});
        server_mvm12_merge = new merge("server_mvm12_merge");

        server_mvm21_crossbar = new crossbar("server_mvm21_crossbar");

        server_mvm20_fifo = new fifo("server_mvm20_fifo");
        server_mvm21_fifo_0 = new fifo("server_mvm21_fifo_0");
        server_mvm21_fifo_1 = new fifo("server_mvm21_fifo_1");

        server_mvm20 = new server("server_mvm20", "4");
        server_mvm21 = new fusion_server("server_mvm21", "4");

        server_mvm20_route = new route_modifier("server_mvm20_route", {{"top.noc", noc_locations[12]}, {"top.server_mvm21_crossbar", 1}});

        server_mvm21_replicate = new replicate("server_mvm21_replicate", 2);
        server_mvm21_route_0 = new route_modifier("server_mvm21_route_0", {{"top.noc", noc_locations[13]}});
        server_mvm21_route_1 = new route_modifier("server_mvm21_route_1", {{"top.noc", noc_locations[14]}, {"top.server_mvm31_crossbar", 0}});
        server_mvm21_merge = new merge("server_mvm21_merge");

        server_mvm31_crossbar = new crossbar("server_mvm31_crossbar");

        server_mvm30_fifo = new fifo("server_mvm30_fifo");
        server_mvm31_fifo_0 = new fifo("server_mvm31_fifo_0");
        server_mvm31_fifo_1 = new fifo("server_mvm31_fifo_1");

        server_mvm30 = new server("server_mvm30", "4");
        server_mvm31 = new fusion_server("server_mvm31", "4");

        server_mvm30_route = new route_modifier("server_mvm30_route", {{"top.noc", noc_locations[14]}, {"top.server_mvm31_crossbar", 1}});
        server_mvm31_route = new route_modifier("server_mvm31_route", {{"top.noc", noc_locations[15]}});

        collector = new sink("collector", "-1");

        // Bind initiator socket to target socket
        static_source->socket.bind(static_source_route->target);
        static_server0->initiator.bind(static_server0_route->target);
        static_server1->initiator.bind(static_server1_route->target);
        static_server2->initiator.bind(static_server2_route->target);

        static_source_route->initiator.bind(noc->targets[noc_locations[16]]);
        static_server0_route->initiator.bind(noc->targets[noc_locations[17]]);
        static_server1_route->initiator.bind(noc->targets[noc_locations[18]]);
        static_server2_route->initiator.bind(noc->targets[noc_locations[19]]);

        noc->initiators[noc_locations[17]].bind(static_server0_fifo->target);
        noc->initiators[noc_locations[18]].bind(static_server1_fifo->target);
        noc->initiators[noc_locations[19]].bind(static_server2_fifo->target);
        noc->initiators[noc_locations[20]].bind(static_sink_fifo->target);

        static_server0_fifo->initiator.bind(static_server0->target);
        static_server1_fifo->initiator.bind(static_server1->target);
        static_server2_fifo->initiator.bind(static_server2->target);
        static_sink_fifo->initiator.bind(static_sink->socket);

        dispatcher_0->socket.bind(dispatcher_0_route->target);
        dispatcher_1->socket.bind(dispatcher_1_route->target);
        dispatcher_2->socket.bind(dispatcher_2_route->target);
        dispatcher_3->socket.bind(dispatcher_3_route->target);

        dispatcher_0_route->initiator.bind(noc->targets[noc_locations[0]]);
        dispatcher_1_route->initiator.bind(noc->targets[noc_locations[1]]);
        dispatcher_2_route->initiator.bind(noc->targets[noc_locations[2]]);
        dispatcher_3_route->initiator.bind(noc->targets[noc_locations[3]]);

        noc->initiators[noc_locations[4]].bind(server_mvm00_fifo->target);
        noc->initiators[noc_locations[5]].bind(server_mvm01_crossbar->targets);
        noc->initiators[noc_locations[6]].bind(server_mvm02_crossbar->targets);
        noc->initiators[noc_locations[7]].bind(server_mvm03_crossbar->targets);

        server_mvm01_crossbar->initiators.bind(server_mvm01_fifo_0->target);
        server_mvm01_crossbar->initiators.bind(server_mvm01_fifo_1->target);
        server_mvm02_crossbar->initiators.bind(server_mvm02_fifo_0->target);
        server_mvm02_crossbar->initiators.bind(server_mvm02_fifo_1->target);
        server_mvm03_crossbar->initiators.bind(server_mvm03_fifo_0->target);
        server_mvm03_crossbar->initiators.bind(server_mvm03_fifo_1->target);

        server_mvm00_fifo->initiator.bind(server_mvm00->target);
        server_mvm01_fifo_0->initiator.bind(server_mvm01->targets);
        server_mvm01_fifo_1->initiator.bind(server_mvm01->targets);
        server_mvm02_fifo_0->initiator.bind(server_mvm02->targets);
        server_mvm02_fifo_1->initiator.bind(server_mvm02->targets);
        server_mvm03_fifo_0->initiator.bind(server_mvm03->targets);
        server_mvm03_fifo_1->initiator.bind(server_mvm03->targets);

        server_mvm00->initiator.bind(server_mvm00_route->target);
        server_mvm01->initiator.bind(server_mvm01_route->target);
        server_mvm02->initiator.bind(server_mvm02_route->target);
        server_mvm03->initiator.bind(server_mvm03_replicate->target);
        server_mvm03_replicate->initiators.bind(server_mvm03_route_0->target);
        server_mvm03_replicate->initiators.bind(server_mvm03_route_1->target);
        server_mvm03_replicate->initiators.bind(server_mvm03_route_2->target);
        server_mvm03_route_0->initiator.bind(server_mvm03_merge->targets);
        server_mvm03_route_1->initiator.bind(server_mvm03_merge->targets);
        server_mvm03_route_2->initiator.bind(server_mvm03_merge->targets);

        server_mvm00_route->initiator.bind(noc->targets[noc_locations[4]]);
        server_mvm01_route->initiator.bind(noc->targets[noc_locations[5]]);
        server_mvm02_route->initiator.bind(noc->targets[noc_locations[6]]);
        server_mvm03_merge->initiator.bind(noc->targets[noc_locations[7]]);

        noc->initiators[noc_locations[8]].bind(server_mvm10_fifo->target);
        noc->initiators[noc_locations[9]].bind(server_mvm11_crossbar->targets);
        noc->initiators[noc_locations[10]].bind(server_mvm12_crossbar->targets);

        server_mvm11_crossbar->initiators.bind(server_mvm11_fifo_0->target);
        server_mvm11_crossbar->initiators.bind(server_mvm11_fifo_1->target);
        server_mvm12_crossbar->initiators.bind(server_mvm12_fifo_0->target);
        server_mvm12_crossbar->initiators.bind(server_mvm12_fifo_1->target);

        server_mvm10_fifo->initiator.bind(server_mvm10->target);
        server_mvm11_fifo_0->initiator.bind(server_mvm11->targets);
        server_mvm11_fifo_1->initiator.bind(server_mvm11->targets);
        server_mvm12_fifo_0->initiator.bind(server_mvm12->targets);
        server_mvm12_fifo_1->initiator.bind(server_mvm12->targets);

        server_mvm10->initiator.bind(server_mvm10_route->target);
        server_mvm11->initiator.bind(server_mvm11_route->target);
        server_mvm12->initiator.bind(server_mvm12_replicate->target);
        server_mvm12_replicate->initiators.bind(server_mvm12_route_0->target);
        server_mvm12_replicate->initiators.bind(server_mvm12_route_1->target);
        server_mvm12_route_0->initiator.bind(server_mvm12_merge->targets);
        server_mvm12_route_1->initiator.bind(server_mvm12_merge->targets);

        server_mvm10_route->initiator.bind(noc->targets[noc_locations[8]]);
        server_mvm11_route->initiator.bind(noc->targets[noc_locations[9]]);
        server_mvm12_merge->initiator.bind(noc->targets[noc_locations[10]]);

        noc->initiators[noc_locations[11]].bind(server_mvm20_fifo->target);
        noc->initiators[noc_locations[12]].bind(server_mvm21_crossbar->targets);

        server_mvm21_crossbar->initiators.bind(server_mvm21_fifo_0->target);
        server_mvm21_crossbar->initiators.bind(server_mvm21_fifo_1->target);

        server_mvm20_fifo->initiator.bind(server_mvm20->target);
        server_mvm21_fifo_0->initiator.bind(server_mvm21->targets);
        server_mvm21_fifo_1->initiator.bind(server_mvm21->targets);

        server_mvm20->initiator.bind(server_mvm20_route->target);
        server_mvm21->initiator.bind(server_mvm21_replicate->target);
        server_mvm21_replicate->initiators.bind(server_mvm21_route_0->target);
        server_mvm21_replicate->initiators.bind(server_mvm21_route_1->target);
        server_mvm21_route_0->initiator.bind(server_mvm21_merge->targets);
        server_mvm21_route_1->initiator.bind(server_mvm21_merge->targets);

        server_mvm20_route->initiator.bind(noc->targets[noc_locations[11]]);
        server_mvm21_merge->initiator.bind(noc->targets[noc_locations[12]]);

        noc->initiators[noc_locations[13]].bind(server_mvm30_fifo->target);
        noc->initiators[noc_locations[14]].bind(server_mvm31_crossbar->targets);

        server_mvm31_crossbar->initiators.bind(server_mvm31_fifo_0->target);
        server_mvm31_crossbar->initiators.bind(server_mvm31_fifo_1->target);

        server_mvm30_fifo->initiator.bind(server_mvm30->target);
        server_mvm31_fifo_0->initiator.bind(server_mvm31->targets);
        server_mvm31_fifo_1->initiator.bind(server_mvm31->targets);

        server_mvm30->initiator.bind(server_mvm30_route->target);
        server_mvm31->initiator.bind(server_mvm31_route->target);

        server_mvm30_route->initiator.bind(noc->targets[noc_locations[13]]);
        server_mvm31_route->initiator.bind(noc->targets[noc_locations[14]]);

        noc->initiators[noc_locations[15]].bind(collector->socket);

        dummy_sources[0].socket.bind(noc->targets[noc_locations[15]]);
        noc->initiators[noc_locations[0]].bind(dummy_sinks[0].socket);
        noc->initiators[noc_locations[1]].bind(dummy_sinks[1].socket);
        noc->initiators[noc_locations[2]].bind(dummy_sinks[2].socket);
        noc->initiators[noc_locations[3]].bind(dummy_sinks[3].socket);

        dummy_sources[1].socket.bind(noc->targets[noc_locations[20]]);
        dummy_sources[2].socket.bind(noc->targets[noc_locations[21]]);
        dummy_sources[3].socket.bind(noc->targets[noc_locations[22]]);
        dummy_sources[4].socket.bind(noc->targets[noc_locations[23]]);
        dummy_sources[5].socket.bind(noc->targets[noc_locations[24]]);
        noc->initiators[noc_locations[16]].bind(dummy_sinks[4].socket);
        noc->initiators[noc_locations[21]].bind(dummy_sinks[5].socket);
        noc->initiators[noc_locations[22]].bind(dummy_sinks[6].socket);
        noc->initiators[noc_locations[23]].bind(dummy_sinks[7].socket);
        noc->initiators[noc_locations[24]].bind(dummy_sinks[8].socket);

        // Connect full signals of the NoC and FIFO
        for (int i = 0; i < 25; i++) {
            noc->buffer_full[i].bind(noc_full[i]);
        }
        server_mvm00_fifo->full.bind  (fifo_full[0]);
        server_mvm01_fifo_0->full.bind(fifo_full[1]);
        server_mvm01_fifo_1->full.bind(fifo_full[2]);
        server_mvm02_fifo_0->full.bind(fifo_full[3]);
        server_mvm02_fifo_1->full.bind(fifo_full[4]);
        server_mvm03_fifo_0->full.bind(fifo_full[5]);
        server_mvm03_fifo_1->full.bind(fifo_full[6]);
        server_mvm10_fifo->full.bind  (fifo_full[7]);
        server_mvm11_fifo_0->full.bind(fifo_full[8]);
        server_mvm11_fifo_1->full.bind(fifo_full[9]);
        server_mvm12_fifo_0->full.bind(fifo_full[10]);
        server_mvm12_fifo_1->full.bind(fifo_full[11]);
        server_mvm20_fifo->full.bind  (fifo_full[12]);
        server_mvm21_fifo_0->full.bind(fifo_full[13]);
        server_mvm21_fifo_1->full.bind(fifo_full[14]);
        server_mvm30_fifo->full.bind  (fifo_full[15]);
        server_mvm31_fifo_0->full.bind(fifo_full[16]);
        server_mvm31_fifo_1->full.bind(fifo_full[17]);
        static_server0_fifo->full.bind(fifo_full[18]);
        static_server1_fifo->full.bind(fifo_full[19]);
        static_server2_fifo->full.bind(fifo_full[20]);
        static_sink_fifo->full.bind   (fifo_full[21]);

        // Connect full signals to the replicate modules
        server_mvm03_replicate->blocked_sockets[0].bind(noc_full[noc_locations[7]]);
        server_mvm03_replicate->blocked_sockets[1].bind(noc_full[noc_locations[7]]);
        server_mvm03_replicate->blocked_sockets[2].bind(noc_full[noc_locations[7]]);
        server_mvm12_replicate->blocked_sockets[0].bind(noc_full[noc_locations[10]]);
        server_mvm12_replicate->blocked_sockets[1].bind(noc_full[noc_locations[10]]);
        server_mvm21_replicate->blocked_sockets[0].bind(noc_full[noc_locations[12]]);
        server_mvm21_replicate->blocked_sockets[1].bind(noc_full[noc_locations[12]]);
    }

    ~Top() {
        delete server_mvm00;
        delete server_mvm01;
        delete server_mvm02;
        delete server_mvm03;
        delete server_mvm10;
        delete server_mvm11;
        delete server_mvm12;
        delete server_mvm20;
        delete server_mvm21;
        delete server_mvm30;
        delete server_mvm31;

        delete server_mvm00_route;
        delete server_mvm01_route;
        delete server_mvm02_route;
        delete server_mvm03_route_0;
        delete server_mvm03_route_1;
        delete server_mvm03_route_2;
        delete server_mvm10_route;
        delete server_mvm11_route;
        delete server_mvm12_route_0;
        delete server_mvm12_route_1;
        delete server_mvm20_route;
        delete server_mvm21_route_0;
        delete server_mvm21_route_1;
        delete server_mvm30_route;
        delete server_mvm31_route;

        delete server_mvm00_fifo;
        delete server_mvm01_fifo_0;
        delete server_mvm01_fifo_1;
        delete server_mvm02_fifo_0;
        delete server_mvm02_fifo_1;
        delete server_mvm03_fifo_0;
        delete server_mvm03_fifo_1;
        delete server_mvm10_fifo;
        delete server_mvm11_fifo_0;
        delete server_mvm11_fifo_1;
        delete server_mvm12_fifo_0;
        delete server_mvm12_fifo_1;
        delete server_mvm20_fifo;
        delete server_mvm21_fifo_0;
        delete server_mvm21_fifo_1;
        delete server_mvm30_fifo;
        delete server_mvm31_fifo_0;
        delete server_mvm31_fifo_1;

        delete server_mvm01_crossbar;
        delete server_mvm02_crossbar;
        delete server_mvm03_crossbar;
        delete server_mvm11_crossbar;
        delete server_mvm12_crossbar;
        delete server_mvm21_crossbar;
        delete server_mvm31_crossbar;

        delete server_mvm03_replicate;
        delete server_mvm12_replicate;
        delete server_mvm21_replicate;

        delete server_mvm03_merge;
        delete server_mvm12_merge;
        delete server_mvm21_merge;

        delete collector;

        delete noc;
    }
};

void read_noc_placement(char *filename) {
    std::ifstream place_file(filename);

    if (!place_file.is_open()) {
        std::cout << "Error: could not open file " << filename << std::endl;
        exit(1);
    }

    std::cout << "Reading placement from " << filename << std::endl;
    std::unordered_map<std::string, int> noc_map;
    noc_map["input_dispatcher0"] = 0;
    noc_map["input_dispatcher1"] = 1;
    noc_map["input_dispatcher2"] = 2;
    noc_map["input_dispatcher3"] = 3;
    noc_map["layer0_mvm0"] = 4;
    noc_map["layer0_mvm1"] = 5;
    noc_map["layer0_mvm2"] = 6;
    noc_map["layer0_mvm3"] = 7;
    noc_map["layer1_mvm0"] = 8;
    noc_map["layer1_mvm1"] = 9;
    noc_map["layer1_mvm2"] = 10;
    noc_map["layer2_mvm0"] = 11;
    noc_map["layer2_mvm1"] = 12;
    noc_map["layer3_mvm0"] = 13;
    noc_map["layer3_mvm1"] = 14;
    noc_map["output_collector"] = 15;
    noc_map["static_source"] = 16;
    noc_map["static_server0"] = 17;
    noc_map["static_server1"] = 18;
    noc_map["static_server2"] = 19;
    noc_map["static_sink"] = 20;
    noc_map["dummy0"] = 21;
    noc_map["dummy1"] = 22;
    noc_map["dummy2"] = 23;
    noc_map["dummy3"] = 24;

    std::string line;
    while (getline(place_file, line)) {
        std::istringstream iss(line);
        std::string module_name;
        int dummy, place;
        iss >> module_name >> dummy >> place;

        int noc_id = noc_map[module_name];
        noc_locations[noc_id] = place;
    }

    // Print out new placement
    std::cout << "New placement:" << std::endl;
    for (auto &it : noc_map) {
        std::cout << it.first << " " << noc_locations[it.second] << std::endl;
    }
}

int sc_main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <output_subdir> [sim_seconds] [placement_file]" << std::endl;
        return 1;
    }
    sc_report_handler::set_verbosity_level(SC_NONE);
    rapidq::set_output_dir(("./outputs/" + std::string(argv[1])).c_str());
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));
    rapidq::initialize_graph("mvm_test", 2);

    if (argc == 4) {
        read_noc_placement(argv[3]);
    }

    Top top("top");
    trace t("mvm_trace", "traces/mvm_multitenant.trc");

    if (argc >= 3) {
        rapidq::run_simulation(sc_time(atof(argv[2]), SC_SEC), 10, 1);
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }
    rapidq::create_graph();

    return 0;
}
