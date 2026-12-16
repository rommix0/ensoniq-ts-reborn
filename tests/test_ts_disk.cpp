#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "check.h"
#include "ts/disk_image.h"

using namespace ens::ts;

TEST(disk_geometry) {
    auto dd = Disk::formatted(Density::Double);
    auto hd = Disk::formatted(Density::High);
    CHECK_EQ(dd->sectorsPerTrack(), 10);
    CHECK_EQ(dd->bytes(), 819200u);
    CHECK_EQ(hd->sectorsPerTrack(), 20);
    CHECK_EQ(hd->bytes(), 1638400u);
    CHECK(dd->block(23) == dd->sector(1, 0, 3));
    CHECK(dd->sector(0, 0, 10) == nullptr);
    CHECK(hd->sector(0, 0, 19) != nullptr);
}

TEST(disk_blank_is_unformatted) {
    auto d = Disk::blank(Density::High);
    CHECK(d->sector(0, 0, 0) == nullptr);
    CHECK_EQ(d->writes(), 0u);
    d->formatTrack(0, 0, 0xE5);
    CHECK(d->sector(0, 0, 0) != nullptr);
    CHECK_EQ(d->sector(0, 0, 0)[0], 0xE5);
    CHECK_EQ(d->sector(0, 0, 19)[511], 0xE5);
    CHECK(d->sector(0, 1, 0) == nullptr);
    CHECK_EQ(d->writes(), 1u);
}

TEST(disk_copy_into_needs_same_density) {
    auto a = Disk::formatted(Density::Double);
    a->sector(3, 1, 4)[7] = 0x42;
    auto b = Disk::blank(Density::Double);
    a->formatTrack(0, 0, 0);
    CHECK(a->copyInto(*b));
    CHECK_EQ(b->sector(3, 1, 4)[7], 0x42);
    CHECK_EQ(b->writes(), a->writes());  // A119: the app's "modified" baseline after a save
    auto h = Disk::formatted(Density::High);
    h->sector(0, 0, 0)[0] = 9;
    CHECK(!a->copyInto(*h));
    CHECK_EQ(h->sector(0, 0, 0)[0], 9);
}

TEST(image_raw_sizes) {
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(std::vector<uint8_t>(819200, 0), out, err));
    CHECK(out.disk->density() == Density::Double && out.format == ImageFormat::Raw);
    CHECK(decodeImage(std::vector<uint8_t>(1638400, 0), out, err));
    CHECK(out.disk->density() == Density::High);
    CHECK(!decodeImage(std::vector<uint8_t>(819201, 0), out, err));
    CHECK(err.find("819200") != std::string::npos && err.find("1638400") != std::string::npos);
}

TEST(image_gkh_roundtrip) {
    std::vector<uint8_t> f(58 + 819200, 0);
    std::memcpy(f.data(), "TDDFI", 5);
    for (size_t i = 58; i < f.size(); ++i) f[i] = uint8_t(i * 7);
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(f, out, err));
    CHECK(out.format == ImageFormat::Gkh && out.disk->density() == Density::Double);
    CHECK_EQ(out.header.size(), 58u);
    CHECK_EQ(out.disk->sector(0, 0, 0)[1], f[59]);
    CHECK(encodeImage(*out.disk, ImageFormat::Gkh, out.header) == f);
}

TEST(image_giebler_omitted_block_written) {
    // Header with the DD bitmap: block 0 stored, every other block left out.
    std::vector<uint8_t> f(512, ' ');
    f[0] = 0x0D;
    f[1] = 0x0A;
    f[0x4E] = 0x0D;
    f[0x4F] = 0x0A;
    f[0x9D] = 0x0D;
    f[0x9E] = 0x0A;
    f[0x9F] = 0x1A;
    std::fill(f.begin() + 0xA0, f.end(), uint8_t(0));
    std::fill(f.begin() + 0xA0, f.begin() + 0xA0 + 200, uint8_t(0xFF));
    f[0xA0] = 0x7F;
    f[0x1FF] = 7;
    f.insert(f.end(), 512, 0x11);
    f.push_back(0x1A);
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(f, out, err));
    CHECK(out.format == ImageFormat::Giebler && out.disk->density() == Density::Double);
    CHECK_EQ(out.disk->block(0)[0], 0x11);
    CHECK_EQ(out.disk->block(5)[0], 0);
    std::memset(out.disk->block(5), 0x55, 512);
    DecodedImage back;
    CHECK(decodeImage(encodeImage(*out.disk, ImageFormat::Giebler, out.header), back, err));
    CHECK_EQ(back.disk->block(5)[100], 0x55);
    CHECK_EQ(back.disk->block(0)[0], 0x11);
    CHECK_EQ(back.disk->block(6)[0], 0);
    // A new header (no kept one) also round-trips, for both densities.
    auto hd = Disk::formatted(Density::High);
    hd->block(3199)[511] = 0x99;
    DecodedImage hb;
    CHECK(decodeImage(encodeImage(*hd, ImageFormat::Giebler, {}), hb, err));
    CHECK(hb.disk->density() == Density::High);
    CHECK_EQ(hb.disk->block(3199)[511], 0x99);
}

