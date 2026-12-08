#include "fifo_flit.h"

void fifo_flit:: update_occupancy() {
    MODEL_REPORT(SC_DEBUG) << "@" << sc_time_stamp() << " Update occupancy: " << occupancy << " " << incoming_packet_size << " " << outgoing_packet_size << " " << last_updated_time << std::endl;

    uint64_t prev_occupancy = occupancy;
    uint64_t time_diff = 0;
    if (sc_time_stamp() > last_updated_time) {
        double dt = (sc_time_stamp() - last_updated_time).to_seconds();
        time_diff = static_cast<uint64_t>(std::floor(dt));
    }

    if (incoming_packet_size < time_diff) {
        occupancy += incoming_packet_size;
        incoming_packet_size = 0;
    } else {
        occupancy += time_diff;
        incoming_packet_size -= time_diff;
    }

    if (outgoing_packet_size < time_diff) {
        occupancy -= outgoing_packet_size;
        outgoing_packet_size = 0;
    } else {
        occupancy -= time_diff;
        outgoing_packet_size -= time_diff;
    }
    MODEL_REPORT(SC_DEBUG) << "@" << sc_time_stamp() << " Update occupancy: " << occupancy << " " << incoming_packet_size << " " << outgoing_packet_size << " " << last_updated_time << std::endl;

    occupancy_recorder.record_event(sc_time_stamp(),
        std::to_string(occupancy));
    occupancy_area += (sc_time_stamp() - prev_area_time).to_seconds() * prev_occupancy;
    prev_area_time = sc_time_stamp();
    max_occupancy_recorder.record_event<uint64_t>(sc_time_stamp(), occupancy);

    last_updated_time += sc_time::from_seconds(time_diff);
}

void fifo_flit::update_occupancy_thread() {
    while (true) {
        wait();
        update_occupancy();

        not_full.cancel();
        if (occupancy + incoming_packet_size < outgoing_packet_size) {
            SC_REPORT_ERROR("FIFO Flit", ("Occupancy + incoming packet size is less than outgoing packet size: " + std::to_string(occupancy + incoming_packet_size) + " " + std::to_string(outgoing_packet_size)).c_str());
        }
        if (occupancy + incoming_packet_size - outgoing_packet_size < almost_full_threshold) {
            if (occupancy < almost_full_threshold) {
                full.write(0);
            } else {
                update_occupancy_event.notify(sc_time::from_seconds(incoming_packet_size + (occupancy - almost_full_threshold) + 1));
            }
        } else {
            full.write(1);
        }

        if (occupancy < fifo_capacity) {
            not_full.notify(SC_ZERO_TIME);
        } else {
            update_occupancy_event.notify(sc_time::from_seconds(incoming_packet_size + (occupancy - fifo_capacity) + 1));
        }
    }
}

