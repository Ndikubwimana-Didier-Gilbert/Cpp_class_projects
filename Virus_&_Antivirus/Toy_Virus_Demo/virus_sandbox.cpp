// =============================================================================
// virus_sandbox.cpp — prepend mechanic demonstration.
//
// WHAT IT DOES
//   Shows the *byte-level* operation behind a prepending file virus:
//   copying a byte block to the FRONT of a file. Runs on toy text files
//   that this program creates itself. Produces files that start with a
//   marker but are still ordinary readable text.
//
// WHAT IT DELIBERATELY DOES NOT DO
//   It does not create executable code or alter operating-system programs.
//   The result is a text file with a new first line.
//
// SAFETY GUARDS (enforced, not just suggested)
//   1. Only files starting with the literal bytes "TOYHOST" are touched.
//   2. Files starting with \x7fELF (real Linux executables) are refused.
//   3. Execute permission is stripped from every file the demo touches.
//
// BUILD: g++ -std=c++17 -O2 -Wall -Wextra -o virus_sandbox virus_sandbox.cpp
// RUN:   ./virus_sandbox        (no arguments; works inside ./virus_sandbox/)
// =============================================================================

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// -----------------------------------------------------------------------------
// CONSTANTS
// -----------------------------------------------------------------------------

constexpr const char* SANDBOX   = "virus_sandbox";   // working directory
constexpr const char* HOST_TAG  = "TOYHOST";          // guard #1 marker
constexpr const char* VIRUS_TAG = "TOYVIRUS";         // replication marker

// The four-byte magic that begins every Linux ELF executable.
static const unsigned char ELF_MAGIC[4] = {0x7F, 'E', 'L', 'F'};

// -----------------------------------------------------------------------------
// THE VIRUS BODY
// -----------------------------------------------------------------------------

// Returns the block that will be prepended to every infected file. It is
// one line of plain text. It is NOT code. It cannot run — the infected
// files are text files, and text files are never executed by the OS.
static std::vector<uint8_t> virusBody() {
    std::string s = std::string(VIRUS_TAG) + ": simulated virus. I do not spread.\n";
    return std::vector<uint8_t>(s.begin(), s.end());
}

// -----------------------------------------------------------------------------
// FILE HELPERS
// -----------------------------------------------------------------------------

// Read every byte of a file. Empty vector on failure.
static std::vector<uint8_t> readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), {});
}

// Check whether a file begins with a specific byte string.
// Reads the whole file just to check the prefix — fine for the small toy
// files here, but wasteful in general.
static bool startsWith(const fs::path& p, const char* tag) {
    auto d = readAll(p);
    std::string t(tag);
    return d.size() >= t.size() && std::equal(t.begin(), t.end(), d.begin());
}

// Check whether a file begins with the ELF magic number.
static bool isElf(const fs::path& p) {
    auto d = readAll(p);
    return d.size() >= 4 && std::equal(ELF_MAGIC, ELF_MAGIC + 4, d.begin());
}

// Write bytes to a file, replacing its contents. ofstream without append mode
// truncates automatically.
static void writeAll(const fs::path& p, const std::vector<uint8_t>& d) {
    std::ofstream(p, std::ios::binary).write((const char*)d.data(), d.size());
}

// Guard #3: make the file non-executable by setting permissions to exactly
// 0644 (owner read/write, group read, others read). Uses "replace", not
// "add"/"remove", so the execute bit is guaranteed gone regardless of what
// the bits were before.
static void stripExecuteBit(const fs::path& p) {
    std::error_code ec;
    fs::permissions(p,
        fs::perms::owner_read  | fs::perms::owner_write |
        fs::perms::group_read  | fs::perms::others_read,
        fs::perm_options::replace, ec);
}

// Create a toy host: a text file beginning with "TOYHOST". This is a valid
// infection target because it has the guard #1 marker. It is not a program.
static void makeToyHost(const fs::path& p, const std::string& label) {
    std::string content = std::string(HOST_TAG) + "\n"
                        + "label: " + label + "\n"
                        + "this file is a toy. it cannot run.\n";
    writeAll(p, std::vector<uint8_t>(content.begin(), content.end()));
    stripExecuteBit(p);
}

// -----------------------------------------------------------------------------
// THE INFECTION ROUTINE (SIMULATION)
// -----------------------------------------------------------------------------