namespace {
// A valid DD Giebler file with one stored block, for the negative tests.
std::vector<uint8_t> goodGiebler() {
    std::vector<uint8_t> f(512, ' ');
    f[0] = 0x0D; f[1] = 0x0A; f[0x4E] = 0x0D; f[0x4F] = 0x0A;
    f[0x9D] = 0x0D; f[0x9E] = 0x0A; f[0x9F] = 0x1A;
    std::fill(f.begin() + 0xA0, f.begin() + 0xA0 + 200, uint8_t(0xFF));
    f[0xA0] = 0x7F;
    f[0x1FF] = 7;
    f.insert(f.end(), 512, 0x11);
    f.push_back(0x1A);
    return f;
}
}  // namespace

TEST(image_giebler_refuses_damaged_files) {
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(goodGiebler(), out, err));
    // A text file that happens to start with CRLF.
    std::vector<uint8_t> text(2000, 'a');
    text[0] = 0x0D;
    text[1] = 0x0A;
    CHECK(!decodeImage(text, out, err));
    auto f = goodGiebler();
    f.resize(512);
    CHECK(!decodeImage(f, out, err));  // header only, no trailing 1A
    f = goodGiebler();
    f.resize(100);
    CHECK(!decodeImage(f, out, err));  // header cut short
    f = goodGiebler();
    f[0xA1] = 0x7F;  // bitmap now lists two blocks, the file holds one
    CHECK(!decodeImage(f, out, err));
    // T21: a file cut short says so with both counts (issue #14's BACK01.EDT: 1059 listed, 659 held).
    CHECK_EQ(err, std::string("damaged Giebler file: cut short, the bitmap lists 2 blocks and the file holds 1"));
    f = goodGiebler();
    f.erase(f.end() - 100, f.end());  // truncated body
    CHECK(!decodeImage(f, out, err));
    f = goodGiebler();
    f.push_back(0);  // trailing bytes
    CHECK(!decodeImage(f, out, err));
    f = goodGiebler();
    f[0x4E] = 0;  // marker bytes missing
    CHECK(!decodeImage(f, out, err));
    f = goodGiebler();
    f[0x9F] = 0;
    CHECK(!decodeImage(f, out, err));
}

TEST(image_gkh_fresh_header_bytes) {
    // T21: the header of a new .gkh file, from the real 58-byte layout; only 0x18 and 0x1E..0x21 differ by density.
    static const uint8_t dd[58] = {
        'T', 'D', 'D', 'F', 'I', 0x01, 0x05, 0x00, 0x01, 0x04, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x00, 0x00, 0x0A, 0x05, 0x50, 0x00, 0x02, 0x00, 0x0A, 0x00, 0x00, 0x02, 0x0B, 0x0B, 0x00, 0x80,
        0x0C, 0x00, 0x3A, 0x00, 0x00, 0x00, 0x15, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x14, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    std::vector<uint8_t> want(dd, dd + 58);
    auto head = [](Density d) {
        auto g = encodeImage(*Disk::formatted(d), ImageFormat::Gkh, {});
        return std::vector<uint8_t>(g.begin(), g.begin() + 58);
    };
    CHECK(head(Density::Double) == want);
    want[0x18] = 0x14;
    want[0x1E] = 0x00; want[0x1F] = 0x00; want[0x20] = 0x19; want[0x21] = 0x00;
    CHECK(head(Density::High) == want);
    // And the result decodes as a GKH file.
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(encodeImage(*Disk::formatted(Density::High), ImageFormat::Gkh, {}), out, err));
    CHECK(out.format == ImageFormat::Gkh && out.disk->density() == Density::High);
}