void fifo_flit::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "Receive trans delay = " << delay << " occupancy = " << occupancy << std::endl;

    if (fifo_capacity == 0) {
        initiator->b_transport(trans, delay);
        return;
    }

    // FIFO needs synchronization to reorder packets
    // Using blocking transactions a wait becomes necessary
    if (sc_time_stamp() + delay < next_free_time) {
        wait(next_free_time - sc_time_stamp());
    } else {
        wait(delay);
    }
    delay = SC_ZERO_TIME;

    set_module_done(false);

    uint64_t packet_size = 1;
    trace_extension *trace_ext;
    trans.get_extension(trace_ext);
    if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
        packet_size = std::lround(trace_ext->params[module_id]);
    } else {
        SC_REPORT_ERROR("Flit FIFO", "No packet size found in trace extension");
    }

    // If FIFO is full, wait until it is not full
    update_occupancy();
    while (occupancy >= fifo_capacity) {
        wait(not_full);
    }
    incoming_packet_size = packet_size;
    update_occupancy_event.notify();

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

    queue_mutex.lock();

    // Push transaction pointer into the FIFO (remember to delete it)
    pkt_fifo.push(trans_copy);
    pkt_time_fifo.push(sc_time_stamp());

    // If the FIFO was empty before the arrival of this packet
    if (pkt_fifo.size() == 1) {
        MODEL_REPORT(SC_DEBUG) << "FIFO not empty" << std::endl;
        // Notify that the FIFO is not empty anymore
        not_empty.notify(SC_ZERO_TIME);
    }

    next_free_time = sc_time_stamp() + sc_time::from_seconds(packet_size);
    queue_mutex.unlock();

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void fifo_flit::send_process() {
    while (true) {
        // Wait for FIFO to be not empty
        wait();

        // Send all packets still in the FIFO
        while(!pkt_fifo.empty()) {
            if (sc_time_stamp() < next_send_time) {
                wait(next_send_time - sc_time_stamp());
            }

            sc_time delay = SC_ZERO_TIME;

            tlm::tlm_generic_payload* curr_pkt = pkt_fifo.front();
            curr_pkt->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

            uint64_t packet_size = 1;
            trace_extension *trace_ext;
            curr_pkt->get_extension(trace_ext);
            if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
                packet_size = std::lround(trace_ext->params[module_id]);
            }

            MODEL_REPORT(SC_DEBUG) << "Start send trans delay = " << delay << " occupancy = "
                << occupancy << std::endl;

            initiator->b_transport(*curr_pkt, delay);  // Blocking transport call

            MODEL_REPORT(SC_DEBUG) << "End send trans delay = " << delay << " occupancy = "
                << occupancy << std::endl;

            // Synchronize for packet pop from FIFO necessary for
            // correct calculation of occupancy of FIFO
            wait(delay);

            update_occupancy();
            if (outgoing_packet_size > 0) {
                SC_REPORT_ERROR("FIFO Flit", ("Outgoing packet size is not zero: " + std::to_string(outgoing_packet_size)).c_str());
            }
            outgoing_packet_size = packet_size;
            next_send_time = sc_time_stamp() + sc_time::from_seconds(packet_size);
            update_occupancy_event.notify();

            if (!curr_pkt->has_mm()) {
                // Delete the transaction pointer
                delete[] curr_pkt->get_data_ptr();
                delete curr_pkt;
            } else {
                curr_pkt->release();
            }

            queue_mutex.lock();

            pkt_fifo.pop();
            latency_recorder.record_event(sc_time_stamp(), sc_time_stamp() - pkt_time_fifo.front());
            pkt_time_fifo.pop();

            // Notify that the FIFO is not full anymore
            // not_full.notify(SC_ZERO_TIME);

            queue_mutex.unlock();
        }

        set_module_done(true);
    }
}

void fifo_flit::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void fifo_flit::end_of_simulation() {
    update_occupancy();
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

fifo_flit::fifo_flit(sc_core::sc_module_name name, uint64_t fifo_capacity, uint64_t almost_full_offset)
: rapidq_module(name)
, fifo_capacity("fifo_capacity", std::max(fifo_capacity, almost_full_offset), file_prefix)
, occupancy_recorder(file_prefix, "occupancy", SC_HIGH)
, max_occupancy_recorder(file_prefix, "max_occupancy", SC_HIGH, recorder::data_type::UINT)
, latency_recorder(file_prefix, "latency", SC_HIGH, recorder::data_type::SC_TIME)
, almost_full_threshold(std::max(fifo_capacity, almost_full_offset) - almost_full_offset)
, full((std::string(name) + "_full").c_str())
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing fifo module" << std::endl;
    set_module_type(type::RAPIDQ_FIFO);

    target.register_b_transport(this, &fifo_flit::packet_received);

    SC_THREAD(update_occupancy_thread);
    sensitive << update_occupancy_event;

    SC_THREAD(send_process);
    sensitive << not_empty;

    full.initialize(0);

    max_occupancy_recorder.add_stats<uint64_t>({recorder::stat_type::MAX});
    latency_recorder.add_stats<sc_time>({recorder::stat_type::MAX, recorder::stat_type::SUM, recorder::stat_type::MEAN});

    update_occupancy();
}

fifo_flit::~fifo_flit() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing fifo_flit module" << std::endl;
}
