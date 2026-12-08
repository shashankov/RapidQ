#pragma once

#ifndef SC_INCLUDE_DYNAMIC_PROCESSES
#define SC_INCLUDE_DYNAMIC_PROCESSES
#endif

#include "systemc"
#include "tlm.h"

#include "property.h"
#include "recorder.h"
#include "trace.h"
#include "rapidq.h"
#include "rapidq_distribution.h"

#include <iostream>
#include <unordered_map>
#include <vector>
#include <queue>

class rapidq_mm_interface: public tlm::tlm_mm_interface {
    std::queue<tlm::tlm_generic_payload*> trans_pool;
public:
    tlm::tlm_generic_payload* malloc();
    void free(tlm::tlm_generic_payload* trans);

    rapidq_mm_interface();
    ~rapidq_mm_interface();
};

class routing_extension: public tlm::tlm_extension<routing_extension> {
public:
    std::unordered_map<unsigned, unsigned> routes;

    routing_extension() {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class trace_extension: public tlm::tlm_extension<trace_extension> {
public:
    std::unordered_map<unsigned, double> params;

    trace_extension() {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class rapidq_extension: public tlm::tlm_extension<rapidq_extension> {
public:
    std::vector<unsigned> source_id;
    sc_core::sc_time birth_time;
    std::vector<recorder*> latency_recorder;
    unsigned int transaction_id;

    rapidq_extension() : transaction_id(0) {}
    rapidq_extension(unsigned int id) : transaction_id(id) {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class rapidq_module: public sc_core::sc_module {
private:
    friend class trace;
    friend class rapidq;

protected:
    enum class type {
        RAPIDQ_SOURCE,
        RAPIDQ_CLOSED_SOURCE,
        RAPIDQ_SINK,
        RAPIDQ_SERVER,
        RAPIDQ_PIPELINED_SERVER,
        RAPIDQ_PARALLEL_SERVER,
        RAPIDQ_FUSION_SERVER,
        RAPIDQ_FIFO,
        RAPIDQ_MONITOR,
        RAPIDQ_MERGE,
        RAPIDQ_FORK_OVERFLOW,
        RAPIDQ_FORK_RR,
        RAPIDQ_FORK_DD,
        RAPIDQ_FORK_BURST,
        RAPIDQ_ROUTE_MODIFIER,
        RAPIDQ_ROUTE_MODIFIER_RR,
        RAPIDQ_STOCHASTIC_ROUTE_MODIFIER,
        RAPIDQ_CROSSBAR,
        RAPIDQ_ROUTER,
        RAPIDQ_ROUTING_TABLE,
        RAPIDQ_DOUBLE_RING,
        RAPIDQ_MESH_2D,
        RAPIDQ_REPLICATE,
        RAPIDQ_STAGE
    };

    static rapidq_mm_interface mm;

    static std::unordered_map<std::string, unsigned> module_name_map;
    static std::vector<std::pair<type, rapidq_module*>> module_map;
    static std::vector<bool> module_done_vec;
    static unsigned module_count;

    unsigned module_id;
    std::string file_prefix;

    std::default_random_engine generator;
    rapidq_distribution_base *distribution = nullptr;

    virtual int set_property(std::string name, std::string value);

    template <typename T>
    int add_stat(std::string name, recorder::stat_type type, recorder::modifier_type mod = recorder::modifier_type::NONE , std::initializer_list<T> params = {}) {
        SC_REPORT_WARNING("Not Implemented", "add_stat() not implemented");

        return -1;
    }
    void set_module_done(bool done);
    inline void set_module_type(type t) { module_map[module_id] = std::make_pair(t, this); }

    void before_end_of_elaboration();

protected:
    Agnode_t *n = nullptr;

public:
    void replace_distribution(const std::string& type_str, const std::string& param);
    void replace_distribution(const std::string& type_str);

    unsigned get_id();
    inline const Agedge_t *make_edge(Agnode_t *m) { return agedge(rapidq::g, m, n, 0, 1); }
    inline void delete_node() { agdelnode(rapidq::g, n); n = nullptr; }
    inline void add_to_subgraph(Agraph_t *sub_graph) { n = agsubnode(sub_graph, n, 1); }

    rapidq_module(sc_core::sc_module_name name, std::string file_prefix = "");
    virtual ~rapidq_module() {};

    static bool are_all_modules_done();
};