TEST(image_format_for_name) {
    CHECK(formatForName("a.GKH") == ImageFormat::Gkh);
    CHECK(formatForName("b.eda") == ImageFormat::Giebler);
    CHECK(formatForName("c.edt") == ImageFormat::Giebler);
    CHECK(formatForName("x.EDE") == ImageFormat::Giebler);
    CHECK(formatForName("d.img") == ImageFormat::Raw);
    CHECK(formatForName("e") == ImageFormat::Raw);
    CHECK(formatForName("f.HFE") == ImageFormat::Hfe);
}

namespace {
bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}
bool sameSectors(const Disk& a, const Disk& b) {
    if (a.cylinders() != b.cylinders() || a.density() != b.density()) return false;
    for (int c = 0; c < a.cylinders(); ++c)
        for (int h = 0; h < Disk::kHeads; ++h) {
            if (a.trackFormatted(c, h) != b.trackFormatted(c, h)) return false;
            for (int s = 0; s < a.sectorsPerTrack() && a.trackFormatted(c, h); ++s)
                if (std::memcmp(a.sector(c, h, s), b.sector(c, h, s), Disk::kSectorBytes) != 0) return false;
        }
    return true;
}
}  // namespace

TEST(image_user_files) {
    const std::string dir = ENS_DISK_DIR;
    std::vector<uint8_t> probe;
    if (dir.empty() || !readFile(dir + "/Tools/ede109/EPSBLANK.EDE", probe)) {
        std::printf("  skip: disk images not found\n");
        return;
    }
    struct Pair { const char* a; const char* b; Density d; };
    const Pair pairs[] = {
        {"/EPS & EPS-16/Factory Sounds/Ensoniq EPS16 Factory Floppy Archive (15 disks, fixed) [IMG & GKH]/"
         "Ensoniq EPS16 Factory Floppy Archive (15 disks) [IMG & GKH]/GKH/ED-001.GKH",
         "/EPS & EPS-16/Factory Sounds/Ensoniq EPS16 Factory Floppy Archive (15 disks, fixed) [IMG & GKH]/"
         "Ensoniq EPS16 Factory Floppy Archive (15 disks) [IMG & GKH]/IMG/ED-001.IMG",
         Density::Double},
        {"/ASR-10/Factory Sounds/Ensoniq ASR10 - Essential Sound Disks (Factory Library) [IMG, GKH, & EDA]/AD-001.GKH",
         "/ASR-10/Factory Sounds/Ensoniq ASR10 - Essential Sound Disks (Factory Library) [IMG, GKH, & EDA]/AD-001.img",
         Density::High},
    };
    for (const Pair& p : pairs) {
        std::vector<uint8_t> fa, fb;
        CHECK(readFile(dir + p.a, fa));
        CHECK(readFile(dir + p.b, fb));
        DecodedImage da, db;
        std::string err;
        CHECK(decodeImage(fa, da, err));
        CHECK(decodeImage(fb, db, err));
        CHECK(da.format == ImageFormat::Gkh && db.format == ImageFormat::Raw);
        CHECK(da.disk->density() == p.d && db.disk->density() == p.d);
        CHECK(sameSectors(*da.disk, *db.disk));
        // A fresh header matches the real file's (T21).
        const auto fresh = encodeImage(*da.disk, ImageFormat::Gkh, {});
        CHECK(std::equal(fresh.begin(), fresh.begin() + 58, fa.begin()));
    }
    struct Blank { const char* name; Density d; };
    const Blank blanks[] = {{"EPSBLANK.EDE", Density::Double}, {"ASRBLANK.EDA", Density::High},
                            {"TS-DD.EDT", Density::Double}, {"TS-HD.EDT", Density::High}};
    for (const Blank& b : blanks) {
        std::vector<uint8_t> f;
        CHECK(readFile(dir + "/Tools/ede109/" + b.name, f));
        DecodedImage d;
        std::string err;
        CHECK(decodeImage(f, d, err));
        CHECK(d.format == ImageFormat::Giebler && d.disk->density() == b.d);
        CHECK(encodeImage(*d.disk, ImageFormat::Giebler, d.header) == f);
    }
}

