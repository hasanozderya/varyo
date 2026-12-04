#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

extern bool failStorage;
extern bool failReadback;
extern std::map<std::string, std::vector<uint8_t>> fakeNvs;

class Preferences {
  public:
    bool begin(const char* name, bool) {
        namespace_ = name;
        return true;
    }

    void end() {}

    bool isKey(const char* key) {
        return fakeNvs.find(storageKey(key)) != fakeNvs.end();
    }

    bool remove(const char* key) {
        if (failStorage)
            return false;
        return fakeNvs.erase(storageKey(key)) != 0;
    }

    size_t getBytesLength(const char* key) {
        const auto it = fakeNvs.find(storageKey(key));
        return it == fakeNvs.end() ? 0 : it->second.size();
    }

    size_t getBytes(const char* key, void* destination, size_t size) {
        if (failReadback)
            return 0;
        const auto it = fakeNvs.find(storageKey(key));
        if (it == fakeNvs.end() || it->second.size() != size)
            return 0;
        std::memcpy(destination, it->second.data(), size);
        return size;
    }

    size_t putBytes(const char* key, const void* source, size_t size) {
        if (failStorage)
            return 0;
        const auto* first = static_cast<const uint8_t*>(source);
        fakeNvs[storageKey(key)] = std::vector<uint8_t>(first, first + size);
        return size;
    }

  private:
    std::string storageKey(const char* key) const {
        return namespace_ + "/" + key;
    }

    std::string namespace_;
};
