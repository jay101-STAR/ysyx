#include "../include/trace.h"
#include "../include/disasm.h"
#include "../include/utils.h"
#include <cstdint>
#include <elf.h>
#include <string>
#include <vector>

struct Symbol {
  std::string name;
  uint32_t addr;
  uint32_t size;
};

static std::vector<Symbol> symbols;
static int call_depth = 0;

static const Symbol *find_entry(uint32_t addr) {
  for (const auto &sym : symbols) {
    if (addr == sym.addr) return &sym;
  }
  return nullptr;
}

static const Symbol *find_function(uint32_t pc) {
  for (const auto &sym : symbols) {
    if (pc >= sym.addr && pc - sym.addr < sym.size) return &sym;
  }
  return nullptr;
}

extern "C" void trace_inst(int pc, int inst, int next_pc) {
  char logbuf[256];
  const uint32_t addr = static_cast<uint32_t>(pc);
  const uint32_t bits = static_cast<uint32_t>(inst);
  const uint32_t target = static_cast<uint32_t>(next_pc);
  uint8_t code[4] = {
    static_cast<uint8_t>(bits), static_cast<uint8_t>(bits >> 8),
    static_cast<uint8_t>(bits >> 16), static_cast<uint8_t>(bits >> 24)
  };

  disassemble(logbuf, sizeof(logbuf), addr, code, sizeof(code));
  log_write("itrace: 0x%08x: %08x  %s\n", addr, bits, logbuf);

  const uint32_t opcode = bits & 0x7f;
  const uint32_t rd = (bits >> 7) & 0x1f;
  const uint32_t rs1 = (bits >> 15) & 0x1f;
  const bool is_jal = opcode == 0x6f;
  const bool is_jalr = opcode == 0x67 && ((bits >> 12) & 7) == 0;
  if (!is_jal && !is_jalr) return;

  if (rd == 1 || rd == 5) {
    ftrace_call(addr, target, false);
  } else if (is_jalr && rd == 0 && (rs1 == 1 || rs1 == 5) &&
             (bits >> 20) == 0) {
    ftrace_ret(addr);
  } else if (rd == 0) {
    ftrace_call(addr, target, true);
  }
}

// Use each symbol table's sh_link to locate its associated string table.
void parse_elf(const char *elf_file) {
  symbols.clear();
  call_depth = 0;
  if (elf_file == nullptr) return;

  FILE *fp = fopen(elf_file, "rb");
  auto check = [&](bool condition, const char *message) {
    if (!condition) {
      fprintf(stderr, "ftrace: %s: %s\n", message, elf_file);
      if (fp != nullptr) fclose(fp);
      exit(EXIT_FAILURE);
    }
  };
  check(fp != nullptr, "Can not open ELF");
  check(fseek(fp, 0, SEEK_END) == 0, "Can not seek ELF");
  const long file_size = ftell(fp);
  check(file_size >= 0, "Can not get ELF size");

  auto read_at = [&](uint32_t offset, void *data, size_t size) {
    check(offset <= static_cast<uint64_t>(file_size) &&
           size <= static_cast<uint64_t>(file_size) - offset,
           "ELF section outside file");
    check(fseek(fp, offset, SEEK_SET) == 0, "Can not seek ELF section");
    check(fread(data, 1, size, fp) == size, "Can not read ELF section");
  };

  Elf32_Ehdr ehdr;
  read_at(0, &ehdr, sizeof(ehdr));
  check(memcmp(ehdr.e_ident, ELFMAG, SELFMAG) == 0 &&
         ehdr.e_ident[EI_CLASS] == ELFCLASS32 &&
         ehdr.e_ident[EI_DATA] == ELFDATA2LSB &&
         ehdr.e_machine == EM_RISCV,
         "Expected a little-endian RISC-V ELF32 file");
  check(ehdr.e_shentsize == sizeof(Elf32_Shdr) && ehdr.e_shnum != 0,
         "ELF section table is missing or unsupported");

  std::vector<Elf32_Shdr> sections(ehdr.e_shnum);
  read_at(ehdr.e_shoff, sections.data(), sections.size() * sizeof(Elf32_Shdr));
  for (const auto &section : sections) {
    if (section.sh_type != SHT_SYMTAB) continue;
    check(section.sh_entsize == sizeof(Elf32_Sym) &&
           section.sh_size % sizeof(Elf32_Sym) == 0 &&
           section.sh_link < sections.size(), "Invalid ELF symbol table");
    const auto &str_section = sections[section.sh_link];
    check(str_section.sh_type == SHT_STRTAB, "Invalid ELF string table");
    std::vector<char> strings(str_section.sh_size);
    read_at(str_section.sh_offset, strings.data(), strings.size());
    std::vector<Elf32_Sym> entries(section.sh_size / sizeof(Elf32_Sym));
    read_at(section.sh_offset, entries.data(), section.sh_size);

    for (const auto &entry : entries) {
      if (ELF32_ST_TYPE(entry.st_info) != STT_FUNC ||
          entry.st_shndx == SHN_UNDEF) continue;
      check(entry.st_name < strings.size(), "Invalid ELF symbol name");
      const char *name = strings.data() + entry.st_name;
      check(memchr(name, '\0', strings.size() - entry.st_name) != nullptr,
             "Unterminated ELF symbol name");
      symbols.push_back({name, entry.st_value, entry.st_size});
    }
  }
  fclose(fp);
  Log("ftrace: loaded %zu function symbols from %s", symbols.size(), elf_file);
}

void ftrace_call(uint32_t pc, uint32_t func_addr, bool is_tail) {
  if (symbols.empty()) return;
  const Symbol *callee = find_entry(func_addr);
  // A non-linking jump is only a tail-call candidate at a known entry.
  if (is_tail && callee == nullptr) return;

  log_write("ftrace: 0x%08x: %*s%s [%s@0x%08x]\n", pc,
            call_depth * 2, "", is_tail ? "call_tail" : "call",
            callee != nullptr ? callee->name.c_str() : "???", func_addr);
  if (!is_tail) call_depth++;
}

void ftrace_ret(uint32_t pc) {
  if (symbols.empty()) return;
  if (call_depth > 0) call_depth--;
  const Symbol *func = find_function(pc);
  log_write("ftrace: 0x%08x: %*sret [%s]\n", pc, call_depth * 2, "",
            func != nullptr ? func->name.c_str() : "???");
}