TEST(disk_marks_reads) {
    auto a = Disk::formatted(Density::Double);
    a->noteRead(5);
    a->noteRead(5);
    CHECK_EQ(a->reads(), 1u);
    CHECK(a->wasRead(5));
    CHECK(!a->wasRead(6));
    auto b = Disk::blank(Density::Double);
    CHECK(a->copyInto(*b));
    CHECK_EQ(b->reads(), 1u);
    CHECK(b->wasRead(5));
    CHECK(!b->wasRead(6));
    b->clearReads();
    CHECK_EQ(b->reads(), 0u);
    CHECK(!b->wasRead(5));
    CHECK(a->wasRead(5));
}

// DECISION T30: a disk may have more cylinders than 80 (an HxC "super disk"); the block order runs on past 80.
TEST(disk_more_cylinders) {
    auto d = Disk::formatted(Density::High, 255);
    CHECK_EQ(d->cylinders(), 255);
    CHECK_EQ(d->bytes(), size_t(255) * 2 * 20 * 512);
    CHECK(d->sector(254, 1, 19) != nullptr);
    CHECK(d->sector(255, 0, 0) == nullptr);
    CHECK(d->block(10199) == d->sector(254, 1, 19));
    auto small = Disk::blank(Density::High);
    CHECK_EQ(small->cylinders(), 80);
    CHECK(!d->copyInto(*small));  // the cylinders must agree, as the density
    auto same = Disk::blank(Density::High, 255);
    CHECK(d->copyInto(*same));
}

// DECISION T30: HFE (HxC v1, MFM) written and read back: same density, cylinders, formatted tracks and sectors.
TEST(image_hfe_roundtrip) {
    for (const auto& [den, cyls] : {std::pair{Density::Double, 80}, std::pair{Density::High, 255}}) {
        auto d = Disk::formatted(den, cyls);
        const int blocks = cyls * 2 * d->sectorsPerTrack();
        for (int n = 0; n < blocks; ++n)
            for (int i = 0; i < Disk::kSectorBytes; ++i) d->block(n)[i] = uint8_t(n * 7 + i);
        const auto file = encodeImage(*d, ImageFormat::Hfe, {});
        CHECK(file.size() > 512 && std::memcmp(file.data(), "HXCPICFE", 8) == 0);
        DecodedImage back;
        std::string err;
        CHECK(decodeImage(file, back, err));
        CHECK(back.format == ImageFormat::Hfe);
        CHECK(back.disk && sameSectors(*d, *back.disk));
        CHECK(encodeImage(*back.disk, ImageFormat::Hfe, back.header) == file);
    }
    auto b = Disk::blank(Density::Double);
    b->formatTrack(0, 0, 0xE5);
    DecodedImage back;
    std::string err;
    CHECK(decodeImage(encodeImage(*b, ImageFormat::Hfe, {}), back, err));
    CHECK(back.disk && back.disk->trackFormatted(0, 0) && !back.disk->trackFormatted(0, 1));
    CHECK(back.disk && back.disk->sector(0, 0, 9)[511] == 0xE5);
}

// DECISION T30: the track list (4 bytes a track from block 1) takes as many blocks as it needs, and the track data
// follows it: a 255-cylinder disk's list runs into block 2, and its track 0 holds the same cells as an 80-cylinder one.
TEST(image_hfe_track_list_clear_of_tracks) {
    std::vector<uint8_t> files[2];
    for (int k = 0; k < 2; ++k) {
        auto d = Disk::formatted(Density::High, k == 0 ? 80 : 255);
        for (int n = 0; n < 2 * d->sectorsPerTrack(); ++n)  // cylinder 0, both heads
            for (int i = 0; i < Disk::kSectorBytes; ++i) d->block(n)[i] = uint8_t(n * 7 + i);
        files[k] = encodeImage(*d, ImageFormat::Hfe, {});
    }
    const auto track0 = [](const std::vector<uint8_t>& f) { return size_t(f[512] | f[513] << 8) * 512; };
    const size_t trackBytes = (2 * 12500 + 255) / 256 * 512;  // both sides of an HD track
    CHECK(track0(files[1]) >= 512 + 4 * 255);
    CHECK(track0(files[1]) + trackBytes <= files[1].size());
    CHECK(std::memcmp(&files[1][track0(files[1])], &files[0][track0(files[0])], trackBytes) == 0);
}