// Prepend the virus body to a single file, subject to three safety guards.
// Returns true if the file was prepended to.
static bool simulateInfect(const fs::path& host) {

    // ---- GUARD #2: never touch a real Linux executable ----
    if (isElf(host)) {
        std::cout << "  [refused: ELF executable] " << host << "\n";
        return false;
    }

    // ---- GUARD #1: only touch files with the TOYHOST marker ----
    if (!startsWith(host, HOST_TAG)) {
        std::cout << "  [refused: not a toy host] " << host << "\n";
        return false;
    }

    // ---- REPLICATION MARKER: skip already-infected files ----
    // A real virus also does this. Without it, the same file would be
    // infected repeatedly and grow until it broke — and a broken file
    // cannot run, which stops the spread.
    auto original = readAll(host);
    std::string tag(VIRUS_TAG);
    if (original.size() >= tag.size() &&
        std::equal(tag.begin(), tag.end(), original.begin())) {
        std::cout << "  [skipped: already infected] " << host << "\n";
        return false;
    }

    // ---- THE MECHANIC: prepend ----
    // Build a new file: virus body first, then the original bytes unchanged.
    // This is the entire operation. Everything else is bookkeeping.
    auto body = virusBody();
    std::vector<uint8_t> result;
    result.reserve(body.size() + original.size());
    result.insert(result.end(), body.begin(),     body.end());
    result.insert(result.end(), original.begin(), original.end());

    // The omitted executable-loading behavior is outside this text-file demo.
    // This output is ordinary text and cannot be run as a program.

    writeAll(host, result);
    stripExecuteBit(host);   // guard #3: drop execute bit even on success

    std::cout << "  infected: " << host
              << "  (" << original.size() << " -> " << result.size() << " bytes)\n";
    return true;
}

// -----------------------------------------------------------------------------
// OUTPUT HELPER
// -----------------------------------------------------------------------------

// Print the first `n` bytes of a file, replacing non-printable bytes with '.'
// so the output stays on one line.
static void dumpHead(const fs::path& p, size_t n = 70) {
    auto d = readAll(p);
    std::cout << "  " << p.filename().string() << ": ";
    for (size_t i = 0; i < std::min(n, d.size()); ++i) {
        unsigned char c = d[i];
        std::cout << (c >= 32 && c < 127 ? (char)c : '.');
    }
    std::cout << "\n";
}

// -----------------------------------------------------------------------------
// MAIN
// -----------------------------------------------------------------------------

int main() {
    fs::create_directories(SANDBOX);

    // Create three valid targets.
    std::cout << "[1] creating toy hosts in " << SANDBOX << "/\n";
    makeToyHost(fs::path(SANDBOX) / "host_a.toy", "A");
    makeToyHost(fs::path(SANDBOX) / "host_b.toy", "B");
    makeToyHost(fs::path(SANDBOX) / "host_c.toy", "C");

    // Create two files that must be refused by the guards.
    // (a) No TOYHOST prefix → guard #1 fires.
    writeAll(fs::path(SANDBOX) / "innocent.txt",
             std::vector<uint8_t>{'h','e','l','l','o','\n'});
    stripExecuteBit(fs::path(SANDBOX) / "innocent.txt");

    // (b) Starts with ELF magic → guard #2 fires.
    writeAll(fs::path(SANDBOX) / "looks_like_elf.toy",
             std::vector<uint8_t>{0x7F,'E','L','F','\n','n','o','p','e','\n'});
    stripExecuteBit(fs::path(SANDBOX) / "looks_like_elf.toy");

    // Attempt infection on every file in the sandbox.
    std::cout << "\n[2] simulating infection\n";
    for (auto& e : fs::directory_iterator(SANDBOX))
        if (e.is_regular_file()) simulateInfect(e.path());

    // Show the result.
    std::cout << "\n[3] first bytes of each file after the run:\n";
    for (auto& e : fs::directory_iterator(SANDBOX))
        if (e.is_regular_file()) dumpHead(e.path());

    std::cout << "\n[done]\n"
                 "  The three toy hosts now begin with " << VIRUS_TAG << ".\n"
                 "  The other two were refused by the safety guards.\n"
                 "  Feed the sandbox to the scanner:\n"
                 "    ./simple_av virus_sandbox signatures.txt quarantine\n";
    return 0;
}