#ifndef VP_ADDRESS_MAP_HPP
#define VP_ADDRESS_MAP_HPP

#include <systemc>

const sc_dt::uint64 VP_ADDR_DCT_BASE  = 0x40000000;
const sc_dt::uint64 VP_ADDR_HUFF_BASE = 0x41000000;
const sc_dt::uint64 VP_ADDR_SIZE      = 0x00002000;

const sc_dt::uint64 REG_CTRL     = 0x0000;
const sc_dt::uint64 REG_STATUS   = 0x0004;
const sc_dt::uint64 REG_DATA_IN  = 0x0010;
const sc_dt::uint64 REG_DATA_OUT = 0x1000;
const sc_dt::uint64 REG_LENGTH   = 0x0008;

#endif // VP_ADDRESS_MAP_HPP
