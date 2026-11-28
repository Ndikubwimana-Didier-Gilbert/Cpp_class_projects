// =============================================================================
// simple_av.cpp — educational signature-and-heuristic file scanner.
//
// WHAT IT DOES
//   1. Reads a list of "signatures" (short byte sequences that appear only
//      inside known-bad files) from a text file.
//   2. Walks a folder recursively. For every regular file:
//        a. Reads the file's bytes.
//        b. Searches for any signature in those bytes. Exact match.
//        c. If no signature matched, parses the file as a Windows executable
//           (PE) and awards "suspicion points" for structural oddities.
//   3. Any file that hits either check is MOVED to a quarantine folder and
//      renamed with a .quar suffix. It is never deleted.
//   4. Every decision is appended to av_log.txt.
//
// WHAT IT DOES NOT DO
//   - No Aho-Corasick matcher (real engines use one; this is O(files × sigs)).
//   - No unpacking of packed executables.
//   - No behavior monitoring (files are judged by bytes alone).
//   - No handling of non-PE formats (ELF, documents, scripts).
//
// SAFE TO RUN: only reads files, only moves files. No deletion, no execution.
//
// BUILD: g++ -std=c++17 -O2 -Wall -Wextra -o simple_av simple_av.cpp
// USAGE: ./simple_av <scan_folder> [signatures.txt] [quarantine_dir]
// =============================================================================

#include <algorithm>     // std::search, std::max
#include <cstdint>       // uint8_t, uint32_t, uintmax_t
#include <cstring>       // std::memcpy
#include <ctime>         // std::time, std::localtime (quarantine timestamps)
#include <filesystem>    // recursive iteration, rename, file_size
#include <fstream>       // file I/O and log appending
#include <iomanip>       // (reserved for future formatting)
#include <iostream>      // console output
#include <sstream>       // hex token parsing
#include <string>        // string type
#include <vector>        // byte buffers

namespace fs = std::filesystem;

// -----------------------------------------------------------------------------
// CONSTANTS
// -----------------------------------------------------------------------------

// Skip files larger than this. Reading a 4 GB ISO into a vector just to look
// for a 20-byte signature is wasteful and blocks the loop for seconds.
constexpr uintmax_t kMaxScanBytes = 64ull * 1024 * 1024;   // 64 MB

// Heuristic score at which a file is considered suspicious. Chosen so that
// a single packer section alone (+25) does NOT trip it — two independent
// red flags together do. Tune per deployment.
constexpr int kHeuristicThreshold = 60;

// -----------------------------------------------------------------------------
// DATA TYPES
// -----------------------------------------------------------------------------

// One entry from the signature text file: a name plus the raw byte sequence.
struct Signature {
    std::string          name;    // e.g. "EICAR-Test"
    std::vector<uint8_t> bytes;   // decoded hex pairs
};

// A parsed PE section header. Only used inside heuristicScore(); never
// escapes this translation unit.
struct Section {
    std::string name;               // 8-byte name, trimmed at NUL
    uint32_t    va;                 // VirtualAddress
    uint32_t    vsize;              // VirtualSize
    uint32_t    characteristics;    // permission flags
};

// -----------------------------------------------------------------------------
// FILE I/O
// -----------------------------------------------------------------------------

// Read every byte of a file. Returns empty vector on open failure or on
// an empty file. No size cap here — the caller checks size before calling.
static std::vector<uint8_t> readFileBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::string s((std::istreambuf_iterator<char>(in)),
                   std::istreambuf_iterator<char>());
    return std::vector<uint8_t>(s.begin(), s.end());
}

// -----------------------------------------------------------------------------
// SIGNATURE DATABASE
// -----------------------------------------------------------------------------

// Parse the signature text file. Format per line:
//     Name: hex hex hex ...
// Blank lines and lines beginning with '#' are ignored. Malformed lines are
// silently dropped (this is a demo; real code would warn).
static std::vector<Signature> loadSignatures(const fs::path& dbPath) {
    std::vector<Signature> sigs;
    std::ifstream in(dbPath);
    if (!in) {
        std::cerr << "cannot open signature db: " << dbPath << "\n";
        return sigs;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;

        // Split at the first colon: left = name, right = hex byte list.
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;

        Signature s;
        s.name = line.substr(0, colon);

        std::istringstream hex(line.substr(colon + 1));
        std::string tok;
        while (hex >> tok) {
            if (tok.size() != 2) continue;   // require exact 2-char hex pairs
            s.bytes.push_back(static_cast<uint8_t>(std::stoul(tok, nullptr, 16)));
        }
        if (!s.bytes.empty()) sigs.push_back(std::move(s));
    }
    return sigs;
}

// -----------------------------------------------------------------------------
// SIGNATURE MATCHING
// -----------------------------------------------------------------------------

