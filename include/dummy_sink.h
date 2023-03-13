#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "faas_sockets.h"

#include <iostream>
#include <list>
#include <random>

class dummy_sink: public faas_module {
    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
        SC_REPORT_ERROR("dummy_sink", "packet_received() should not be called");
    };

    inline virtual void start_of_simulation() { set_module_done(true); }
public:
    SC_HAS_PROCESS(dummy_sink);

    dummy_sink(sc_core::sc_module_name name)
    : faas_module(name)
    , socket("socket", this) {

        module_map.emplace_back(type::FAAS_SINK, this);
        socket.register_b_transport(this, &dummy_sink::packet_received);
    }

    faas_simple_target_socket<dummy_sink> socket;
};
