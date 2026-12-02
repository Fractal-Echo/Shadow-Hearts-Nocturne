#!/usr/bin/env python3
"""Unit tests for scripts/sync_credits.py spam-safe auto-promotion rules."""

import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import sync_credits  # noqa: E402


def main() -> int:
    issues = [
        # Alice: 5 verified bug/playtest issues -> upgraded to Bug Hunter!
        *[
            {"user": {"login": "AliceQA"}, "labels": [{"name": "confirmed"}], "state_reason": "completed", "created_at": f"2026-12-0{i}T00:00:00Z"}
            for i in range(1, 6)
        ],
        # Bob: 2 verified playtest issues -> Playtester
        {"user": {"login": "BobTester"}, "labels": [{"name": "playtest"}], "created_at": "2026-12-01T00:00:00Z"},
        {"user": {"login": "BobTester"}, "labels": [{"name": "bug"}], "created_at": "2026-12-02T00:00:00Z"},
        # Spammer: 6 unlabeled / spam / not_planned issues -> MUST BE IGNORED
        *[
            {"user": {"login": "SpamTroll"}, "labels": [], "created_at": "2026-12-01T00:00:00Z"}
            for _ in range(3)
        ],
        {"user": {"login": "SpamTroll"}, "labels": [{"name": "bug"}, {"name": "spam"}], "created_at": "2026-12-01T00:00:00Z"},
        {"user": {"login": "SpamTroll"}, "labels": [{"name": "bug"}], "state_reason": "not_planned", "created_at": "2026-12-01T00:00:00Z"},
        # Creator NfgOdin -> excluded (pinned in C++)
        {"user": {"login": "NfgOdin"}, "labels": [{"name": "bug"}], "created_at": "2026-12-01T00:00:00Z"},
    ]
    merged_prs = [
        {"number": 10, "merged_at": "2026-12-01T00:00:00Z", "user": {"login": "LangHero"}},
        {"number": 11, "merged_at": "2026-12-02T00:00:00Z", "user": {"login": "ModWizard"}},
        {"number": 12, "merged_at": "2026-12-02T00:00:00Z", "user": {"login": "ArtMage"}},
        {"number": 13, "merged_at": None, "user": {"login": "UnmergedUser"}},
    ]
    pr_files = {
        10: ["assets/lang/ru.json"],
        11: ["assets/mods/koudelka/MyMod/mod.json"],
        12: ["assets/covers/custom.png"],
        13: ["host/window.cpp"],
    }

    auto = sync_credits.compute_auto_entries(issues, merged_prs, pr_files, "2026-12-02")
    testers = {e["name"]: e for e in auto["testers"]}
    assert "AliceQA" in testers and testers["AliceQA"]["role"] == "Bug Hunter" and testers["AliceQA"]["count"] == 5
    assert "BobTester" in testers and testers["BobTester"]["role"] == "Playtester" and testers["BobTester"]["count"] == 2
    assert "SpamTroll" not in testers, "Spam/unlabeled/not_planned issues must never qualify"
    assert "NfgOdin" not in testers, "Pinned creators must be excluded from auto lists"

    trans = {e["name"]: e for e in auto["translators"]}
    assert trans["LangHero"]["role"] == "Translator"
    assert trans["ArtMage"]["role"] == "Artist"
    mods = {e["name"]: e for e in auto["modders"]}
    assert mods["ModWizard"]["role"] == "Mod Maker"

    # Verify manual entries (including Supporters & Reddit Community Helpers) are preserved untouched
    existing = {
        "version": 1,
        "updated": "2026-12-01",
        "supporters": [{"name": "KindPatron", "role": "Supporter", "note": "Thank you!", "manual": True}],
        "testers": [{"name": "AliceQA", "role": "Lead Tester", "note": "Custom manual credit", "manual": True}],
        "modders": [],
        "translators": [],
        "community_helpers": [{"name": "u/RedditGuide", "role": "Reddit Helper", "note": "Helped newcomers on r/ShadowHeartsNocturne", "manual": True}],
        "special_thanks": [],
    }
    merged = sync_credits.merge_credits_roster(existing, auto, "2026-12-02")
    assert len(merged["supporters"]) == 1 and merged["supporters"][0]["name"] == "KindPatron"
    assert len(merged["community_helpers"]) == 1 and merged["community_helpers"][0]["name"] == "u/RedditGuide"
    # Manual AliceQA entry preserved (not duplicated or overwritten by auto entry)
    alice_entries = [e for e in merged["testers"] if e["name"] == "AliceQA"]
    assert len(alice_entries) == 1 and alice_entries[0]["role"] == "Lead Tester"
    assert any(e["name"] == "BobTester" for e in merged["testers"])

    print("sync_credits_test: ALL PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