// DECISION T30: a bad ID field CRC refuses the file, as a bad data CRC does (not a sector left as zeros).
TEST(image_hfe_bad_id_crc_refused) {
    auto d = Disk::formatted(Density::Double);
    std::memset(d->block(0), 0x55, Disk::kSectorBytes);
    auto f = encodeImage(*d, ImageFormat::Hfe, {});
    const size_t t0 = size_t(f[512] | f[513] << 8) * 512;
    const size_t cell = 2 * 167;  // side 0, data byte 167: inside sector 0's ID field (C H R N)
    f[t0 + (cell / 256) * 512 + cell % 256] ^= 0x02;
    DecodedImage out;
    std::string err;
    CHECK(!decodeImage(f, out, err));
    CHECK(err.find("cylinder 0, head 0") != std::string::npos);
}

// DECISION T30: only HFE v1 with MFM is read; others are named in the error.
TEST(image_hfe_refuses_other_kinds) {
    auto file = encodeImage(*Disk::formatted(Density::Double), ImageFormat::Hfe, {});
    DecodedImage out;
    std::string err;
    file[11] = 2;  // track encoding: Amiga MFM
    CHECK(!decodeImage(file, out, err));
    CHECK(err.find("HFE") != std::string::npos);
    std::memcpy(file.data(), "HXCHFEV3", 8);
    CHECK(!decodeImage(file, out, err));
    CHECK(err.find("HFE") != std::string::npos);
    file.resize(300);
    std::memcpy(file.data(), "HXCPICFE", 8);
    CHECK(!decodeImage(file, out, err));
}

// DECISION T30: the user's HxC files hold the same sectors as the same disks in GKH and IMG form. 84-track
// files with blank tracks 80-83 are 80-cylinder disks.
TEST(image_hfe_user_files) {
    const std::string dir = ENS_DISK_DIR;
    std::vector<uint8_t> probe;
    const std::string eps = dir + "/EPS & EPS-16/Factory Sounds";
    if (dir.empty() || !readFile(eps + "/EPS-orchestral/Orchestral/ORCH1.GKH", probe)) {
        std::printf("  skip: disk images not found\n");
        return;
    }
    const std::string ed = "/Ensoniq EPS16 Factory Floppy Archive (15 disks, fixed) [IMG & GKH]/"
                           "Ensoniq EPS16 Factory Floppy Archive (15 disks) [IMG & GKH]/IMG/ED-001.IMG";
    struct Pair { std::string hfe, other; };
    const Pair pairs[] = {
        {eps + "/EPS-orchestral/Orchestral/HFE/ORCH1_GKH.hfe", eps + "/EPS-orchestral/Orchestral/ORCH1.GKH"},
        {eps + "/Ensoniq EPS16 Factory Floppy Archive (for ASR10) [HxC type HFE]/ED-001_ASR10.hfe", eps + ed},
    };
    for (const Pair& p : pairs) {
        std::vector<uint8_t> fa, fb;
        CHECK(readFile(p.hfe, fa));
        CHECK(readFile(p.other, fb));
        DecodedImage da, db;
        std::string err;
        CHECK(decodeImage(fa, da, err));
        CHECK(decodeImage(fb, db, err));
        CHECK(da.format == ImageFormat::Hfe);
        CHECK(da.disk && db.disk && sameSectors(*da.disk, *db.disk));
    }
    std::vector<uint8_t> f84;
    CHECK(readFile(eps + "/EPS-Percussion/DrumSets/HFE/DRMSET01_GKH.hfe", f84));
    CHECK(f84.size() > 9 && f84[9] == 84);
    DecodedImage d84;
    std::string err;
    CHECK(decodeImage(f84, d84, err));
    CHECK(d84.disk && d84.disk->cylinders() == 80 && d84.disk->density() == Density::Double);
}

