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
#include <vector>
#include <random>
using namespace std;

template <unsigned bus_width = 512>
class source: public faas_module {
private:
    friend class trace;

    property<double> throughput;
    sc_clock *clk_in_interface;

    default_random_engine generator;
    geometric_distribution<int> *distribution;

    unsigned long total_packets_sent = 0;
    unsigned long total_packets_dropped = 0;

    void create_distribution() {
        // Initialize distribution
        double p = throughput * clk_in_interface->period().to_seconds() / bus_width;
        if (p > 1) {
            SC_REPORT_ERROR("Model", "Throughput is too high for the bus width");
        }
        MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << " with clock period: "
            << clk_in_interface->period() << endl;

        if (distribution != nullptr) {
            delete distribution;
        }
        distribution = new geometric_distribution<int>(p);
    }

    virtual void start_of_simulation() {
        // Get clock from clk in interface
        clk_in_interface = dynamic_cast<sc_clock *>(clk_in.get_interface());

        // Initialize distribution
        create_distribution();
    }

    int set_property(string name, string value) {
        switch(name) {
            case("throughput"):
                throughput.set(atof(value.c_str()));

                MODEL_REPORT(SC_MEDIUM) << "Setting throughput to " << throughput << endl;
                create_distribution();
                break;
            default:
                SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
                return -1;
        }

        return 0;
    }

    void thread_process() {
        tlm::tlm_generic_payload* trans = new tlm::tlm_generic_payload;
        unsigned data = 0xDEADBEEF;

        sc_time delay = SC_ZERO_TIME;
        sc_time prev, next = SC_ZERO_TIME;

        int i = 0;
        while(true) {
            prev = sc_time_stamp() + delay;

            // Initialize 8 out of the 10 attributes, byte_enable_length and extensions being unused
            trans->set_command(tlm::TLM_WRITE_COMMAND);
            trans->set_address(0);
            trans->set_data_ptr(reinterpret_cast<unsigned char*>(&data));
            trans->set_data_length(4);
            trans->set_streaming_width(4); // = data_length to indicate no streaming
            trans->set_byte_enable_ptr(0); // 0 indicates unused
            trans->set_dmi_allowed(false); // Mandatory initial value
            trans->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE); // Mandatory initial value

            MODEL_REPORT(SC_DEBUG) << "trans = { " << hex << i
                << " } , data = " << hex << data << " delay = " << delay << endl;

            socket->b_transport(*trans, delay);  // Blocking transport call

            // Initiator obliged to check response status and delay
            if (trans->is_response_error()) {
                SC_REPORT_ERROR("TLM-2", "Response error from b_transport");
            }
            else {
                total_packets_sent++;
            }

            // Calculate time to next transaction
            next = prev + clk_in_interface->period() * ((*distribution)(generator) + 1);
            while (next < sc_time_stamp() + delay) {
                char msg[100];
                sprintf(msg, "Packet Dropped by %s at %s", name(), sc_time_stamp().to_string().c_str());
                SC_REPORT_WARNING("TLM-2", msg);
                total_packets_dropped++;

                next += clk_in_interface->period() * ((*distribution)(generator) + 1);
            }
            delay = next - sc_time_stamp();
        }
    }

public:
    SC_HAS_PROCESS(source);

    source(sc_core::sc_module_name name, double throughput = 100E9)
    : faas_module(name)
    , throughput("throughput", throughput)
    , clk_in("clk_in")
    , rst_in("rst_in")
    , socket("socket") {
        MODEL_REPORT(SC_MEDIUM) << "Constructing source module" << endl;
        module_map[(const char*)(name)] = std::make_pair(FAAS_SOURCE, this);

        SC_THREAD(thread_process);
        // sensitive << clk_in.pos();
    }

    // clock interface providing a reference clock that is used for timing annotations inside the model functionality
    sc_core::sc_in_clk clk_in;
    sc_core::sc_in<bool> rst_in;
    tlm_utils::simple_initiator_socket<source, bus_width> socket;
};
