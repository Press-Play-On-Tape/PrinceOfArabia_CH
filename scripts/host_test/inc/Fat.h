#pragma once
// Host stand-in for CHSd's FAT reader: a file in sdcard/ is the "card" (host.cpp).
#include <stdint.h>
namespace fat {
    enum Err : int8_t { OK = 0, E_READ = -1, E_NOFS = -2, E_NOTFOUND = -12, E_FRAG = -13, E_CHAIN = -14 };
    struct Run { uint32_t lba, blocks; };
    struct File { uint32_t cluster, size; };
    int8_t mount(uint8_t *buf);
    int8_t find(const char *name, File &f, uint8_t *buf);
    int8_t folder(const char *name, File &dir, uint8_t *buf);
    int8_t match(const File &dir, const char *pattern, uint8_t skip, File &f, char *nameOut, uint8_t *buf);
    int8_t runs(const File &f, Run *out, uint8_t maxRuns, uint8_t *buf);
    bool read(const Run *run, uint32_t nRuns, uint32_t k, uint8_t *dst);
}
extern const char *hostCardRoot;      // the folder that stands in for the card's top folder (host.cpp)
