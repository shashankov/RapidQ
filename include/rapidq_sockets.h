#pragma once

#include "rapidq_module.h"
#include <vector>

#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/simple_target_socket.h>
#include <tlm_utils/multi_passthrough_initiator_socket.h>
#include <tlm_utils/multi_passthrough_target_socket.h>

template <unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          int N = 1,
          sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class rapidq_initiator_socket
    : public tlm::tlm_initiator_socket<BUSWIDTH, TYPES, N, POL>
{
    rapidq_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm::tlm_initiator_socket<BUSWIDTH,TYPES,N,POL> socket;
public:
    rapidq_initiator_socket() : socket() {};
    explicit rapidq_initiator_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit rapidq_initiator_socket(const char* name, rapidq_module *m)
    : socket(name)
    , initiator_module(m) {}

    template <typename target_socket>
    void bind(target_socket& s) {
        this->socket::bind(s);
        target_module = s.get_module();
    }

    inline void set_module(rapidq_module *m) { initiator_module = m; }
    inline void override_target_module(rapidq_module *m) { target_module = m; }
    inline rapidq_module *get_module() { return initiator_module; }
    inline rapidq_module *get_target_module() { return target_module; }
};

template <unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          int N = 1,
          sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class rapidq_target_socket
    : public tlm::tlm_target_socket<BUSWIDTH, TYPES, N, POL>
{
    rapidq_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm::tlm_target_socket<BUSWIDTH,TYPES,N,POL> socket;
public:
    rapidq_target_socket() : socket() {};
    explicit rapidq_target_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit rapidq_target_socket(const char* name, rapidq_module *m)
    : socket(name)
    , target_module(m) {}

    template <typename initiator_socket>
    void bind(initiator_socket& s) {
        this->socket::bind(s);
        initiator_module = s.get_module();
    }

    inline void set_module(rapidq_module *m) { target_module = m; }
    inline void override_initiator_module(rapidq_module *m) { initiator_module = m; }
    inline rapidq_module *get_initiator_module() { return initiator_module; }
    inline rapidq_module *get_module() { return target_module; }
};

template< typename MODULE, unsigned int BUSWIDTH = 32
        , typename TYPES = tlm::tlm_base_protocol_types >
class rapidq_simple_initiator_socket
    : public tlm_utils::simple_initiator_socket<MODULE,BUSWIDTH,TYPES>
{
    rapidq_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm_utils::simple_initiator_socket<MODULE,BUSWIDTH,TYPES> socket;
public:
    rapidq_simple_initiator_socket() : socket() {};
    explicit rapidq_simple_initiator_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit rapidq_simple_initiator_socket(const char* name, rapidq_module *m)
    : socket(name)
    , initiator_module(m) {}

    template <typename target_socket>
    void bind(target_socket& s) {
        this->socket::bind(s);
        target_module = s.get_module();
    }

    inline void set_module(rapidq_module *m) { initiator_module = m; }
    inline void override_target_module(rapidq_module *m) { target_module = m; }
    inline rapidq_module *get_module() { return initiator_module; }
    inline rapidq_module *get_target_module() { return target_module; }
};

template< typename MODULE, unsigned int BUSWIDTH = 32
        , typename TYPES = tlm::tlm_base_protocol_types >
class rapidq_simple_target_socket
    : public tlm_utils::simple_target_socket<MODULE,BUSWIDTH,TYPES>
{
    rapidq_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm_utils::simple_target_socket<MODULE,BUSWIDTH,TYPES> socket;
public:
    rapidq_simple_target_socket() : socket() {};
    explicit rapidq_simple_target_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit rapidq_simple_target_socket(const char* name, rapidq_module *m)
    : socket(name)
    , target_module(m) {}

    template <typename initiator_socket>
    void bind(initiator_socket& s) {
        this->socket::bind(s);
        initiator_module = s.get_module();
    }

    inline void set_module(rapidq_module *m) { target_module = m; }
    inline void override_initiator_module(rapidq_module *m) { initiator_module = m; }
    inline rapidq_module *get_initiator_module() { return initiator_module; }
    inline rapidq_module *get_module() { return target_module; }
};

template <typename MODULE,
          unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          unsigned int N=0, sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class rapidq_multi_passthrough_initiator_socket
    : public tlm_utils::multi_passthrough_initiator_socket<MODULE,BUSWIDTH,TYPES,N,POL>
{
    typedef tlm_utils::multi_passthrough_initiator_socket<MODULE,BUSWIDTH,TYPES,N,POL> socket;

    std::vector<rapidq_module*> target_modules;
    rapidq_module *initiator_module = nullptr;
public:
    rapidq_multi_passthrough_initiator_socket() : socket() {};
    explicit rapidq_multi_passthrough_initiator_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit rapidq_multi_passthrough_initiator_socket(const char* name, rapidq_module *m)
    : socket(name)
    , initiator_module(m) {}

    template <typename target_socket>
    void bind(target_socket& s) {
        this->socket::bind(s);
        target_modules.push_back(s.get_module());
    }

    void set_module(rapidq_module *m) { initiator_module = m; }
    rapidq_module *get_module() { return initiator_module; }
    std::vector<rapidq_module*> get_target_modules() { return target_modules; }
};

template <typename MODULE,
          unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          unsigned int N=0, sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class rapidq_multi_passthrough_target_socket
    : public tlm_utils::multi_passthrough_target_socket<MODULE,BUSWIDTH,TYPES,N,POL>
{
    typedef tlm_utils::multi_passthrough_target_socket<MODULE,BUSWIDTH,TYPES,N,POL> socket;

    std::vector<rapidq_module*> initiator_modules;
    rapidq_module *target_module = nullptr;
public:
    rapidq_multi_passthrough_target_socket() : socket() {};
    explicit rapidq_multi_passthrough_target_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit rapidq_multi_passthrough_target_socket(const char* name, rapidq_module *m)
    : socket(name)
    , target_module(m) {}

    template <typename initiator_socket>
    void bind(initiator_socket& s) {
        this->socket::bind(s);
        initiator_modules.push_back(s.get_module());
    }

    void set_module(rapidq_module *m) { target_module = m; }
    std::vector<rapidq_module*> get_initiator_modules() { return initiator_modules; }
    rapidq_module *get_module() { return target_module; }
};
