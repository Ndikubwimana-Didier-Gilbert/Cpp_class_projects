// =============================================================================
// toy_demo.cpp — full infection lifecycle on a toy binary format.
//
// Demonstrates three operations in a deliberately custom toy file format:
//   1. A LOADER that executes a toy program file.
//   2. An INFECTOR that appends a virus body and repairs the header so the
//      file still works — printing both the virus message and the original.
//   3. A CLEANER that detects the infection and restores the file byte-for-byte.
//
// TOYBIN01 is interpreted only by this program and is not an operating-system
// executable format. The example is for studying byte-oriented file formats.
//
// SAFETY
//   - Only files starting with "TOYBIN01" are touched.
//   - Files starting with \x7fELF are refused.
//   - TOYBIN01 files cannot be executed by the OS (no kernel knows this magic).
//
// BUILD: g++ -std=c++17 -O2 -Wall -Wextra -o toy_demo toy_demo.cpp
// USAGE:
//   ./toy_demo setup  <folder>
//   ./toy_demo run    <file>
//   ./toy_demo infect <folder>
//   ./toy_demo clean  <folder>
// =============================================================================

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// -----------------------------------------------------------------------------
// FORMAT LAYOUT
// -----------------------------------------------------------------------------
// File layout:
//   0x00  "TOYBIN01"   8 bytes  magic
//   0x08  entry        8 bytes  offset to start executing at
//   0x10  num_segments 8 bytes  how many segment slots are in use (max 4)
//   0x18  reserved     8 bytes
//   0x20  segment table       4 slots × 32 bytes = 128 bytes
//   0xA0  code                starts here in a healthy file
//
// Segment slot layout (32 bytes each):
//   0x00  file_offset  8 bytes  where in the file the chunk starts
//   0x08  file_size    8 bytes  how many bytes long
//   0x10  vaddr        8 bytes  cosmetic; loader ignores it
//   0x18  reserved     8 bytes
//
// Code uses three opcodes:
//   0x01 PRINT  → followed by 4-byte length, then that many bytes of text
//   0x02 JMP    → followed by 8-byte target file offset
//   0xFF EXIT   → stop

constexpr size_t HEADER_SIZE  = 0x20;
constexpr size_t MAX_SEGMENTS = 4;
constexpr size_t SEG_SIZE     = 32;
constexpr size_t CODE_START   = HEADER_SIZE + MAX_SEGMENTS * SEG_SIZE;   // 0xA0

constexpr const char* TOYBIN_MAGIC = "TOYBIN01";
constexpr const char* VIRUS_MAGIC  = "TOYVIRUS";

// -----------------------------------------------------------------------------
// ON-DISK STRUCTURES
// -----------------------------------------------------------------------------

// Matches the first 32 bytes of every TOYBIN file. All fields naturally
// aligned, so memcpy to/from bytes is safe.
struct ToyHeader {
    char     magic[8];
    uint64_t entry;
    uint64_t num_segments;
    uint64_t reserved;
};

// One slot in the segment table.
struct Segment {
    uint64_t file_offset;
    uint64_t file_size;
    uint64_t vaddr;
    uint64_t reserved;
};

// -----------------------------------------------------------------------------
// FILE I/O
// -----------------------------------------------------------------------------

static std::vector<uint8_t> readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {(std::istreambuf_iterator<char>(in)), {}};
}

static void writeAll(const fs::path& p, const std::vector<uint8_t>& d) {
    std::ofstream(p, std::ios::binary).write((const char*)d.data(), d.size());
}

// -----------------------------------------------------------------------------
// FORMAT IDENTIFICATION
// -----------------------------------------------------------------------------

// Check for the ELF magic — real Linux executables. Refused everywhere.
static bool isElf(const std::vector<uint8_t>& d) {
    return d.size() >= 4 && d[0] == 0x7F && d[1] == 'E' &&
           d[2] == 'L' && d[3] == 'F';
}

