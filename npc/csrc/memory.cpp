#include "../include/common.h"
#include "../include/debug.h"

#include <cstdint>
#include <cstring>

static constexpr uint32_t PMEM_BASE = 0x80000000u;
static constexpr uint32_t PMEM_SIZE = 128u * 1024u * 1024U;

static uint8_t pmem[PMEM_SIZE];

void init_mem() { memset(pmem, 0, sizeof(pmem)); }

uint8_t *guest_to_host(uint32_t addr) {
  Assert(addr >= PMEM_BASE && addr - PMEM_BASE < PMEM_SIZE,
         "address out of pmem: 0x%08x", addr);

  return pmem + (addr - PMEM_BASE);
}

extern "C" int pmem_read(int raddr) {
  const uint32_t addr = static_cast<uint32_t>(raddr) & ~0x3u;
  Assert(addr >= PMEM_BASE && addr - PMEM_BASE <= PMEM_SIZE - 4,
         "read address out of pmem: 0x%08x", addr);
  const uint32_t offset = addr - PMEM_BASE;

  const uint32_t data = static_cast<uint32_t>(pmem[offset]) |
                        (static_cast<uint32_t>(pmem[offset + 1]) << 8) |
                        (static_cast<uint32_t>(pmem[offset + 2]) << 16) |
                        (static_cast<uint32_t>(pmem[offset + 3]) << 24);
  return static_cast<int>(data);
}

extern "C" void pmem_write(int waddr, int wdata, char wmask) {
  const uint32_t addr = static_cast<uint32_t>(waddr) & ~0x3u;
  Assert(addr >= PMEM_BASE && addr - PMEM_BASE <= PMEM_SIZE - 4,
         "write address out of pmem: 0x%08x", addr);

  const uint8_t mask = static_cast<uint8_t>(wmask);
  Assert((mask & 0xf0u) == 0, "invalid write mask: 0x%02x", mask);
  const uint32_t data = static_cast<uint32_t>(wdata);
  const uint32_t offset = addr - PMEM_BASE;
  for (int lane = 0; lane < 4; ++lane) {
    if (mask & (1u << lane)) {
      pmem[offset + lane] = static_cast<uint8_t>(data >> (lane * 8));
    }
  }
}
