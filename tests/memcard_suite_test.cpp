#include "memcard_suite.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
namespace mc = launcher::memcard;

int g_fails = 0;

void check(bool cond, const char *label) {
    if (cond) {
        std::printf("PASS: %s\n", label);
    } else {
        std::fprintf(stderr, "FAIL: %s\n", label);
        ++g_fails;
    }
}

void write_file(const fs::path &p, const std::vector<std::uint8_t> &data) {
    fs::create_directories(p.parent_path());
    std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
    ofs.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
}

std::vector<std::uint8_t> read_file(const fs::path &p) {
    std::ifstream ifs(p, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) return {};
    const auto sz = ifs.tellg();
    std::vector<std::uint8_t> out(static_cast<std::size_t>(sz));
    ifs.seekg(0, std::ios::beg);
    if (sz > 0) ifs.read(reinterpret_cast<char *>(out.data()), sz);
    return out;
}

void test_ps1_suite(const fs::path &tmp) {
    const fs::path card = tmp / "memcard.mcr";
    const fs::path backups = tmp / "backups";

    // 1. Format & inspect empty card
    std::vector<std::uint8_t> raw;
    mc::format_ps1_card(raw);
    check(raw.size() == mc::kPs1CardBytes && raw[0] == 'M' && raw[1] == 'C', "PS1 format produces valid 128 KB card");
    write_file(card, raw);
    auto sum = mc::inspect_ps1_card(card);
    check(sum.exists && sum.valid && sum.used_blocks == 0 && sum.free_blocks == 15 && sum.slots.empty(),
          "PS1 inspect reports 0/15 used blocks on fresh card");

    // 2. Build a 2-block .mcs save with 'SC' Shift-JIS/ASCII title and import it
    std::vector<std::uint8_t> mcs(128u + 2u * mc::kPs1BlockBytes, 0x00u);
    mcs[0] = 0x51u;
    const char *fname = "BASLUS-01051KDL00001";
    std::memcpy(mcs.data() + 10u, fname, std::strlen(fname));
    mcs[128u + 0u] = 'S';
    mcs[128u + 1u] = 'C';
    const char *title = "KOUDELKA DISC 1";
    std::memcpy(mcs.data() + 128u + 4u, title, std::strlen(title));
    for (std::size_t i = 0; i < 2u * mc::kPs1BlockBytes; ++i) {
        if (i >= 68u) mcs[128u + i] = static_cast<std::uint8_t>((i * 13u + 7u) & 0xFFu);
    }
    const fs::path mcs_in = tmp / "kdl.mcs";
    write_file(mcs_in, mcs);

    std::string msg;
    int progress_calls = 0;
    bool ok = mc::import_ps1_mcs(mcs_in, card, backups,
        [&](float, const std::string &) { ++progress_calls; }, &msg);
    check(ok && progress_calls >= 3, "PS1 .mcs 2-block import succeeds with live progress callbacks");
    sum = mc::inspect_ps1_card(card);
    check(sum.valid && sum.used_blocks == 2 && sum.free_blocks == 13 && sum.slots.size() == 1 &&
          sum.slots[0].filename == fname && sum.slots[0].block_count == 2 &&
          sum.slots[0].title == "KOUDELKA DISC 1" && sum.slots[0].valid,
          "PS1 inspect decodes 2-block .mcs save, title, and XOR checksum cleanly");

    // 3. Export .mcs back and compare payload bit-for-bit
    const fs::path mcs_out = tmp / "kdl_exported.mcs";
    check(mc::export_ps1_mcs(card, sum.slots[0].start_block, mcs_out, nullptr, &msg),
          "PS1 .mcs export succeeds");
    const auto mcs_rt = read_file(mcs_out);
    check(mcs_rt.size() == mcs.size() &&
          std::memcmp(mcs_rt.data() + 128u, mcs.data() + 128u, 2u * mc::kPs1BlockBytes) == 0,
          "PS1 .mcs round-trip payload is 100% bit-exact");

    // 4. Export to DexDrive .gme and re-import into a second card
    const fs::path gme_path = tmp / "kdl.gme";
    check(mc::export_ps1_full_card(card, gme_path, nullptr, &msg), "PS1 .gme export succeeds");
    const auto gme_bytes = read_file(gme_path);
    check(gme_bytes.size() == mc::kPs1GmeHeaderBytes + mc::kPs1CardBytes &&
          std::memcmp(gme_bytes.data(), "123-456-STD", 11) == 0,
          "PS1 .gme has exact 3904-byte DexDrive header + 128 KB payload");

    const fs::path card2 = tmp / "memcard2.mcr";
    check(mc::import_ps1_full_card(gme_path, card2, backups, nullptr, &msg), "PS1 .gme import succeeds");
    check(read_file(card2) == read_file(card), "PS1 .mcr -> .gme -> .mcr round-trip is 100% bit-exact");

    // 5. Delete slot & verify free blocks return to 15 + backup was created
    check(mc::delete_ps1_slot(card, sum.slots[0].start_block, backups, &msg), "PS1 delete slot succeeds");
    sum = mc::inspect_ps1_card(card);
    check(sum.valid && sum.used_blocks == 0 && sum.free_blocks == 15 && sum.slots.empty(),
          "PS1 delete reclaims both blocks cleanly");

    int backup_cnt = 0;
    for (const auto &e : fs::directory_iterator(backups)) {
        if (e.is_regular_file()) ++backup_cnt;
    }
    check(backup_cnt >= 2, "PS1 write operations automatically created timestamped backups");
}

