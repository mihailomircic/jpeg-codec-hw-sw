#ifndef VP_INTERCONNECT_HPP
#define VP_INTERCONNECT_HPP

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <tlm_utils/simple_initiator_socket.h>
#include "vp_address_map.hpp"

using namespace sc_core;
using namespace sc_dt;
using namespace std;

class Interconnect : public sc_module {
public:

    tlm_utils::simple_target_socket<Interconnect> cpu_socket;

    tlm_utils::simple_initiator_socket<Interconnect> dct_socket;
    
    tlm_utils::simple_initiator_socket<Interconnect> huffman_socket;

    SC_HAS_PROCESS(Interconnect);

    Interconnect(sc_module_name name) : sc_module(name) {
        cpu_socket.register_b_transport(this, &Interconnect::b_transport);
    }

protected:

    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
        uint64 address = trans.get_address();

        if (address >= VP_ADDR_DCT_BASE && address < (VP_ADDR_DCT_BASE + VP_ADDR_SIZE)) {
            trans.set_address(address - VP_ADDR_DCT_BASE);
            dct_socket->b_transport(trans, delay);
        }
        
        else if (address >= VP_ADDR_HUFF_BASE && address < (VP_ADDR_HUFF_BASE + VP_ADDR_SIZE)) {
            trans.set_address(address - VP_ADDR_HUFF_BASE);
            huffman_socket->b_transport(trans, delay);
        }
        
        else {
            trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            SC_REPORT_ERROR("Interconnect", "Pristup nepostojecoj adresi!");
            return;
        }

        trans.set_address(address);
    }
};

#endif // VP_INTERCONNECT_HPP
