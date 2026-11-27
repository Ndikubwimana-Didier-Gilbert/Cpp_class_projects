#ifndef LIBRARY_LIBRARY_STORAGE_H
#define LIBRARY_LIBRARY_STORAGE_H

#include <iosfwd>
#include <string>

class Library;

// Reads/writes the versioned, line-oriented text database.
class LibraryStorage {
public:
    // A missing file means a new empty library; malformed files fail without
    // changing the library passed by the caller.
    static bool load(
        const std::string& fileName,
        Library& library,
        std::ostream& messages);

    // Replace the database only after the temporary file is fully written.
    static bool save(
        const std::string& fileName,
        const Library& library,
        std::ostream& messages);
};

#endif