void test_ps2_suite(const fs::path &tmp) {
    const fs::path card = tmp / "memcard.ps2";
    const fs::path backups = tmp / "backups_ps2";

    // 1. Format & verify Hamming ECC on all 16,384 pages
    std::vector<std::uint8_t> raw;
    mc::format_ps2_card(raw);
    std::string err;
    check(raw.size() == mc::kPs2CardBytes, "PS2 format produces exact 8,650,752-byte card");
    check(mc::verify_ps2_card_ecc(raw.data(), raw.size(), &err), "PS2 formatted card passes 100% Hamming ECC verification");

    // Corrupt 2 bits in page 0 and confirm ECC rejects it
    auto bad = raw;
    bad[0] ^= 0x03u;
    check(!mc::verify_ps2_card_ecc(bad.data(), bad.size(), &err), "PS2 ECC verifier detects 2-bit corruption");

    write_file(card, raw);
    auto sum0 = mc::inspect_ps2_card(card);
    check(sum0.exists && sum0.valid && sum0.saves.empty() && sum0.free_kb == 8134u,
          "PS2 inspect reports valid empty 8 MB card (8134 KB free)");

    // 2. Create a PCSX2-style save folder with 3 files (including > 4 KB multi-cluster payload)
    const fs::path pcsx2_root = tmp / "Mcd001";
    const fs::path save_dir = pcsx2_root / "BASLUS-21041SH200001";
    std::vector<std::uint8_t> icon_sys(964u, 0xA5u);
    std::vector<std::uint8_t> save_dat(6553u);
    for (std::size_t i = 0; i < save_dat.size(); ++i) {
        save_dat[i] = static_cast<std::uint8_t>((i * 29u + 3u) & 0xFFu);
    }
    std::vector<std::uint8_t> icon_icn(2048u, 0x3Cu);
    write_file(save_dir / "icon.sys", icon_sys);
    write_file(save_dir / "sh2_slot0.bin", save_dat);
    write_file(save_dir / "icon.icn", icon_icn);

    // Import entire PCSX2 Mcd001/ root folder into memcard.ps2
    std::string msg;
    int progress_calls = 0;
    check(mc::import_ps2_folder(pcsx2_root, card, backups,
          [&](float, const std::string &) { ++progress_calls; }, &msg),
          "PS2 PCSX2 Folder Memory Card import succeeds");
    check(progress_calls >= 3, "PS2 folder import emits live progress callbacks");

    auto sum1 = mc::inspect_ps2_card(card);
    check(sum1.valid && sum1.saves.size() == 1 &&
          sum1.saves[0].dir_name == "BASLUS-21041SH200001" &&
          sum1.saves[0].file_count == 3u &&
          sum1.saves[0].total_bytes == icon_sys.size() + save_dat.size() + icon_icn.size(),
          "PS2 inspect lists imported save directory with exact file count & byte size");

    // 3. Export save to .psu, import .psu into a brand-new card, and export back to PCSX2 folder!
    const fs::path psu_path = tmp / "sh2_test.psu";
    check(mc::export_ps2_psu(card, "BASLUS-21041SH200001", psu_path, nullptr, &msg),
          "PS2 .psu export succeeds");

    const fs::path card2 = tmp / "memcard_from_psu.ps2";
    check(mc::import_ps2_psu(psu_path, card2, backups, nullptr, &msg),
          "PS2 .psu import into fresh card succeeds");
    const auto card2_bytes = read_file(card2);
    check(mc::verify_ps2_card_ecc(card2_bytes.data(), card2_bytes.size(), &err),
          "PS2 card after .psu import passes full 16,384-page Hamming ECC");

    const fs::path export_parent = tmp / "exported_pcsx2_mcd";
    check(mc::export_ps2_folder(card2, "BASLUS-21041SH200001", export_parent, nullptr, &msg),
          "PS2 export to PCSX2 folder succeeds");
    check(read_file(export_parent / "BASLUS-21041SH200001" / "icon.sys") == icon_sys &&
          read_file(export_parent / "BASLUS-21041SH200001" / "sh2_slot0.bin") == save_dat &&
          read_file(export_parent / "BASLUS-21041SH200001" / "icon.icn") == icon_icn,
          "PS2 Folder -> .ps2 -> .psu -> .ps2 -> Folder round-trip is 100% bit-exact");

    // 4. Export full .ps2 card and verify bit-for-bit equality
    const fs::path exported_ps2 = tmp / "exported_full.ps2";
    check(mc::export_ps2_full_card(card2, exported_ps2, nullptr, &msg), "PS2 full .ps2 export succeeds");
    check(read_file(exported_ps2) == card2_bytes, "PS2 full .ps2 export is bit-exact");

    // 5. Delete save directory and confirm all save clusters are reclaimed cleanly
    //    (root directory keeps its 1 KB growth cluster for reuse, matching PS2 mcman)
    check(mc::delete_ps2_save(card, "BASLUS-21041SH200001", backups, &msg), "PS2 save delete succeeds");
    auto sum_del = mc::inspect_ps2_card(card);
    check(sum_del.valid && sum_del.saves.empty() && sum_del.free_kb >= sum0.free_kb - 1u,
          "PS2 delete reclaims 100% of save clusters cleanly");
}

}  // namespace

int main() {
    const fs::path tmp = fs::temp_directory_path() / "nocturne_memcard_suite_test";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp, ec);

    test_ps1_suite(tmp);
    test_ps2_suite(tmp);

    fs::remove_all(tmp, ec);
    if (g_fails != 0) {
        std::fprintf(stderr, "%d MEMCARD SUITE TEST(S) FAILED!\n", g_fails);
        return 1;
    }
    std::printf("ALL PS1 & PS2 MEMORY CARD SUITE TESTS PASSED!\n");
    return 0;
}