// Slide each signature's byte pattern across the file bytes looking for an
// exact match. Returns a pointer to the FIRST matching Signature in `sigs`,
// or nullptr if none matched.
//
// Complexity: O(signatures × file_size). Real engines build a single
// Aho-Corasick automaton from all signatures at once and scan the file
// one time — O(sigs + file_size). Kept simple here because the whole
// point of the demo is readability, not speed.
//
// The returned pointer points INTO `sigs`, so it is valid as long as `sigs`
// is. Caller must not use it after the vector is destroyed.
static const Signature* matchSignature(const std::vector<uint8_t>& data,
                                       const std::vector<Signature>& sigs) {
    for (const auto& s : sigs) {
        if (s.bytes.size() > data.size()) continue;   // can't possibly match
        if (std::search(data.begin(), data.end(),
                        s.bytes.begin(), s.bytes.end()) != data.end())
            return &s;
    }
    return nullptr;
}

// -----------------------------------------------------------------------------
// HEURISTIC SCORING (PE FILES ONLY)
// -----------------------------------------------------------------------------

// Parse the file's Portable Executable (Windows binary) header and award
// suspicion points for features that malicious files tend to have and
// legitimate files rarely do. Appends a short human-readable reason to
// `why` for each triggered rule.
//
// Returns 0 for any file that is not a PE (starting with "MZ").
//
// The file layouts used here:
//   0x00  "MZ"                    DOS signature
//   0x3C  4-byte offset → "PE\0\0" (the e_lfanew pointer)
//   at that offset:
//       +0x00  "PE\0\0"
//       +0x04  20-byte COFF header  (NumberOfSections at +2, SizeOptHdr at +16)
//       +0x18  optional header       (AddressOfEntryPoint at +0x10)
//       after the optional header  = section table (40 bytes per entry)
static int heuristicScore(const std::vector<uint8_t>& d,
                          std::vector<std::string>& why) {
    // Small helpers so we don't need reinterpret_cast — PE fields are packed
    // at odd offsets and reading via structs would trigger padding surprises.
    auto u16 = [&](size_t o) {
        return uint32_t(d[o]) | (uint32_t(d[o + 1]) << 8);
    };
    auto u32 = [&](size_t o) {
        return uint32_t(d[o]) | (uint32_t(d[o + 1]) << 8)
             | (uint32_t(d[o + 2]) << 16) | (uint32_t(d[o + 3]) << 24);
    };

    // Not a PE — nothing this scorer can say about it. Return 0 silently.
    if (d.size() < 0x40 || d[0] != 'M' || d[1] != 'Z') return 0;

    int score = 0;

    // Locate the PE header.
    uint32_t peOff = u32(0x3C);
    if (peOff + 24 > d.size()) {
        why.push_back("truncated DOS header");
        return 30;                                 // suspicious but not fatal
    }
    if (!(d[peOff] == 'P' && d[peOff + 1] == 'E' &&
          d[peOff + 2] == 0 && d[peOff + 3] == 0))
        return 0;                                  // no valid PE signature

    // COFF header fields we care about.
    uint32_t numSections = u16(peOff + 6);         // at +4+2 within PE block
    uint32_t optSize     = u16(peOff + 20);        // at +4+16
    size_t   optOff      = peOff + 24;

    if (optOff + optSize > d.size()) {
        why.push_back("truncated optional header");
        return 30;
    }

    // Entry point lives at optOff+16 in both PE32 and PE32+ (the low 4 bytes
    // of the 8-byte PE32+ field are also the low 4 bytes on little-endian).
    uint32_t entry = 0;
    uint16_t magic = static_cast<uint16_t>(u16(optOff));
    if (magic == 0x10B || magic == 0x20B)
        entry = u32(optOff + 16);

    // Walk the section table: 40 bytes per entry.
    size_t secOff = optOff + optSize;
    std::vector<Section> secs;
    for (uint32_t i = 0; i < numSections; ++i) {
        size_t o = secOff + i * 40;
        if (o + 40 > d.size()) break;
        char name[9] = {};
        std::memcpy(name, &d[o], 8);               // 8-byte name, may not be NUL
        Section s;
        s.name            = name;
        s.vsize           = u32(o + 8);
        s.va              = u32(o + 12);
        s.characteristics = u32(o + 36);
        secs.push_back(s);
    }

    // Rule: an unusual number of sections. Most normal programs have 3-6.
    if (numSections > 10) {
        score += 10;
        why.push_back("many sections (" + std::to_string(numSections) + ")");
    }

    // Per-section rules.
    for (const auto& s : secs) {
        // Rule: the section name matches a known packer stub. Packed files
        // hide their real code inside compressed sections; a scanner reading
        // the file sees garbage instead of the payload.
        if (s.name == ".upx0" || s.name == ".upx1" ||
            s.name == ".aspack" || s.name == ".packed") {
            score += 25;
            why.push_back("packer section '" + s.name + "'");
        }

        // Rule: section is both writable and executable. This permits a
        // program to rewrite and run its own instructions at runtime —
        // almost always malicious, since legitimate programs separate
        // code (X, not W) from data (W, not X).
        bool exec  = (s.characteristics & 0x20000000) != 0;   // MEM_EXECUTE
        bool write = (s.characteristics & 0x80000000) != 0;   // MEM_WRITE
        if (exec && write) {
            score += 20;
            why.push_back("W+X section '" + s.name + "'");
        }
    }

    // Rule: the entry point falls outside every section. Legitimate programs
    // always have their start address inside their code section. A start
    // address outside every section is a strong sign of a tampered header.
    bool entryInside = false;
    for (const auto& s : secs)
        if (entry >= s.va && entry < s.va + std::max<uint32_t>(s.vsize, 1))
            entryInside = true;
    if (!secs.empty() && !entryInside) {
        score += 20;
        why.push_back("entry point outside sections");
    }

    return score;
}

