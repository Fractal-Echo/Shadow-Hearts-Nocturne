#!/usr/bin/env python3
"""Spam-safe community Credits & Notable Mentions updater for assets/credits.json.

Auto-promotion rules (excluding pinned Creators NfgOdin / NfgAnarchy & bots):
  - Playtesters & Bug Hunters (GitHub Issues):
      Counts issues labeled with any of {bug, confirmed, playtest} and NOT labeled
      {invalid, duplicate, spam, wontfix} and NOT closed as not_planned.
        * >= 1 verified issue  -> role "Playtester"
        * >= 5 verified issues -> upgraded to role "Bug Hunter"
  - Mod & Pack Makers (Merged PRs):
      Merged PR touching assets/mods/ or tools/mod_studio/ -> "Mod Maker"
  - Translators & Artists (Merged PRs):
      Merged PR touching assets/lang/ -> "Translator"
      Merged PR touching assets/covers/, assets/cards/, or assets/icons/ -> "Artist"
  - Special Thanks (Merged PRs):
      Any other merged PR -> "Contributor"

All manual entries ("manual": true) and Supporters (PayPal opt-in) are preserved untouched.
"""

from __future__ import annotations

import argparse
import datetime
import json
import os
import pathlib
import sys
import urllib.error
import urllib.request
from typing import Any, Dict, Iterable, List, Set, Tuple

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")

PINNED_CREATORS_LOWER = {"nfgodin", "nfganarchy"}
VERIFIED_ISSUE_LABELS = {"bug", "confirmed", "playtest"}
EXCLUDED_ISSUE_LABELS = {"invalid", "duplicate", "spam", "wontfix"}


def _is_ignored_user(login: str) -> bool:
    low = (login or "").strip().lower()
    return (not low) or (low in PINNED_CREATORS_LOWER) or low.endswith("[bot]")


def _gh_get_json(url: str, token: str) -> Any:
    req = urllib.request.Request(
        url,
        headers={
            "Accept": "application/vnd.github+json",
            "User-Agent": "Shadow-Hearts-Nocturne-Credits-Sync/1.0",
            **({"Authorization": f"Bearer {token}"} if token else {}),
        },
    )
    with urllib.request.urlopen(req, timeout=20) as resp:
        return json.loads(resp.read().decode("utf-8"))


def _gh_paginate(base_url: str, token: str, max_pages: int = 10) -> List[Dict[str, Any]]:
    items: List[Dict[str, Any]] = []
    for page in range(1, max_pages + 1):
        sep = "&" if "?" in base_url else "?"
        chunk = _gh_get_json(f"{base_url}{sep}per_page=100&page={page}", token)
        if not isinstance(chunk, list) or not chunk:
            break
        items.extend(chunk)
        if len(chunk) < 100:
            break
    return items


def classify_pr_files(paths: Iterable[str]) -> Tuple[str, str]:
    """Return (section_key, role_label) for a merged PR's changed file paths."""
    norm = [p.replace("\\", "/").lstrip("/") for p in paths]
    if any(p.startswith("assets/lang/") for p in norm):
        return ("translators", "Translator")
    if any(p.startswith(("assets/covers/", "assets/cards/", "assets/icons/")) for p in norm):
        return ("translators", "Artist")
    if any(p.startswith(("assets/mods/", "tools/mod_studio/")) for p in norm):
        return ("modders", "Mod Maker")
    return ("special_thanks", "Contributor")