// Check for the toy format's own magic.
static bool isToybin(const std::vector<uint8_t>& d) {
    return d.size() >= 8 && std::memcmp(d.data(), TOYBIN_MAGIC, 8) == 0;
}

// -----------------------------------------------------------------------------
// HEADER / SEGMENT ACCESSORS
// -----------------------------------------------------------------------------

static ToyHeader getHeader(const std::vector<uint8_t>& d) {
    ToyHeader h{};
    std::memcpy(&h, d.data(), sizeof h);
    return h;
}

static void setHeader(std::vector<uint8_t>& d, const ToyHeader& h) {
    std::memcpy(d.data(), &h, sizeof h);
}

// No bounds check — caller must ensure i < MAX_SEGMENTS and d is large
// enough. The demo always satisfies this because all writes go through
// makeToybin or infectToy, which produce well-formed files.
static Segment getSegment(const std::vector<uint8_t>& d, int i) {
    Segment s{};
    std::memcpy(&s, d.data() + HEADER_SIZE + i * SEG_SIZE, sizeof s);
    return s;
}

static void setSegment(std::vector<uint8_t>& d, int i, const Segment& s) {
    std::memcpy(d.data() + HEADER_SIZE + i * SEG_SIZE, &s, sizeof s);
}

// -----------------------------------------------------------------------------
// BUILD A HEALTHY TOYBIN FILE
// -----------------------------------------------------------------------------

// Build a complete TOYBIN file whose code prints `message` and exits.
//
// Construction steps:
//   1. Encode the code: PRINT <message> EXIT.
//   2. Allocate zero-filled bytes up to CODE_START (header + segment table area).
//   3. Write header: magic, entry = CODE_START, num_segments = 1.
//   4. Write segment[0]: describes the code region.
//   5. Append the code bytes.
static std::vector<uint8_t> makeToybin(const std::string& message) {
    // Build the code stream.
    std::vector<uint8_t> code;
    code.push_back(0x01);                                    // PRINT
    uint32_t len = (uint32_t)message.size();
    code.insert(code.end(), (uint8_t*)&len, (uint8_t*)&len + 4);
    code.insert(code.end(), message.begin(), message.end());
    code.push_back(0xFF);                                    // EXIT

    // Allocate header + segment table area (zeroed).
    std::vector<uint8_t> file(CODE_START, 0);

    // Header.
    ToyHeader h{};
    std::memcpy(h.magic, TOYBIN_MAGIC, 8);
    h.entry = CODE_START;
    h.num_segments = 1;
    setHeader(file, h);

    // Segment 0 describes the code.
    Segment s{};
    s.file_offset = CODE_START;
    s.file_size   = code.size();
    s.vaddr       = 0x400000;
    setSegment(file, 0, s);

    // Append the code.
    file.insert(file.end(), code.begin(), code.end());
    return file;
}

// -----------------------------------------------------------------------------
// LOADER (miniature OS)
// -----------------------------------------------------------------------------

// Execute a TOYBIN file. Reads its header, jumps to the entry point, then
// follows PRINT / JMP / EXIT instructions until EXIT or an error.
//
// Note: this loader does NOT enforce segment boundaries. Real kernels do.
// Enforcing them here would be more realistic but would complicate the demo
// without changing the lesson. Skipped on purpose.
static void executeToy(const fs::path& p) {
    auto d = readAll(p);
    if (!isToybin(d)) {
        std::cout << "  not a TOYBIN file\n";
        return;
    }

    ToyHeader h = getHeader(d);
    std::cout << "  [loader] running " << p.filename().string()
              << " (entry=0x" << std::hex << h.entry << std::dec
              << ", segments=" << h.num_segments << ")\n";

    uint64_t ip = h.entry;

    // 1000-instruction guard: prevents runaway execution if a file contains
    // an accidental infinite JMP loop. Never triggers for demo programs,
    // which are 2-4 instructions long.
    for (int guard = 0; guard < 1000; ++guard) {
        if (ip >= d.size()) {
            std::cout << "  [loader] IP out of range\n";
            break;
        }

        uint8_t op = d[ip];

        if (op == 0xFF) break;                               // EXIT

        if (op == 0x01) {                                    // PRINT
            uint32_t len;
            std::memcpy(&len, &d[ip + 1], 4);
            std::cout << "    " << std::string((char*)&d[ip + 5], len);
            ip += 5 + len;
        } else if (op == 0x02) {                             // JMP
            std::memcpy(&ip, &d[ip + 1], 8);
        } else {
            std::cout << "  [loader] bad opcode 0x"
                      << std::hex << (int)op << std::dec << "\n";
            break;
        }
    }
}