namespace {

// An EFT as Giebler's tools write one (T36): the header of SONO_2.EFT (a TS-10 1-SEQUENCE file, misc/EFT support)
// with the name, type, type-dependent byte and size given, then `blocks` blocks each filled with its own number.
std::vector<uint8_t> eft(const char* name, uint8_t type, uint8_t info, uint16_t blocks, uint32_t bytes) {
    std::vector<uint8_t> f(512u * (1u + blocks), 0);
    const char text[] = "\r\nTS-10 File:   ";
    std::memcpy(f.data(), text, sizeof text - 1);
    std::memset(&f[0x12], ' ', 11);
    std::memcpy(&f[0x12], name, std::strlen(name));
    std::memcpy(&f[0x1E], "    1 Sequence   \r\n\x1a", 20);
    f[0x32] = type;
    f[0x33] = info;
    f[0x34] = f[0x36] = uint8_t(blocks >> 8);
    f[0x35] = f[0x37] = uint8_t(blocks);
    f[0x38] = 0x05;  // where it was on its disk: not used
    f[0x39] = 0x6A;
    f[0x3D] = uint8_t(bytes >> 16);
    f[0x3E] = uint8_t(bytes >> 8);
    f[0x3F] = uint8_t(bytes);
    for (uint16_t b = 0; b < blocks; ++b) std::fill_n(&f[512u * (1u + b)], 512, uint8_t(b + 1));
    return f;
}

uint32_t be(const uint8_t* p, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i) v = v << 8 | p[i];
    return v;
}

uint32_t fat(const Disk& d, int block) { return be(d.block(5 + block / 170) + (block % 170) * 3, 3); }

}  // namespace

// T36: one EFT gives an HD disk laid out as the TS formats one (TSD-1004's blocks 1-27), the file in sub-directory 1
// from block 28 with its directory entry from the header, the FAT chained and the free count reduced.
TEST(eft_file_becomes_a_ts_disk) {
    const auto f = eft("  SONO 2", 0x29, 0x00, 16, 7632);
    CHECK(isEft(f));
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(f, out, err));
    CHECK(out.format == ImageFormat::Eft && out.header.empty());
    if (!out.disk) return;
    const Disk& d = *out.disk;
    CHECK(d.density() == Density::High);
    const uint8_t id[] = {0x00, 0x80, 0x01, 0x00, 0x00, 0x14, 0x00, 0x02, 0x00, 0x50, 0x00, 0x00, 0x02, 0x00,
                          0x00, 0x00, 0x0C, 0x80, 0x1E, 0x02};
    CHECK(std::memcmp(d.block(1), id, sizeof id) == 0);
    CHECK(std::memcmp(d.block(1) + 30, "\xFFSONO 2 ID", 10) == 0);
    CHECK(std::memcmp(d.block(1) + 40, d.block(1), 40) == 0);
    CHECK_EQ(be(d.block(2), 4), 3200u - 28u - 16u);
    CHECK(d.block(2)[9] == 2 && std::memcmp(d.block(2) + 28, "OS", 2) == 0);
    CHECK(d.block(3)[1] == 0 && d.block(3)[27] == 2 && std::memcmp(d.block(3) + 28, "sub direct 1", 12) == 0);
    CHECK_EQ(be(d.block(3) + 26 + 18, 4), 24u);
    CHECK(d.block(3)[53] == 2 && std::memcmp(d.block(3) + 54, "sub direct 2", 12) == 0);
    CHECK_EQ(be(d.block(3) + 52 + 18, 4), 26u);
    for (int b : {4, 25, 27}) CHECK(std::memcmp(d.block(b) + 510, "DR", 2) == 0);
    for (int b = 5; b <= 23; ++b) CHECK(std::memcmp(d.block(b) + 510, "FB", 2) == 0);
    for (int b = 0; b < 28; ++b) CHECK_EQ(fat(d, b), 1u);
    for (int b = 28; b < 43; ++b) CHECK_EQ(fat(d, b), uint32_t(b + 1));
    CHECK_EQ(fat(d, 43), 1u);
    CHECK_EQ(fat(d, 44), 0u);
    const uint8_t* e = d.block(24);
    CHECK(e[0] == 0 && e[1] == 0x29 && std::memcmp(e + 2, "  SONO 2   \0", 12) == 0);
    CHECK_EQ(be(e + 14, 2), 16u);
    CHECK_EQ(be(e + 16, 2), 16u);
    CHECK_EQ(be(e + 18, 4), 28u);
    CHECK_EQ(e[22], 0);
    CHECK_EQ(be(e + 23, 3), 7632u);
    CHECK(e[26 + 1] == 0);  // one file only
    CHECK(d.block(28)[0] == 1 && d.block(43)[511] == 16);
    CHECK(encodeImage(d, ImageFormat::Eft, {}).empty());
}

