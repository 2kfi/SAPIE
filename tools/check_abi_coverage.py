#!/usr/bin/env python3
"""Verification-only ABI coverage audit for SAPIE Steamworks interfaces.

This script does NOT prove binary layout compatibility. It cross-references
advertised interface versions in client/dll/steam_client.cpp with source-level
evidence artifacts (spec files, SDK headers, signature checks, runtime harness
tests) and reports gaps.

Exit code: 0 when the audit completes and no internal test-reference is broken.
           1 on usage/internal errors or broken references.
"""
from __future__ import annotations

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
CLIENT = ROOT / "client" / "dll" / "steam_client.cpp"
SPECS = ROOT / "tools" / "skynet" / "specs"
HEADERS = ROOT / "client" / "sdk_includes"
SPEC_ABI_TEST = ROOT / "client" / "harness" / "spec_abi_header_test.cpp"
LEGACY_VTABLE_TEST = ROOT / "client" / "harness" / "legacy_vtable_test.cpp"
LEGACY_DISPATCH_TEST = ROOT / "client" / "harness" / "legacy_dispatch_test.cpp"
OLD_CLIENT_SIM_TEST = ROOT / "client" / "harness" / "old_client_sim_test.cpp"
IFACE_VERSION_TEST = ROOT / "client" / "harness" / "interface_version_test.cpp"


def read(path: pathlib.Path) -> str:
    return path.read_text(encoding="utf-8", errors="ignore")


def extract_advertised_literals(text: str) -> list[str]:
    vers = re.findall(r'steam_interface_version_matches\([^,]+,\s*"([^"]+)"\)', text)
    seen: set[str] = set()
    out: list[str] = []
    for v in vers:
        if v not in seen:
            seen.add(v)
            out.append(v)
    return out


def extract_macro_advertised(text: str) -> list[str]:
    macros = re.findall(r'steam_interface_version_matches\([^,]+,\s*([A-Z_][A-Z0-9_]+_INTERFACE_VERSION)\)', text)
    seen: set[str] = set()
    out: list[str] = []
    for m in macros:
        if m not in seen:
            seen.add(m)
            out.append(m)
    return out


def extract_spec_abi_pairs(text: str) -> list[tuple[str, str]]:
    return re.findall(r'check\(root,\s*"([^"]+)"\s*,\s*"([^"]+)"\)', text)


def extract_quoted_versions(text: str) -> set[str]:
    return set(re.findall(r'"([A-Za-z][A-Za-z0-9_]+)"', text))


def has_spec(version: str) -> bool:
    return (SPECS / f"{version}.txt").exists()


