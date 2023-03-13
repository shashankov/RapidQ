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

class dummy_source: public faas_module {
    inline virtual void start_of_simulation() { set_module_done(true); }

public:
    SC_HAS_PROCESS(dummy_source);

    dummy_source(sc_core::sc_module_name name)
    : faas_module(name)
    , socket("socket", this) {

        module_map.emplace_back(type::FAAS_SOURCE, this);
    }

    faas_simple_initiator_socket<dummy_source> socket;
};
