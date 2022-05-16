#pragma once

#include "systemc"
#include "tlm.h"

#include "property.h"
#include "recorder.h"
#include "trace.h"

#include <iostream>
#include <unordered_map>
#include <vector>

class faas_extension: public tlm::tlm_extension<faas_extension> {
public:
    unsigned source_id;
    sc_core::sc_time birth_time;
    recorder *latency_recorder;
    unsigned int transaction_id;

    faas_extension() : transaction_id(0) {}
    faas_extension(unsigned int id) : transaction_id(id) {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class faas_module: public sc_core::sc_module {
private:
    friend class trace;

protected:
    enum type {
        FAAS_SOURCE,
        FAAS_SINK,
        FAAS_SERVER,
        FAAS_FIFO,
        FAAS_MONITOR,
        FAAS_FORK_OVERFLOW,
        FAAS_FORK_RR,
        FAAS_FORK_DD
    };

    static std::unordered_map<std::string, unsigned> module_name_map;
    static std::vector<std::pair<type, faas_module*>> module_map;
    static std::vector<bool> module_done_vec;
    static unsigned module_count;

    unsigned module_id;
    std::string file_prefix;

    virtual int set_property(std::string name, std::string value);
    void set_module_done(bool done);

public:
    faas_module(sc_core::sc_module_name name, std::string file_prefix = "");
    virtual ~faas_module() {};
};
