#pragma once
// Disk image file codecs (design 2026-11-14-ts-floppy, section 6). Byte vectors in and out: file I/O
// belongs to the callers in tools/ and app/.
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "disk.h"

namespace ens::ts {

// Eft: a disk built from Giebler single-file images (T36, T37); encodeImage cannot write it back.
enum class ImageFormat : uint8_t { Raw, Gkh, Giebler, Hfe, Eft };

struct DecodedImage {
    std::unique_ptr<Disk> disk;
    ImageFormat format = ImageFormat::Raw;
    std::vector<uint8_t> header;  // GKH, Giebler or HFE header as read, kept for saving
};

// Decides by content (size, "TDDFI", the 0D 0A signature, "HXCPICFE"), never by name. A Giebler single-file
// image (.EFT, .EFE, .EFA) gives a new disk holding that file (eftDisk).
bool decodeImage(const std::vector<uint8_t>& file, DecodedImage& out, std::string& err);
// DECISION T36: a Giebler single-file image (.EFT; .EFE and .EFA have the same header): a 512-byte header
// ("0D 0A" text, "0D 0A 1A" at 0x2F, the file's directory entry from 0x32), then the file's blocks.
bool isEft(const std::vector<uint8_t>& file);
// A new HD disk laid out as the TS formats one, holding these EFT files in order (format Eft, no header). Fails
// (err) on a file that is not an EFT, more than 78 files or more than the disk's 3172 free blocks.
// DECISION T37: with EPS or ASR instruments (.EFE, .EFA: file type 3) the disk is laid out as theirs, up to 38
// instruments in 3176 blocks. Their other files, and the two kinds together, are refused.
bool eftDisk(const std::vector<std::vector<uint8_t>>& files, DecodedImage& out, std::string& err);
// An empty `header` makes a new one for that format and density. Unformatted tracks are written as zeros (HFE: as
// tracks with no sectors). Empty when the format cannot hold the disk: Raw, GKH and Giebler are 80 cylinders; Eft
// is never written.
std::vector<uint8_t> encodeImage(const Disk& d, ImageFormat f, const std::vector<uint8_t>& header);
// By extension only (case-insensitive): .gkh Gkh; .ede .eda .edt Giebler; .hfe Hfe; anything else Raw.
ImageFormat formatForName(const std::string& fileName);

}  // namespace ens::ts
