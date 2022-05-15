#include "clocked_sink.h"

void clocked_sink::start_of_simulation() {
    // Get clock from clk in interface
    clk_in_interface = dynamic_cast<sc_clock *>(clk_in.get_interface());

    // Initialize distribution
    double p = throughput * clk_in_interface->period().to_seconds();
    if (p > 1) {
        SC_REPORT_ERROR("Model", "Throughput is too high for the bus width");
    }
    MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << " with clock period: "
        << clk_in_interface->period() << std::endl;

    distribution = new std::geometric_distribution<int>(p);
}

void clocked_sink::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
        << " delay = " << delay << std::endl;

    // PROBABLE BUG: What happens when multiple packets arrive out of order?
    // Can't use PEQ since using a blocking interface
    if (next_free_time > sc_time_stamp() + delay) {
        delay = next_free_time - sc_time_stamp();
        next_free_time += clk_in_interface->period() * ((*distribution)(generator) + 1);
    } else {
        next_free_time = sc_time_stamp() + delay + clk_in_interface->period() * ((*distribution)(generator) + 1);
    }

    faas_extension* ext;
    trans.get_extension(ext);
    if (ext) {
        char msg[256];
        sprintf(msg, "%e %s %d", (next_free_time -
            ext->birth_time).to_seconds(), this->name(),
            ext->transaction_id);
        // ext->latency_recorder->record_event(ext->birth_time, msg);
        ext->latency_recorder->record_event(next_free_time, msg);
    }

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

clocked_sink::clocked_sink(sc_module_name name, double throughput)
: faas_module(name)
, throughput("throughput", throughput, file_prefix)
, clk_in("clk_in")
, rst_in("rst_in")
, socket("socket") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing clocked sink module" << std::endl;
    module_map[(const char*)(name)] = std::make_pair(FAAS_SINK, this);

    generator.seed(module_map.size());

    socket.register_b_transport(this, &clocked_sink::packet_received);
    set_module_done(true);
}

clocked_sink::~clocked_sink() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing clocked sink module" << std::endl;
}
