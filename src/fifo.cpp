#include "fifo.h"

void fifo::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "Receive trans delay = " << delay << " occupancy = " << occupancy << std::endl;

    if (fifo_capacity == 0) {
        initiator->b_transport(trans, delay);
        return;
    }

    // FIFO needs synchronization to reorder packets
    // Using blocking transactions a wait becomes necessary
    wait(delay);
    delay = SC_ZERO_TIME;
    set_module_done(false);

    unsigned packet_size = 1;
    trace_extension *trace_ext;
    trans.get_extension(trace_ext);
    if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
        packet_size = std::round(trace_ext->params[module_id]);
    }

    // If FIFO is full, wait until it is not full
    while (occupancy + packet_size > fifo_capacity) {
        if (occupancy == 0) {
            SC_REPORT_WARNING("FIFO capacity too small",
                              ("Packet size larger than FIFO capacity: " +
                                std::to_string(packet_size) + " > " +
                                std::to_string(fifo_capacity) + ". Forcing packet through...").c_str());
            break;
        }
        wait(not_full);
    }

    // Copy the transaction to the FIFO
    tlm::tlm_generic_payload* trans_copy;
    if (trans.has_mm()) {
        trans_copy = &trans;
        trans_copy->acquire();
    } else {
        trans_copy = new tlm::tlm_generic_payload;
        unsigned char* data_copy = new unsigned char[trans.get_data_length()];
        trans_copy->set_data_ptr(data_copy);
        trans_copy->deep_copy_from(trans);
    }

    uint64_t fifo_size = occupancy;
    queue_mutex.lock();

    // Push transaction pointer into the FIFO (remember to delete it)
    pkt_fifo.push(trans_copy);
    pkt_time_fifo.push(sc_time_stamp());
    occupancy += packet_size;

    // If the FIFO was empty before the arrival of this packet
    if (pkt_fifo.size() == 1) {
        // Notify that the FIFO is not empty anymore
        not_empty.notify();
    }
    if (occupancy >= almost_full_threshold) {
        // Notify that the FIFO is full
        full_update_event.notify();
    }

    queue_mutex.unlock();

    occupancy_recorder.record_event(sc_time_stamp(),
        std::to_string(fifo_size));
    occupancy_area += (sc_time_stamp() - prev_event_time).to_seconds() * fifo_size;
    max_occupancy_recorder.record_event<uint64_t>(sc_time_stamp(), fifo_size + packet_size);
    prev_event_time = sc_time_stamp();

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void fifo::send_process() {
    while (true) {
        // Wait for FIFO to be not empty
        wait();

        // Send all packets still in the FIFO
        while(!pkt_fifo.empty()) {
            sc_time delay = SC_ZERO_TIME;

            tlm::tlm_generic_payload* curr_pkt = pkt_fifo.front();
            curr_pkt->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
            initiator->b_transport(*curr_pkt, delay);  // Blocking transport call

            MODEL_REPORT(SC_DEBUG) << "Send trans delay = " << delay << " occupancy = "
                << occupancy << std::endl;

            // Synchronize for packet pop from FIFO necessary for
            // correct calculation of occupancy of FIFO
            wait(delay);

            unsigned packet_size = 1;
            trace_extension *trace_ext;
            curr_pkt->get_extension(trace_ext);
            if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
                packet_size = std::round(trace_ext->params[module_id]);
            }

            if (!curr_pkt->has_mm()) {
                // Delete the transaction pointer
                delete[] curr_pkt->get_data_ptr();
                delete curr_pkt;
            } else {
                curr_pkt->release();
            }

            uint64_t fifo_size = occupancy - packet_size;
            queue_mutex.lock();

            latency_count_recorder.record_event<uint64_t, sc_time>(sc_time_stamp(), (uint64_t)packet_size, sc_time_stamp() - pkt_time_fifo.front());
            pkt_fifo.pop();
            pkt_time_fifo.pop();
            occupancy -= packet_size;

            // Notify that the FIFO is not full anymore
            not_full.notify(SC_ZERO_TIME);
            if (occupancy < almost_full_threshold) {
                // Notify that the FIFO is not full anymore
                full_update_event.notify();
            }

            queue_mutex.unlock();

            // occupancy_recorder.record_event(sc_time_stamp(),
                // std::to_string(fifo_size - 1));

            occupancy_area += (sc_time_stamp() - prev_event_time).to_seconds() * fifo_size;
            prev_event_time = sc_time_stamp();
        }

        set_module_done(true);
    }
}

void fifo::update_full_method() {
    full.write(occupancy >= almost_full_threshold);
}

void fifo::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void fifo::end_of_simulation() {
    occupancy_area += (sc_time_stamp() - prev_event_time).to_seconds() * occupancy;
    recorder::print_average_stats(name(), {
        {"occupancy", std::to_string(occupancy_area/sc_time_stamp().to_seconds())},
    });

    while(!pkt_fifo.empty()) {
        tlm::tlm_generic_payload* curr_pkt = pkt_fifo.front();
        if (!curr_pkt->has_mm()) {
            // Delete the transaction pointer
            delete[] curr_pkt->get_data_ptr();
            delete curr_pkt;
        } else {
            curr_pkt->release();
        }
        pkt_fifo.pop();
    }
}

fifo::fifo(sc_core::sc_module_name name, uint64_t fifo_capacity, uint64_t almost_full_offset)
: rapidq_module(name)
, fifo_capacity("fifo_capacity", fifo_capacity, file_prefix)
, occupancy_recorder(file_prefix, "occupancy", SC_HIGH)
, max_occupancy_recorder(file_prefix, "max_occupancy", SC_HIGH, recorder::data_type::UINT)
, latency_count_recorder(file_prefix, "flit_count", SC_HIGH, recorder::data_type::UINT)
, almost_full_threshold((fifo_capacity > almost_full_offset) ? (fifo_capacity - almost_full_offset) : 0)
, full((std::string(name) + "_full").c_str())
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing fifo module" << std::endl;
    set_module_type(type::RAPIDQ_FIFO);

    target.register_b_transport(this, &fifo::packet_received);

    SC_THREAD(send_process);
    sensitive << not_empty;

    SC_METHOD(update_full_method);
    sensitive << full_update_event;
    dont_initialize();

    full.initialize(0);

    max_occupancy_recorder.add_stats<uint64_t>({recorder::stat_type::MAX});
    latency_count_recorder.add_stats<uint64_t>({recorder::stat_type::SUM, recorder::stat_type::MEAN, recorder::stat_type::MAX});
}

fifo::~fifo() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing fifo module" << std::endl;
}
