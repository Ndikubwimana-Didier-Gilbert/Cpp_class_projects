#ifndef LIBRARY_LIBRARY_STORAGE_H
#define LIBRARY_LIBRARY_STORAGE_H

#include <iosfwd>
#include <string>

class Library;

class LibraryStorage {
public:
    static bool load(
        const std::string& fileName,
        Library& library,
        std::ostream& messages);
    static bool save(
        const std::string& fileName,
        const Library& library,
        std::ostream& messages);
};

#endif
