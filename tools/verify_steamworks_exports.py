#!/usr/bin/env python3
"""Verify the exported Steamworks ABI surface of a compiled SAPIE client binary."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

PE_FORMATS = {
    "windows-x86": "pei-i386",
    "windows-x64": "pei-x86-64",
}
ELF_FORMATS = {
    "linux-x86": ("ELF32", "Intel 80386"),
    "linux-x64": ("ELF64", "Advanced Micro Devices X86-64"),
    "linux-arm64": ("ELF64", "AArch64"),
}


class VerificationError(RuntimeError):
    pass


def run_tool(argv: list[str]) -> str:
    try:
        proc = subprocess.run(
            argv, text=True, encoding="utf-8", errors="replace", capture_output=True
        )
    except FileNotFoundError as exc:
        raise VerificationError(f"required inspection tool not found: {argv[0]}") from exc
    if proc.returncode != 0:
        raise VerificationError(
            f"command failed ({proc.returncode}): {' '.join(argv)}\n{proc.stderr.strip()}"
        )
    return proc.stdout


def inspect_pe(binary: Path, target: str) -> tuple[str, str, set[str]]:
    header = run_tool(["objdump", "-f", str(binary)])
    match = re.search(r"file format ([^\s]+)", header)
    if not match:
        raise VerificationError("objdump could not identify the PE file format")
    file_format = match.group(1)
    expected_format = PE_FORMATS[target]
    if file_format != expected_format:
        raise VerificationError(
            f"wrong PE architecture: expected {expected_format}, found {file_format}"
        )

    exports_text = run_tool(["objdump", "-p", str(binary)])
    exports: set[str] = set()
    in_names = False
    for line in exports_text.splitlines():
        if "[Ordinal/Name Pointer] Table" in line:
            in_names = True
            continue
        if not in_names:
            continue
        entry = re.match(
            r"\s*\[\s*\d+\]\s+\+base\[.*?\]\s+\S+\s+(\S+)\s*$", line
        )
        if entry:
            exports.add(entry.group(1))
        elif exports and not line.strip():
            break
    if not exports:
        raise VerificationError("no named PE exports found in the export name table")
    return "PE", file_format, exports


def inspect_elf(binary: Path, target: str) -> tuple[str, str, set[str]]:
    header = run_tool(["readelf", "-h", str(binary)])
    class_match = re.search(r"Class:\s+(\S+)", header)
    machine_match = re.search(r"Machine:\s+(.+)", header)
    if not class_match or not machine_match:
        raise VerificationError("readelf could not identify ELF class and machine")
    elf_class = class_match.group(1)
    machine = machine_match.group(1).strip()
    expected_class, expected_machine = ELF_FORMATS[target]
    if (elf_class, machine) != (expected_class, expected_machine):
        raise VerificationError(
            f"wrong ELF architecture: expected {expected_class}/{expected_machine}, "
            f"found {elf_class}/{machine}"
        )

    symbols_text = run_tool(
        ["nm", "-D", "--defined-only", "--format=posix", str(binary)]
    )
    exports: set[str] = set()
    for line in symbols_text.splitlines():
        fields = line.split()
        if fields:
            exports.add(fields[0])
    if not exports:
        raise VerificationError("no defined dynamic ELF symbols found")
    return "ELF", f"{elf_class}/{machine}", exports


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument(
        "--target", required=True, choices=sorted(PE_FORMATS | ELF_FORMATS)
    )
    parser.add_argument("--era", required=True, choices=("legacy", "modern"))
    parser.add_argument("--report-out", type=Path)
    args = parser.parse_args()

    report: dict[str, object] = {
        "target": args.target,
        "interface_era": args.era,
        "binary": str(args.binary),
        "result": "FAIL",
    }
    try:
        if not args.binary.is_file():
            raise VerificationError(f"binary not found: {args.binary}")
        manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
        expected = manifest.get("expected_exports")
        if not isinstance(expected, list) or not expected:
            raise VerificationError("manifest expected_exports must be a non-empty array")
        if any(not isinstance(name, str) or not name for name in expected):
            raise VerificationError("manifest export names must be non-empty strings")
        if len(expected) != len(set(expected)):
            raise VerificationError("manifest contains duplicate export names")
        expected_count = manifest.get("expected_export_count")
        if expected_count != len(expected):
            raise VerificationError(
                f"manifest count mismatch: expected_export_count={expected_count}, "
                f"list={len(expected)}"
            )
        matrix = manifest.get("supported_matrix", {})
        if args.era not in matrix.get(args.target, []):
            raise VerificationError(
                f"{args.target}/{args.era} is not declared in the manifest matrix"
            )

        if args.target.startswith("windows-"):
            binary_format, architecture, actual = inspect_pe(args.binary, args.target)
        else:
            binary_format, architecture, actual = inspect_elf(args.binary, args.target)

        expected_set = set(expected)
        missing = sorted(expected_set - actual)
        unexpected = sorted(actual - expected_set)
        report.update(
            {
                "result": "PASS" if not missing and not unexpected else "FAIL",
                "binary_format": binary_format,
                "architecture": architecture,
                "expected_export_count": len(expected_set),
                "actual_export_count": len(actual),
                "missing_exports": missing,
                "unexpected_exports": unexpected,
                "binary_sha256": hashlib.sha256(args.binary.read_bytes()).hexdigest(),
                "manifest_baseline_commit": manifest.get("baseline_commit"),
            }
        )
        print(f"Steamworks export verification: {report['result']}")
        print(f"  Binary: {args.binary}")
        print(f"  Target: {args.target} / {args.era} ({binary_format}, {architecture})")
        print(f"  Expected: {len(expected_set)}  Actual: {len(actual)}")
        print(f"  Missing: {len(missing)}  Unexpected: {len(unexpected)}")
        if missing:
            print("  Missing exports:")
            for name in missing:
                print(f"    - {name}")
        if unexpected:
            print("  Unexpected exports:")
            for name in unexpected:
                print(f"    - {name}")
    except (OSError, json.JSONDecodeError, VerificationError) as exc:
        report["error"] = str(exc)
        print(f"Steamworks export verification: FAIL\n  {exc}", file=sys.stderr)

    if args.report_out:
        args.report_out.parent.mkdir(parents=True, exist_ok=True)
        args.report_out.write_text(
            json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8"
        )
    return 0 if report.get("result") == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