def compute_auto_entries(
    issues: List[Dict[str, Any]],
    merged_prs: List[Dict[str, Any]],
    pr_files_by_number: Dict[int, List[str]],
    today_iso: str,
) -> Dict[str, List[Dict[str, Any]]]:
    """Compute spam-safe auto-promoted entries grouped by credits.json section key."""
    # 1. Count verified playtest / bug issues per author
    issue_counts: Dict[str, int] = {}
    issue_first_date: Dict[str, str] = {}
    issue_display: Dict[str, str] = {}
    for it in issues:
        if "pull_request" in it:
            continue
        if (it.get("state_reason") or "").lower() == "not_planned":
            continue
        labels = {(lb.get("name") or "").strip().lower() for lb in (it.get("labels") or [])}
        if not (labels & VERIFIED_ISSUE_LABELS):
            continue
        if labels & EXCLUDED_ISSUE_LABELS:
            continue
        user = (it.get("user") or {}).get("login") or ""
        if _is_ignored_user(user):
            continue
        key = user.lower()
        issue_display[key] = user
        issue_counts[key] = issue_counts.get(key, 0) + 1
        created = (it.get("created_at") or today_iso)[:10]
        if key not in issue_first_date or created > issue_first_date[key]:
            issue_first_date[key] = created

    testers: List[Dict[str, Any]] = []
    for key, cnt in sorted(issue_counts.items(), key=lambda kv: (-kv[1], kv[0])):
        login = issue_display[key]
        is_hunter = cnt >= 5
        testers.append({
            "name": login,
            "role": "Bug Hunter" if is_hunter else "Playtester",
            "note": (
                f"Reported {cnt} verified bugs & playtest reports on GitHub Issues."
                if is_hunter
                else f"Contributed {cnt} verified playtest / bug report{'s' if cnt != 1 else ''} on GitHub Issues."
            ),
            "url": f"https://github.com/{login}",
            "added": issue_first_date.get(key, today_iso),
            "count": cnt,
            "manual": False,
        })

    # 2. Classify merged PRs per author per section
    pr_counts: Dict[Tuple[str, str], int] = {}
    pr_roles: Dict[Tuple[str, str], str] = {}
    pr_dates: Dict[Tuple[str, str], str] = {}
    pr_display: Dict[str, str] = {}
    for pr in merged_prs:
        if not pr.get("merged_at"):
            continue
        user = (pr.get("user") or {}).get("login") or ""
        if _is_ignored_user(user):
            continue
        num = int(pr.get("number") or 0)
        section, role = classify_pr_files(pr_files_by_number.get(num, []))
        ukey = user.lower()
        pr_display[ukey] = user
        sk = (section, ukey)
        pr_counts[sk] = pr_counts.get(sk, 0) + 1
        pr_roles[sk] = role
        mdate = (pr.get("merged_at") or today_iso)[:10]
        if sk not in pr_dates or mdate > pr_dates[sk]:
            pr_dates[sk] = mdate

    by_section: Dict[str, List[Dict[str, Any]]] = {
        "testers": testers,
        "modders": [],
        "translators": [],
        "special_thanks": [],
    }
    for (section, ukey), cnt in sorted(pr_counts.items(), key=lambda kv: (-kv[1], kv[0][1])):
        login = pr_display[ukey]
        role = pr_roles[(section, ukey)]
        by_section[section].append({
            "name": login,
            "role": role,
            "note": f"Contributed {cnt} merged {role.lower()} pull request{'s' if cnt != 1 else ''} on GitHub.",
            "url": f"https://github.com/{login}",
            "added": pr_dates[(section, ukey)],
            "count": cnt,
            "manual": False,
        })
    return by_section


def merge_credits_roster(existing: Dict[str, Any], auto_sections: Dict[str, List[Dict[str, Any]]], today_iso: str) -> Dict[str, Any]:
    """Merge auto-generated entries into existing credits.json while preserving all manual entries."""
    out = json.loads(json.dumps(existing))
    out["version"] = int(out.get("version") or 1)
    for sec_key in ("supporters", "testers", "modders", "translators", "community_helpers", "special_thanks"):
        cur_list = list(out.get(sec_key) or [])
        manual_items = [e for e in cur_list if e.get("manual", True)]
        manual_names: Set[str] = {(e.get("name") or "").strip().lower() for e in manual_items}
        merged = list(manual_items)
        for auto_entry in auto_sections.get(sec_key, []):
            if (auto_entry.get("name") or "").strip().lower() in manual_names:
                continue
            merged.append(auto_entry)
        out[sec_key] = merged
    if out != existing:
        out["updated"] = today_iso
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description="Sync spam-safe community Credits & Notable Mentions from GitHub.")
    ap.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY", "NfgOdin/Shadow-Hearts-Nocturne"))
    ap.add_argument("--credits-file", default="assets/credits.json")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    token = os.environ.get("GITHUB_TOKEN", "")
    credits_path = pathlib.Path(args.credits_file)
    existing = json.loads(credits_path.read_text(encoding="utf-8"))
    today_iso = datetime.date.today().isoformat()

    issues = _gh_paginate(f"https://api.github.com/repos/{args.repo}/issues?state=all", token)
    prs = _gh_paginate(f"https://api.github.com/repos/{args.repo}/pulls?state=closed", token)
    merged_prs = [p for p in prs if p.get("merged_at")]

    pr_files: Dict[int, List[str]] = {}
    for pr in merged_prs:
        num = int(pr.get("number") or 0)
        if num <= 0:
            continue
        try:
            files = _gh_paginate(f"https://api.github.com/repos/{args.repo}/pulls/{num}/files", token, max_pages=3)
            pr_files[num] = [f.get("filename", "") for f in files if isinstance(f, dict)]
        except urllib.error.URLError:
            pr_files[num] = []

    auto_sections = compute_auto_entries(issues, merged_prs, pr_files, today_iso)
    updated = merge_credits_roster(existing, auto_sections, today_iso)

    if updated == existing:
        print("[sync_credits] No new community credits changes.")
        return 0

    if args.dry_run:
        print(json.dumps(updated, ensure_ascii=False, indent=2))
        return 0

    credits_path.write_text(json.dumps(updated, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"[sync_credits] Updated {credits_path} cleanly.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