// -----------------------------------------------------------------------------
// INFECTOR
// -----------------------------------------------------------------------------

// Append a demonstration body to a TOYBIN file and update the toy header so
// this program's interpreter displays the demo message before the original.
//
// The repair is two fields:
//   header.entry        ← original file's size (the virus body offset)
//   header.num_segments ← 2 (original + virus)
static bool infectToy(const fs::path& p) {
    auto d = readAll(p);
    if (!isToybin(d)) return false;

    ToyHeader h = getHeader(d);

    // Replication marker: refuse to re-infect. num_segments == 1 means
    // healthy; num_segments == 2 means already infected.
    if (h.num_segments != 1) {
        std::cout << "  [skip: already infected] " << p.filename().string() << "\n";
        return false;
    }

    const uint64_t original_entry = h.entry;
    const uint64_t original_size  = d.size();

    // Build the virus body. Two things matter:
    //   1. The JMP target — the original entry point. This is what makes
    //      the infection invisible: after the virus message, the original
    //      program runs as if nothing happened.
    //   2. The trailer — the original entry plus VIRUS_MAGIC. The cleaner
    //      reads these to reverse the infection. The loader never executes
    //      them because it hits EXIT or leaves via JMP first.
    std::string msg = "TOYVIRUS: I am running first!\n";
    std::vector<uint8_t> virus;
    virus.push_back(0x01);                                   // PRINT
    uint32_t mlen = (uint32_t)msg.size();
    virus.insert(virus.end(), (uint8_t*)&mlen, (uint8_t*)&mlen + 4);
    virus.insert(virus.end(), msg.begin(), msg.end());
    virus.push_back(0x02);                                   // JMP
    virus.insert(virus.end(),
                 (uint8_t*)&original_entry, (uint8_t*)&original_entry + 8);
    // Trailer for the cleaner (never executed):
    virus.insert(virus.end(),
                 (uint8_t*)&original_entry, (uint8_t*)&original_entry + 8);
    virus.insert(virus.end(), VIRUS_MAGIC, VIRUS_MAGIC + 8);

    // Append the virus body. Original bytes are untouched.
    d.insert(d.end(), virus.begin(), virus.end());

    // REPAIR: redirect execution to the appended body.
    h.num_segments = 2;
    h.entry        = original_size;                          // start at virus
    setHeader(d, h);

    Segment vs{};
    vs.file_offset = original_size;
    vs.file_size   = virus.size();
    vs.vaddr       = 0x800000;
    setSegment(d, 1, vs);

    writeAll(p, d);
    std::cout << "  [infected] " << p.filename().string()
              << "  (" << original_size << " -> " << d.size()
              << " bytes, entry redirected to 0x"
              << std::hex << original_size << std::dec << ")\n";
    return true;
}

// -----------------------------------------------------------------------------
// CLEANER
// -----------------------------------------------------------------------------