def header_candidates(version: str) -> list[pathlib.Path]:
    # Heuristic mapping; evidence is reported, not assumed complete.
    v = version
    lower = v.lower()
    candidates: list[str] = []
    # direct family+number forms like SteamUser001 -> isteamuser001.h
    m = re.match(r"([A-Za-z]+)(\d+)$", v)
    if m:
        family, num = m.group(1), m.group(2)
        candidates.append(f"isteam{family.lower()[5:]}{num}.h") if family.lower().startswith("steam") else None
        candidates.append(f"i{family.lower()}{num}.h")
    m2 = re.match(r"STEAM([A-Z0-9]+)_INTERFACE_VERSION_?V?(\d+)$", v)
    if m2:
        family, num = m2.group(1).lower(), m2.group(2)
        candidates.append(f"isteam{family}{num.zfill(3)}.h")
        candidates.append(f"isteam{family}{num}.h")
    m3 = re.match(r"STEAM([A-Z0-9]+)_INTERFACE_VERSION(\d+)$", v)
    if m3:
        family, num = m3.group(1).lower(), m3.group(2)
        candidates.append(f"isteam{family}{num.zfill(3)}.h")
        candidates.append(f"isteam{family}{num}.h")
    # special cases
    specials = {
        "SteamClient001": "isteamclient001.h",
        "SteamClient002": "isteamclient002.h",
        "SteamClient003": "isteamclient003.h",
        "SteamClient004": "isteamclient004.h",
        "SteamClient005": "isteamclient005.h",
        "SteamClient006": "isteamclient006.h",
        "SteamClient021": "isteamclient021.h",
        "SteamClient022": "isteamclient022.h",
        "SteamClient023": "isteamclient023.h",
        "SteamUser001": "isteamuser001.h",
        "SteamUser002": "isteamuser002.h",
        "SteamUser004": "isteamuser004.h",
        "SteamUser005": "isteamuser005.h",
        "SteamUser006": "isteamuser006.h",
        "SteamUser007": "isteamuser007.h",
        "SteamUser008": "isteamuser008.h",
        "SteamFriends001": "isteamfriends001.h",
        "SteamFriends002": "isteamfriends002.h",
        "SteamFriends018": "isteamfriends018.h",
        "SteamGameServer001": "isteamgameserver001.h",
        "SteamGameServer002": "isteamgameserver002.h",
        "SteamGameServer003": "isteamgameserver003.h",
        "SteamMatchMakingServers003": "isteammatchmakingservers003.h",
        "SteamNetworkingSockets010": "isteamnetworkingsockets010.h",
        "SteamNetworkingSockets013": "isteamnetworkingsockets013.h",
        "STEAMAPPS_INTERFACE_VERSION009": "isteamapps009.h",
        "STEAMUSERSTATS_INTERFACE_VERSION013": "isteamuserstats013.h",
        "STEAMUGC_INTERFACE_VERSION011": "isteamugc011.h",
        "STEAMUGC_INTERFACE_VERSION018": "isteamugc018.h",
        "STEAMUGC_INTERFACE_VERSION019": "isteamugc019.h",
        "STEAMUGC_INTERFACE_VERSION020": "isteamugc020.h",
        "STEAMUGC_INTERFACE_VERSION021": "isteamugc021.h",
        "STEAMREMOTEPLAY_INTERFACE_VERSION002": "isteamremoteplay002.h",
        "STEAMREMOTEPLAY_INTERFACE_VERSION003": "isteamremoteplay003.h",
        "STEAMREMOTEPLAY_INTERFACE_VERSION004": "isteamremoteplay004.h",
        "STEAMTIMELINE_INTERFACE_V001": "isteamtimeline001.h",
        "STEAMTIMELINE_INTERFACE_V002": "isteamtimeline002.h",
        "STEAMTIMELINE_INTERFACE_V003": "isteamtimeline003.h",
        "STEAMTIMELINE_INTERFACE_V004": "isteamtimeline004.h",
        "SteamUtils011": "isteamutils011.h",
    }
    if v in specials:
        candidates.insert(0, specials[v])
    # de-dup while preserving order
    seen: set[str] = set()
    out: list[pathlib.Path] = []
    for c in candidates:
        if c not in seen:
            seen.add(c)
            out.append(HEADERS / c)
    return out


