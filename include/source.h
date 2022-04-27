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
#include <list>
#include <random>
#include <algorithm>

template <unsigned bus_width = 512>
class source: public faas_module {
private:
    friend class trace;

    property<double> throughput;
    property<unsigned long> max_count;
    property<unsigned int> avg_window;

    sc_clock *clk_in_interface;

    std::default_random_engine generator;
    std::geometric_distribution<int> *distribution;

    recorder throughput_recorder;
    recorder latency_recorder;
    std::list<sc_core::sc_time> delay_log;

    unsigned long total_packets_sent = 0;
    unsigned long total_packets_dropped = 0;

    void update_packets_sent(sc_time curr_time, sc_time delay) {
        total_packets_sent++;

        delay_log.push_back(delay);
        if (delay_log.size() >= avg_window) {
            delay_log.pop_front();

            std::stringstream ss;
            ss << (bus_width * (double) avg_window / 
                std::accumulate(delay_log.begin(), delay_log.end(), SC_ZERO_TIME).to_seconds());
            throughput_recorder.record_event(curr_time, ss.str());
        }
    }

    void create_distribution() {
        // Initialize distribution
        double p = throughput * clk_in_interface->period().to_seconds() / bus_width;
        if (p > 1) {
            SC_REPORT_ERROR("Model", "Throughput is too high for the bus width");
        }
        MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << " with clock period: "
            << clk_in_interface->period() << std::endl;

        if (distribution != nullptr) {
            delete distribution;
        }
        distribution = new std::geometric_distribution<int>(p);
    }

    virtual void start_of_simulation() {
        // Get clock from clk in interface
        clk_in_interface = dynamic_cast<sc_clock *>(clk_in.get_interface());

        // Initialize distribution
        create_distribution();
    }

    int set_property(std::string name, std::string value) {
        if (strcmp(name.c_str(), "throughput") == 0) {
            throughput.set(atof(value.c_str()));

            MODEL_REPORT(SC_HIGH) << "Setting throughput to " << throughput << std::endl;
            create_distribution();
        } else {
            SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
            return -1;
        }

        return 0;
    }

    void thread_process() {
        tlm::tlm_generic_payload* trans = new tlm::tlm_generic_payload;
        faas_extension* ext = new faas_extension;
        trans->set_extension(ext);

        ext->source_module = this->name();
        ext->latency_recorder = &latency_recorder;

        unsigned data = 0xDEADBEEF;

        sc_time delay = SC_ZERO_TIME;
        sc_time prev, next = SC_ZERO_TIME;

        int i = 0;
        while(total_packets_sent != max_count) {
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

            ext->birth_time = sc_time_stamp() + delay;
            ext->transaction_id++;
            
            MODEL_REPORT(SC_DEBUG) << "trans = { " << std::hex << i
                << " } , data = " << std::hex << data << " delay = " << delay << std::endl;

            socket->b_transport(*trans, delay);  // Blocking transport call

            // Initiator obliged to check response status and delay
            if (trans->is_response_error()) {
                SC_REPORT_ERROR("TLM-2", "Response error from b_transport");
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

            update_packets_sent(sc_time_stamp() + delay, next - prev);
            delay = next - sc_time_stamp();
        }
    }

public:
    SC_HAS_PROCESS(source);

    source(sc_core::sc_module_name name, double throughput = 100E9, 
        unsigned long max_count = -1, unsigned int avg_window = 10)
    : faas_module(name)
    , throughput("throughput", throughput, file_prefix)
    , max_count("max_count", max_count, file_prefix)
    , avg_window("avg_window", avg_window, file_prefix)
    , throughput_recorder(file_prefix, "inst_throughput", SC_MEDIUM)
    , latency_recorder(file_prefix, "latency", SC_MEDIUM)
    , clk_in("clk_in")
    , rst_in("rst_in")
    , socket("socket") {
        MODEL_REPORT(SC_MEDIUM) << "Constructing source module" << std::endl;
        module_map[(const char*)(name)] = std::make_pair(FAAS_SOURCE, this);

        SC_THREAD(thread_process);
        // sensitive << clk_in.pos();
    }

    // clock interface providing a reference clock that is used for timing annotations inside the model functionality
    sc_core::sc_in_clk clk_in;
    sc_core::sc_in<bool> rst_in;
    tlm_utils::simple_initiator_socket<source, bus_width> socket;
};
