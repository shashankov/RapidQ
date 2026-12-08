#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <list>
#include <random>

class dummy_source: public rapidq_module {
    inline virtual void start_of_simulation() { set_module_done(true); }

public:
    SC_HAS_PROCESS(dummy_source);

    dummy_source(sc_core::sc_module_name name)
    : rapidq_module(name)
    , socket("socket", this) {

        set_module_type(type::RAPIDQ_SOURCE);
    }

    rapidq_simple_initiator_socket<dummy_source> socket;
};
