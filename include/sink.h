#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "tlm_utils/simple_initiator_socket.h"
#include "tlm_utils/simple_target_socket.h"

#include <iostream>
#include <random>
// using namespace std;

template <unsigned bus_width = 512>
class sink: public faas_module {
private:
    property<double> throughput;
    sc_clock *clk_in_interface;

    std::default_random_engine generator;
    std::geometric_distribution<int> *distribution;

    unsigned long total_packets_received = 0;

    virtual void start_of_simulation() {
        // Get clock from clk in interface
        clk_in_interface = dynamic_cast<sc_clock *>(clk_in.get_interface());

        // Initialize distribution
        double p = throughput * clk_in_interface->period().to_seconds() / bus_width;
        if (p > 1) {
            SC_REPORT_ERROR("Model", "Throughput is too high for the bus width");
        }
        MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << " with clock period: "
            << clk_in_interface->period() << std::endl;

        distribution = new std::geometric_distribution<int>(p);
    }

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
        MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
            << " delay = " << delay << std::endl;

        // PROBABLE BUG: What happens when multiple packets arrive out of order?
        // Can't use PEQ since using a blocking interface
        delay += clk_in_interface->period() * ((*distribution)(generator) + 1);

        faas_extension* ext;
        trans.get_extension(ext);
        if (ext) {
            char msg[256];
            sprintf(msg, "%e %s %d", (sc_time_stamp() + delay - 
                ext->birth_time).to_seconds(), this->name(), 
                ext->transaction_id);
            // ext->latency_recorder->record_event(ext->birth_time, msg);
            ext->latency_recorder->record_event(sc_time_stamp() + delay, msg);
        }

        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    }

public:
    SC_HAS_PROCESS(sink);

    sink(sc_module_name name, double throughput = 100E9)
    : faas_module(name)
    , throughput("throughput", throughput, file_prefix)
    , clk_in("clk_in")
    , rst_in("rst_in")
    , socket("socket") {
        MODEL_REPORT(SC_MEDIUM) << "Constructing sink module" << std::endl;
        module_map[(const char*)(name)] = std::make_pair(FAAS_SINK, this);

        socket.register_b_transport(this, &sink::packet_received);
    }

    // clock interface providing a reference clock that is used for timing annotations inside the model functionality
    sc_core::sc_in<bool> clk_in;
    sc_core::sc_in<bool> rst_in;
    tlm_utils::simple_target_socket<sink, bus_width> socket;
};
