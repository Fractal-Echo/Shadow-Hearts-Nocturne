#!/usr/bin/env python3
"""Disc-free regression tests for PAL serial recognition, dynamic SH2 MWo3 overlay
window derivation, and xdelta3 patch validation.
"""
from __future__ import annotations

import os
import struct
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "scripts"))

import koudelka_prepare  # noqa: E402
import nocturne_setup  # noqa: E402
import sh2_prepare_overlays  # noqa: E402
import xdelta_patch  # noqa: E402


def test_serial_recognition() -> None:
    # NTSC-U & PAL PS2 serials
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLUS_203.47"] == "sh1"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLES_506.77"] == "sh1"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLES_508.22"] == "sh1"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLUS_210.41"] == "sh2_d1"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLES_820.30"] == "sh2_d1"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLUS_210.44"] == "sh2_d2"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLES_820.31"] == "sh2_d2"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLUS_213.26"] == "sh3"
    assert nocturne_setup.PS2_SERIAL_TO_SLOT["SLES_547.11"] == "sh3"

    # Filename fallback for CHD/CSO (including SH3 Undub / Roman numeral / short-code edge cases)
    assert nocturne_setup._guess_ps2_slot_from_filename("Shadow_Hearts_SLES-50677.chd") == "sh1"
    assert nocturne_setup._guess_ps2_slot_from_filename("Shadow Hearts (Undub).chd") == "sh1"
    assert nocturne_setup._guess_ps2_slot_from_filename("Shadow Hearts 2 (Undub) Disc 1.chd") == "sh2_d1"
    assert nocturne_setup._guess_ps2_slot_from_filename("Shadow Hearts II Disc 2.chd") == "sh2_d2"
    assert nocturne_setup._guess_ps2_slot_from_filename("SH2_SLES_820.30_ES.chd") == "sh2_d1"
    assert nocturne_setup._guess_ps2_slot_from_filename("SH2_SLES_820.31_ES.chd") == "sh2_d2"
    assert nocturne_setup._guess_ps2_slot_from_filename("Shadow Hearts 3 (Undub).chd") == "sh3"
    assert nocturne_setup._guess_ps2_slot_from_filename("Shadow Hearts III.chd") == "sh3"
    assert nocturne_setup._guess_ps2_slot_from_filename("SH3_SLES_547.11.chd") == "sh3"

    # Koudelka NTSC-U + PAL UK/ES
    assert koudelka_prepare.KOUDELKA_SERIALS["SLUS_010.51"] == 1
    assert koudelka_prepare.KOUDELKA_SERIALS["SLES_028.97"] == 1
    assert koudelka_prepare.KOUDELKA_SERIALS["SLES_328.97"] == 4
    assert koudelka_prepare.KOUDELKA_SERIALS["SLES_029.01"] == 1
    assert koudelka_prepare.KOUDELKA_SERIALS["SLES_329.01"] == 4


def _make_minimal_elf() -> bytes:
    # Minimal 32-bit little-endian ELF header with 0 phdrs / 0 shdrs
    hdr = bytearray(52)
    hdr[0:4] = b"\x7fELF"
    hdr[4] = 1  # ELFCLASS32
    hdr[5] = 1  # ELFDATA2LSB
    hdr[6] = 1  # EV_CURRENT
    struct.pack_into("<HHI", hdr, 16, 2, 8, 1)  # ET_EXEC, EM_MIPS
    struct.pack_into("<I", hdr, 28, 52)  # e_phoff
    struct.pack_into("<HHH", hdr, 40, 52, 32, 0)  # ehsize, phentsize, phnum=0
    return bytes(hdr)


def _make_mwo3_overlay(vaddr: int) -> bytes:
    blob = bytearray(0x200)
    # magic="MWo3", ov_id=1, vaddr, text_sz=0x100, data_sz=0, bss_sz=0, init_s=0, init_e=0
    struct.pack_into("<8I", blob, 0, 0x336F574D, 1, vaddr, 0x100, 0, 0, 0, 0)
    # MIPS prologue `addiu sp, sp, -0x20` (0x27BDFFE0) at offset 0x80
    struct.pack_into("<I", blob, 0x80, 0x27BDFFE0)
    return bytes(blob)


def test_sh2_pal_dynamic_overlays() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        disc1 = os.path.join(tmp, "disc1_files")
        layer0 = os.path.join(disc1, "layer0")
        game_dir = os.path.join(tmp, "game")
        os.makedirs(layer0, exist_ok=True)
        os.makedirs(game_dir, exist_ok=True)

        with open(os.path.join(disc1, "disc_manifest.tsv"), "w", encoding="utf-8") as mf:
            mf.write("# synthetic PAL SH2 disc\n")
            for fn in ("SYSTEM.CNF", "SLES_820.30", "OPENING.BIN", "FIELD.BIN", "BATTLE.BIN"):
                mf.write(f"FILE\t0\t0\t0\t{fn}\tlayer0/{fn}\n")

        with open(os.path.join(layer0, "SYSTEM.CNF"), "wb") as f:
            f.write(b"BOOT2 = cdrom0:\\SLES_820.30;1\r\nVER = 1.00\r\nVMODE = PAL\r\n")
        with open(os.path.join(layer0, "SLES_820.30"), "wb") as f:
            f.write(_make_minimal_elf())
        # Place PAL overlays at 0x00462A80 -> expected dynamic window_base = 0x00460000
        for ov in ("OPENING.BIN", "FIELD.BIN", "BATTLE.BIN"):
            with open(os.path.join(layer0, ov), "wb") as f:
                f.write(_make_mwo3_overlay(0x00462A80))

        boot_name = sh2_prepare_overlays.prepare(game_dir, disc1)
        assert boot_name == "SLES_820.30", f"Unexpected boot_name: {boot_name}"
        assert os.path.isfile(os.path.join(game_dir, "disc", "SLES_820.30"))
        ov_files = os.listdir(os.path.join(game_dir, "overlays"))
        assert ov_files and all(fn.startswith("00460000_") for fn in ov_files), f"Unexpected overlay tags: {ov_files}"
        entries = open(os.path.join(game_dir, "entries.txt"), "r", encoding="utf-8").read()
        assert ":2b00" in entries.lower(), f"Expected overlay prologue entry 0x2b00 in entries.txt, got: {entries!r}"


def test_xdelta_validation() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        fake_iso = os.path.join(tmp, "game.iso")
        fake_ppf = os.path.join(tmp, "trans.ppf")
        open(fake_iso, "wb").write(b"0" * 16)
        open(fake_ppf, "wb").write(b"PPF30")

        try:
            xdelta_patch.apply_xdelta_patch(fake_iso, fake_ppf, os.path.join(tmp, "out.iso"), ROOT)
            raise AssertionError("Expected RuntimeError for unsupported .ppf patch")
        except RuntimeError as exc:
            assert ".ppf" in str(exc).lower() and ".xdelta" in str(exc).lower()

        try:
            xdelta_patch.apply_xdelta_patch(fake_iso, os.path.join(tmp, "missing.xdelta"), os.path.join(tmp, "out.iso"), ROOT)
            raise AssertionError("Expected RuntimeError for missing patch file")
        except RuntimeError as exc:
            assert "not found" in str(exc).lower()


if __name__ == "__main__":
    test_serial_recognition()
    test_sh2_pal_dynamic_overlays()
    test_xdelta_validation()
    print("fan_translation_test: ALL PASSED")