// -----------------------------------------------------------------------------
// QUARANTINE AND LOG
// -----------------------------------------------------------------------------

// Move `file` into `qdir` and rename it with a timestamp prefix and .quar
// suffix. `out` is set to the destination path on success.
//
// NEVER deletes. If the caller made a false-positive decision, the original
// file is recoverable by renaming it back.
//
// Uses fs::rename(), which is atomic on the same filesystem. If `qdir` is
// on a different filesystem (e.g. a mounted volume), rename will fail with
// EXDEV. The demo doesn't handle that case — it just returns false.
static bool quarantineFile(const fs::path& file,
                           const fs::path& qdir,
                           std::string& out) {
    std::error_code ec;
    fs::create_directories(qdir, ec);

    std::time_t t = std::time(nullptr);
    char stamp[32];
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", std::localtime(&t));

    fs::path dest = qdir / (std::string(stamp) + "_" +
                            file.filename().string() + ".quar");

    fs::rename(file, dest, ec);
    if (ec) return false;
    out = dest.string();
    return true;
}

// Append one line to av_log.txt. Opens and closes each call — fine for demo
// volumes. A real engine would keep the handle open.
static void logLine(const std::string& line) {
    std::ofstream out("av_log.txt", std::ios::app);
    out << line << "\n";
}

// -----------------------------------------------------------------------------
// MAIN
// -----------------------------------------------------------------------------

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "usage: simple_av <scan_dir> [signatures.txt] [quarantine_dir]\n";
        return 1;
    }

    // Defaults so the simplest invocation "./simple_av folder" works.
    fs::path scanRoot = argv[1];
    fs::path dbPath   = (argc > 2) ? fs::path(argv[2]) : fs::path("signatures.txt");
    fs::path qdir     = (argc > 3) ? fs::path(argv[3]) : fs::path("quarantine");

    auto sigs = loadSignatures(dbPath);
    std::cout << "loaded " << sigs.size() << " signatures\n";

    int scanned   = 0;
    int infected  = 0;
    int suspicious = 0;

    try {
        // skip_permission_denied prevents the iterator from throwing on
        // files we cannot read (system folders, other users' homes).
        for (const auto& e : fs::recursive_directory_iterator(
                 scanRoot, fs::directory_options::skip_permission_denied)) {
            if (!e.is_regular_file()) continue;

            const fs::path& p = e.path();

            // Don't rescan files that are already in quarantine — otherwise
            // repeated runs would find them again and add more .quar suffixes.
            if (p.string().find(qdir.string()) == 0) continue;

            // Size check. file_size can throw (e.g. file was deleted between
            // iteration and size check), so use the error_code overload.
            std::error_code ec;
            if (fs::file_size(p, ec) > kMaxScanBytes || ec) continue;

            auto data = readFileBytes(p);
            if (data.empty()) continue;
            ++scanned;

            bool bad = false;
            std::string verdict;

            // First pass: exact signature match. Cheap and definitive.
            if (const Signature* hit = matchSignature(data, sigs)) {
                bad = true;
                ++infected;
                verdict = "SIGNATURE HIT: " + hit->name;
            } else {
                // Second pass: heuristic scoring (PE only).
                std::vector<std::string> why;
                int s = heuristicScore(data, why);
                if (s >= kHeuristicThreshold) {
                    bad = true;
                    ++suspicious;
                    std::string r;
                    for (auto& w : why)
                        r += (r.empty() ? "" : ", ") + w;
                    verdict = "HEURISTIC (" + std::to_string(s) + "): " + r;
                }
            }

            if (bad) {
                std::string newPath;
                bool q = quarantineFile(p, qdir, newPath);
                std::string line = p.string() + " -> " + verdict
                                 + (q ? " [quarantined: " + newPath + "]"
                                      : " [quarantine FAILED]");
                std::cout << "[!] " << line << "\n";
                logLine(line);
            }
        }
    } catch (const std::exception& ex) {
        // A single filesystem error aborts the scan. Real code would handle
        // per-file errors and keep going.
        std::cerr << "scan error: " << ex.what() << "\n";
    }

    std::string summary = "scanned=" + std::to_string(scanned)
                        + " signature_hits=" + std::to_string(infected)
                        + " heuristic_hits=" + std::to_string(suspicious);
    std::cout << summary << "\n";
    logLine(summary);
    return 0;
}