def find_header(version: str) -> pathlib.Path | None:
    for c in header_candidates(version):
        if c.exists():
            return c
    # fallback: loose search
    m = re.search(r"(\d+)$", version)
    if not m:
        return None
    num = m.group(1)
    # derive family token
    family = re.sub(r"[^A-Za-z]", "", version)
    family = family.lower().replace("interfaceversion", "").replace("steam", "", 1)
    family = family.replace("version", "").replace("v", "")
    family = re.sub(r"[^a-z]", "", family)
    for p in HEADERS.glob("*.h"):
        name = p.name.lower()
        if family and family in name and num in name:
            return p
    return None


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args(argv)

    for p in [CLIENT, SPECS, HEADERS, SPEC_ABI_TEST]:
        if not p.exists():
            print(f"ERROR: required path missing: {p}", file=sys.stderr)
            return 1

    advertised = extract_advertised_literals(read(CLIENT))
    macros = extract_macro_advertised(read(CLIENT))
    spec_pairs = extract_spec_abi_pairs(read(SPEC_ABI_TEST))
    spec_checked = {spec.replace(".txt", "") for spec, _ in spec_pairs}
    vtable_text = read(LEGACY_VTABLE_TEST)
    dispatch_text = read(LEGACY_DISPATCH_TEST)
    sim_text = read(OLD_CLIENT_SIM_TEST)
    vtable_mentions = extract_quoted_versions(vtable_text)
    dispatch_mentions = extract_quoted_versions(dispatch_text)
    sim_mentions = extract_quoted_versions(sim_text)

    # internal consistency: spec/header refs from spec_abi_header_test must exist
    broken_refs: list[str] = []
    for spec, header in spec_pairs:
        if not (SPECS / spec).exists():
            broken_refs.append(f"spec_abi_header_test references missing spec: {spec}")
        if not (HEADERS / header).exists():
            broken_refs.append(f"spec_abi_header_test references missing header: {header}")

    missing_spec: list[str] = []
    missing_header: list[str] = []
    no_signature_check: list[str] = []
    no_runtime_vtable: list[str] = []
    rows: list[dict[str, object]] = []

    for v in advertised:
        spec_ok = has_spec(v)
        header = find_header(v)
        header_ok = header is not None
        sig_ok = v in spec_checked
        runtime_vtable = v in vtable_mentions
        runtime_dispatch = v in dispatch_mentions or v in sim_mentions
        if not spec_ok:
            missing_spec.append(v)
        if not header_ok:
            missing_header.append(v)
        if not sig_ok:
            no_signature_check.append(v)
        if not runtime_vtable:
            no_runtime_vtable.append(v)
        rows.append({
            "version": v,
            "spec": spec_ok,
            "header": header.name if header else None,
            "signature_check": sig_ok,
            "runtime_vtable_check": runtime_vtable,
            "runtime_dispatch_or_sim": runtime_dispatch,
        })

    print("SAPIE ABI coverage audit (verification-only)")
    print(f"advertised literal versions: {len(advertised)}")
    print(f"macro-advertised interface families: {len(macros)}")
    print(f"spec_abi_header_test pairs: {len(spec_pairs)}")
    print()
    print("Summary (literal advertised versions):")
    print(f"  with spec file: {len(advertised) - len(missing_spec)}/{len(advertised)}")
    print(f"  with matching SDK header (heuristic): {len(advertised) - len(missing_header)}/{len(advertised)}")
    print(f"  with source signature check (spec_abi_header_test): {len(advertised) - len(no_signature_check)}/{len(advertised)}")
    print(f"  with runtime vtable slot test mention (legacy_vtable_test): {len(advertised) - len(no_runtime_vtable)}/{len(advertised)}")
    dispatch_count = sum(1 for r in rows if r["runtime_dispatch_or_sim"])
    print(f"  with version string referenced in legacy_dispatch/old_client_sim source: {dispatch_count}/{len(advertised)} (reference != dispatch proof)")
    print()
    print("Gaps (evidence missing; not proof of runtime incompatibility):")
    print(f"  missing spec files ({len(missing_spec)}): {', '.join(missing_spec) if missing_spec else '(none)'}")
    print(f"  missing header match ({len(missing_header)}): {', '.join(missing_header) if missing_header else '(none)'}")
    print(f"  no signature check ({len(no_signature_check)}): {len(no_signature_check)} versions")
    print(f"  no runtime vtable slot test ({len(no_runtime_vtable)}): {len(no_runtime_vtable)} versions")
    print()
    print("Macro-advertised families (resolve to current SDK macro at build time):")
    for m in macros:
        print(f"  - {m}")

    if args.verbose:
        print()
        print("Per-version evidence:")
        for r in rows:
            print(
                f"- {r['version']}: spec={int(bool(r['spec']))} header={r['header'] or '-'} "
                f"sig={int(bool(r['signature_check']))} vtable_rt={int(bool(r['runtime_vtable_check']))} "
                f"dispatch_rt={int(bool(r['runtime_dispatch_or_sim']))}"
            )

    if broken_refs:
        print()
        print("INTERNAL INCONSISTENCIES:")
        for b in broken_refs:
            print(f"  - {b}")
        return 1

    print()
    print("RESULT: audit completed. Internal references consistent.")
    print("NOTE: source/signature/reference checks are evidence only; they do not prove")
    print("binary vtable layout, struct size/offset, calling convention, or per-architecture export behavior.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