// T36: several EFTs on one disk, in order, numbered within their type, the 40th in sub-directory 2; a file that is
// not an EFT, or more than an HD disk holds, is refused.
TEST(eft_files_share_a_disk) {
    std::vector<std::vector<uint8_t>> files;
    files.push_back(eft("SEQS", 0x2B, 0x20, 3, 1500));
    for (int i = 0; i < 39; ++i) files.push_back(eft("PRESETS", 0x27, 0x00, 1, 400));
    DecodedImage out;
    std::string err;
    CHECK(eftDisk(files, out, err));
    if (!out.disk) return;
    const Disk& d = *out.disk;
    const uint8_t* e = d.block(24);
    CHECK(e[0] == 0x20 && e[1] == 0x2B && e[22] == 0 && be(e + 18, 4) == 28u);
    CHECK(e[26 + 1] == 0x27 && e[26 + 22] == 0 && be(e + 26 + 18, 4) == 31u);
    CHECK(e[38 * 26 + 1] == 0x27 && e[38 * 26 + 22] == 37);
    const uint8_t* e2 = d.block(26);
    CHECK(e2[1] == 0x27 && e2[22] == 38 && be(e2 + 18, 4) == 31u + 38u);
    CHECK_EQ(be(d.block(2), 4), 3200u - 28u - 3u - 39u);
    CHECK_EQ(fat(d, 30), 1u);
    CHECK(d.block(31)[0] == 1);

    files.push_back(std::vector<uint8_t>(1024, 0));
    CHECK(!eftDisk(files, out, err) && err.find("file 41") != std::string::npos);
    CHECK(!eftDisk({eft("BIG", 0x25, 0, 3000, 0), eft("BIG2", 0x25, 0, 200, 0)}, out, err));
    CHECK(err.find("3172") != std::string::npos);
    auto cut = eft("CUT", 0x29, 0, 4, 100);
    cut.pop_back();
    CHECK(!isEft(cut));
}

namespace {

// An EFE as Giebler's tools write one (T37): the header of "FUNK KIT" (EPS-song, under ENS_DISK_DIR), whose last
// eight bytes are zero, with the 12-character name, type and size given. The old first block (0x38) is not used.
std::vector<uint8_t> efe(const char* name, uint8_t type, uint16_t blocks, uint8_t fill = 1) {
    std::vector<uint8_t> f(512u * (1u + blocks), fill);
    std::fill_n(f.begin(), 512, uint8_t(0));
    std::memcpy(f.data(), "\r\nEps File:       ", 18);
    std::memset(&f[0x12], ' ', 29);
    std::memcpy(&f[0x12], name, std::strlen(name));
    std::memcpy(&f[0x1E], "Instr", 5);
    std::memcpy(&f[0x2F], "\r\n\x1a", 3);
    f[0x32] = type;
    f[0x34] = f[0x36] = uint8_t(blocks >> 8);
    f[0x35] = f[0x37] = uint8_t(blocks);
    f[0x38] = 0x01;
    f[0x39] = 0xF7;
    return f;
}

std::string label(const Disk& d) { return std::string(d.block(1) + 31, d.block(1) + 38); }

}  // namespace