// Detect and reverse the infection. Byte-for-byte restores the original.
//
// Steps:
//   1. Confirm this is an infected TOYBIN (num_segments == 2).
//   2. Locate segment[1] — the virus body.
//   3. Verify the VIRUS_MAGIC marker at the end of the virus body.
//   4. Read the saved original entry from the 8 bytes before the marker.
//   5. Truncate the file at segment[1].file_offset.
//   6. Restore entry and num_segments.
//   7. Zero segment[1] so a future infect() sees a fresh slot.
static bool cleanToy(const fs::path& p) {
    auto d = readAll(p);
    if (!isToybin(d)) return false;

    ToyHeader h = getHeader(d);
    if (h.num_segments != 2) {
        std::cout << "  [clean: not infected] " << p.filename().string() << "\n";
        return false;
    }

    // Locate the virus segment.
    Segment vs = getSegment(d, 1);
    if (vs.file_offset + vs.file_size > d.size()) {
        std::cout << "  [clean: bad virus segment] " << p.filename().string() << "\n";
        return false;
    }

    // Sanity-check the marker at the tail of the virus body.
    const size_t end = vs.file_offset + vs.file_size;
    if (std::memcmp(&d[end - 8], VIRUS_MAGIC, 8) != 0) {
        std::cout << "  [clean: marker missing] " << p.filename().string() << "\n";
        return false;
    }

    // Read the saved original entry point from just before the marker.
    uint64_t original_entry;
    std::memcpy(&original_entry, &d[end - 16], 8);

    // Truncate: remove the virus body and everything after it. In this
    // demo that is exactly the virus bytes, because the virus was appended
    // to the end of the file.
    d.resize(vs.file_offset);

    // Restore header to its pre-infection state.
    h.num_segments = 1;
    h.entry        = original_entry;
    setHeader(d, h);

    // Zero the second segment slot so a future infect() sees it as unused.
    Segment empty{};
    setSegment(d, 1, empty);

    writeAll(p, d);
    std::cout << "  [restored] " << p.filename().string()
              << "  (" << d.size() << " bytes, entry back to 0x"
              << std::hex << original_entry << std::dec << ")\n";
    return true;
}

// -----------------------------------------------------------------------------
// SETUP
// -----------------------------------------------------------------------------

// Populate a fresh folder with three healthy TOYBIN files plus two files
// that exercise the safety guards (a non-TOYBIN text file, and a fake ELF).
static void setup(const fs::path& folder) {
    fs::create_directories(folder);

    writeAll(folder / "hello.toy", makeToybin("Hello, I am file A.\n"));
    writeAll(folder / "greet.toy", makeToybin("Greetings from file B!\n"));
    writeAll(folder / "bye.toy",   makeToybin("Goodbye from file C.\n"));

    // Non-TOYBIN text — will be skipped by infect/clean.
    writeAll(folder / "note.txt", {'h', 'i', '\n'});

    // Starts with ELF magic — will be refused by the guard in main().
    writeAll(folder / "fake_elf.toy", {0x7F, 'E', 'L', 'F', '\n'});

    std::cout << "created demo files in " << folder << "\n";
}

// -----------------------------------------------------------------------------
// MAIN
// -----------------------------------------------------------------------------

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cout << "usage:\n"
                  << "  " << argv[0] << " setup  <folder>\n"
                  << "  " << argv[0] << " run    <file>\n"
                  << "  " << argv[0] << " infect <folder>\n"
                  << "  " << argv[0] << " clean  <folder>\n";
        return 1;
    }

    std::string mode = argv[1];
    fs::path target  = argv[2];

    if (mode == "setup") { setup(target); return 0; }
    if (mode == "run")   { executeToy(target); return 0; }

    if (mode != "infect" && mode != "clean") return 1;

    // Iterate every regular file in the folder.
    for (auto& e : fs::directory_iterator(target)) {
        if (!e.is_regular_file()) continue;

        auto d = readAll(e.path());

        // Guard: refuse real Linux executables before doing anything.
        if (isElf(d)) {
            std::cout << "  [refused: real ELF] "
                      << e.path().filename().string() << "\n";
            continue;
        }

        // Filter: only touch TOYBIN files.
        if (!isToybin(d)) {
            std::cout << "  [skip: not TOYBIN] "
                      << e.path().filename().string() << "\n";
            continue;
        }

        if (mode == "infect") infectToy(e.path());
        else                  cleanToy(e.path());
    }
    return 0;
}