#pragma once
// Reserved scenery slots for the 2026-12-21 Maine prop packs.
// Extend shorter lists without shifting existing art or prototype IDs.
#include "db.h"
#include "memory.h"

#include <cstring>

namespace maine::maine32_list {
constexpr int kArtBase = 2443;
constexpr int kArtCount = 96;
constexpr int kProtoBase = 2523;
constexpr int kProtoCount = 96;

inline int readLines(const char* path, char lines[][16], int cap) {
    fallout::File* stream = fallout::fileOpen(path, "rt");
    if (stream == nullptr) return -1;
    int count = 0;
    char string[200];
    while (count < cap && fallout::fileReadString(string, sizeof(string), stream)) {
        char* brk = strpbrk(string, " ,;\r\t\n");
        if (brk != nullptr) *brk = '\0';
        if (string[0] == '\0' || std::strlen(string) > 12) {
            fallout::fileClose(stream);
            return -1;
        }
        std::strncpy(lines[count], string, 12);
        lines[count][12] = '\0';
        ++count;
    }
    int extra = fallout::fileReadString(string, sizeof(string), stream) ? 1 : 0;
    fallout::fileClose(stream);
    return extra ? -1 : count;
}

inline void extendSceneryArt(char*& names, int& count) {
    if (names == nullptr || count > kArtBase) return;
    char lines[kArtCount][16];
    if (readLines("art\\scenery\\maine32.lst", lines, kArtCount) != kArtCount) return;
    char* grown = static_cast<char*>(fallout::internal_realloc(names, static_cast<size_t>(13) * (kArtBase + kArtCount)));
    if (grown == nullptr) return;
    names = grown;
    for (int i = count; i < kArtBase; ++i) {
        std::memset(names + 13 * i, 0, 13);
        std::memcpy(names + 13 * i, "reserved.frm", 12);
    }
    for (int i = 0; i < kArtCount; ++i) {
        std::strncpy(names + 13 * (kArtBase + i), lines[i], 12);
        names[13 * (kArtBase + i) + 12] = '\0';
    }
    count = kArtBase + kArtCount;
}

inline int blueberryPieArtIndex = -1;

inline void extendInventoryArt(char*& names, int& count) {
    blueberryPieArtIndex = -1;
    if (names == nullptr) return;

    // The companion registry identifies the dressed data. Older installs
    // continue to use their existing inventory list and item prototypes.
    char scenery[kArtCount][16];
    if (readLines("art\\scenery\\maine32.lst", scenery, kArtCount) != kArtCount) return;
    constexpr const char* icons[] = {
        "mi_aidtn.frm",
        "mi_ammo3.frm",
        "mi_batry.frm",
        "mi_bbpie.frm",
        "mi_beani.frm",
        "mi_boots.frm",
        "mi_cantn.frm",
        "mi_chowd.frm",
        "mi_cmpas.frm",
        "mi_donut.frm",
        "mi_dtape.frm",
        "mi_felax.frm",
        "mi_flanl.frm",
        "mi_jerky.frm",
        "mi_knife.frm",
        "mi_lantr.frm",
        "mi_lobst.frm",
        "mi_revlv.frm",
        "mi_rifle.frm",
        "mi_scrap.frm",
        "mi_shell.frm",
        "mi_shotg.frm",
        "mi_slick.frm",
        "mi_spark.frm",
        "mi_syrup.frm",
        "mi_tackl.frm",
        "mi_therm.frm",
        "mi_troll.frm",
        "mi_wcoat.frm",
        "mi_whopi.frm",
    };
    constexpr int maxNew = sizeof(icons) / sizeof(icons[0]);
    if (count > 4096 - maxNew) return;
    char* grown = static_cast<char*>(fallout::internal_realloc(names, 13 * (count + maxNew)));
    if (grown == nullptr) return;
    names = grown;
    for (const char* icon : icons) {
        int slot = 0;
        while (slot < count && std::strcmp(names + 13 * slot, icon) != 0) ++slot;
        if (slot == count) {
            std::strcpy(names + 13 * count, icon);
            ++count;
        }
        if (std::strcmp(icon, "mi_bbpie.frm") == 0) blueberryPieArtIndex = slot;
    }
}

inline bool sceneryProtoName(int id, char* out, size_t outSize) {
    if (out == nullptr || id < kProtoBase || id >= kProtoBase + kProtoCount) return false;
    char lines[kProtoCount][16];
    if (readLines("proto\\scenery\\maine32.lst", lines, kProtoCount) != kProtoCount) return false;
    const char* name = lines[id - kProtoBase];
    if (std::strlen(name) + 1 > outSize) return false;
    std::strcpy(out, name);
    return true;
}

inline int extraSceneryProtos(int stockNextId) {
    if (stockNextId > kProtoBase) return 0;
    char lines[kProtoCount][16];
    return readLines("proto\\scenery\\maine32.lst", lines, kProtoCount) == kProtoCount ? kProtoBase + kProtoCount - stockNextId : 0;
}
}