// T37: one EFE gives an HD disk laid out as an EPS or ASR one (AD-001's blocks 1-23): no sub-directories, 0 at byte 9
// of the OS block, the instrument in the main directory with all 12 characters of its name, its blocks from 24.
TEST(efe_file_becomes_an_eps_disk) {
    DecodedImage out;
    std::string err;
    CHECK(decodeImage(efe("ROCKINGUITAR", 3, 400), out, err));
    CHECK(out.format == ImageFormat::Eft && out.header.empty());
    if (!out.disk) return;
    const Disk& d = *out.disk;
    CHECK(d.density() == Density::High);
    CHECK(std::memcmp(d.block(1) + 38, "ID", 2) == 0);
    CHECK_EQ(be(d.block(2), 4), 3200u - 24u - 400u);
    CHECK(d.block(2)[9] == 0 && std::memcmp(d.block(2) + 28, "OS", 2) == 0);
    const uint8_t* e = d.block(3);
    for (int i = 0; i < 26; ++i) CHECK_EQ(e[i], 0);  // entry 0 is empty on their disks
    e += 26;
    CHECK(e[0] == 0 && e[1] == 3 && std::memcmp(e + 2, "ROCKINGUITAR", 12) == 0);
    CHECK_EQ(be(e + 14, 2), 400u);
    CHECK_EQ(be(e + 16, 2), 400u);
    CHECK_EQ(be(e + 18, 4), 24u);
    CHECK_EQ(be(e + 22, 4), 0u);
    CHECK_EQ(e[26 + 1], 0);  // one file only
    CHECK(std::memcmp(d.block(4) + 510, "DR", 2) == 0);
    for (int b = 0; b < 24; ++b) CHECK_EQ(fat(d, b), 1u);
    for (int b = 24; b < 423; ++b) CHECK_EQ(fat(d, b), uint32_t(b + 1));
    CHECK_EQ(fat(d, 423), 1u);
    CHECK_EQ(fat(d, 424), 0u);
    CHECK(d.block(24)[0] == 1 && d.block(423)[511] == 1 && d.block(424)[0] == 0);
}

// T37: the 38 entries after the empty one, the last in the directory's second block; a 39th file is refused.
TEST(efe_files_share_a_disk) {
    std::vector<std::vector<uint8_t>> files;
    for (int i = 0; i < 38; ++i) files.push_back(efe("KIT", 3, 2, uint8_t(i + 1)));
    DecodedImage out;
    std::string err;
    CHECK(eftDisk(files, out, err));
    if (!out.disk) return;
    const Disk& d = *out.disk;
    std::vector<uint8_t> dir(d.block(3), d.block(3) + 512);
    dir.insert(dir.end(), d.block(4), d.block(4) + 512);
    CHECK(dir[38 * 26 + 1] == 3 && be(&dir[38 * 26 + 18], 4) == 24u + 37u * 2u);
    CHECK(d.block(24 + 37 * 2)[0] == 38);
    files.push_back(efe("KIT", 3, 2));
    CHECK(!eftDisk(files, out, err) && err.find("38") != std::string::npos);
}

// T37: refused, with the reason: an EPS song, bank, sequence or ASR-10 OS file (the TS lists only instruments), an
// EPS file together with a TS one, and an instrument larger than an HD disk (the 808 of EFE2WAV's samples).
TEST(efe_files_the_ts_cannot_load_are_refused) {
    DecodedImage out;
    std::string err;
    for (int type : {1, 4, 5, 6, 7, 9, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1E, 0x20}) {
        CHECK(!decodeImage(efe("SONG", uint8_t(type), 9), out, err) && err.find("instrument") != std::string::npos);
        CHECK(out.disk == nullptr);
    }
    CHECK(!eftDisk({efe("KIT", 3, 2), efe("SONG", 6, 9)}, out, err) && err.find("file 2") != std::string::npos);
    CHECK(!eftDisk({efe("KIT", 3, 2), eft("SEQ", 0x29, 0, 3, 900)}, out, err) && err.find(".EFT") != std::string::npos);
    CHECK(!eftDisk({eft("SEQ", 0x29, 0, 3, 900), efe("KIT", 3, 2)}, out, err) && err.find(".EFT") != std::string::npos);
    CHECK(decodeImage(efe("FULL", 3, 3176), out, err));
    CHECK(!decodeImage(efe("808", 3, 5363), out, err) && err.find("3176") != std::string::npos);
}

// T37: two instruments whose names start alike get disks with different labels, and one file always the same label:
// the OS asks for a disk by its label and the media record keys on it (A131).
TEST(efe_disks_have_their_own_labels) {
    DecodedImage a, b, again, c;
    std::string err;
    CHECK(decodeImage(efe("MATRIX BASS", 3, 2), a, err) && decodeImage(efe("MATRIX STR", 3, 2), b, err));
    CHECK(decodeImage(efe("MATRIX BASS", 3, 2), again, err));
    CHECK(decodeImage(efe("MATRIX BASS", 3, 2, 7), c, err));  // the same name, other samples
    if (!a.disk || !b.disk || !again.disk || !c.disk) return;
    CHECK(label(*a.disk).substr(0, 4) == "MATR" && label(*a.disk) == label(*again.disk));
    CHECK(label(*a.disk) != label(*b.disk) && label(*a.disk) != label(*c.disk));
}
