#!/usr/bin/env python3
"""TSCC conformance harness.

Runs every project under conformance/projects/ through both compilers
and compares outcomes per the project's stage (conformance.json).

Stage "syntax" (the only stage implemented so far):
  - TSCC parses clean  -> tsc must report zero *syntactic* diagnostics
    (semantic diagnostics are expected and ignored at this stage).
  - TSCC reports (code, line, column) -> tsc must report the same code
    at the same position somewhere in its full diagnostic set. The full
    set, not just syntactic: TSCC deliberately front-loads grammar
    errors that Microsoft raises from the checker (see CLAUDE.md,
    "TypeScript legality, not Microsoft's architecture").

Waivers (conformance.json "waivers": [{"file", "reason", ...}]) turn a
mismatch into a reported-but-passing entry. A waiver without a reason
is itself an error: divergence must be justified, never silent.
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

HARNESS = Path(__file__).resolve().parent
ROOT = HARNESS.parent
PROJECTS = ROOT / "projects"

SOURCE_SUFFIXES = {".ts", ".tsx", ".mts", ".cts"}


def find_tsccheck(explicit: str | None) -> Path:
    if explicit:
        return Path(explicit).resolve()
    candidates = sorted(ROOT.parent.glob("cmake-build*/conformance/tsccheck"))
    if not candidates:
        sys.exit("tsccheck not found; build it (ninja tsccheck) or pass --tsccheck")
    return candidates[0]


def ensure_node_modules() -> None:
    if (HARNESS / "node_modules" / "typescript").exists():
        return
    if not shutil.which("npm"):
        sys.exit("npm is required to install the pinned typescript compiler")
    subprocess.run(["npm", "install", "--silent"], cwd=HARNESS, check=True)


def project_files(project: Path) -> list[Path]:
    return sorted(
        p for p in project.rglob("*")
        if p.suffix in SOURCE_SUFFIXES and "node_modules" not in p.parts
    )


def run_tsccheck(tsccheck: Path, files: list[Path]) -> dict[str, dict]:
    out = subprocess.run(
        [str(tsccheck), *map(str, files)], capture_output=True, text=True
    )
    records = {}
    for line in out.stdout.splitlines():
        record = json.loads(line)
        records[record["file"]] = record
    return records


def run_tsc(project: Path, files: list[Path]) -> dict:
    out = subprocess.run(
        ["node", str(HARNESS / "tsc_diag.mjs"), str(project), *map(str, files)],
        capture_output=True, text=True,
    )
    if out.returncode != 0:
        sys.exit(f"tsc_diag failed for {project.name}:\n{out.stderr}")
    return json.loads(out.stdout)


def compare_syntax(tscc: dict, tsc: dict) -> tuple[bool, str]:
    """Returns (passed, detail)."""
    syntactic = tsc.get("syntactic", [])
    everything = syntactic + tsc.get("semantic", [])

    if tscc["status"] == "ok":
        if not syntactic:
            return True, "clean parse on both sides"
        d = syntactic[0]
        return False, (
            f"TSCC parsed clean but tsc reports TS{d['code']} at "
            f"{d['line']}:{d['column']}: {d['message']}"
        )

    if tscc["status"] in ("crash", "unreadable"):
        return False, f"tsccheck {tscc['status']}: {tscc.get('message', '')}"

    code, line, col = tscc["code"], tscc["line"], tscc["column"]
    for d in everything:
        if d["code"] == code and d["line"] == line and d["column"] == col:
            return True, f"TS{code} at {line}:{col} on both sides"
    for d in everything:
        if d["code"] == code:
            return False, (
                f"TS{code} matches but at {line}:{col} vs tsc "
                f"{d['line']}:{d['column']}"
            )
    if everything:
        d = everything[0]
        return False, (
            f"TSCC reports TS{code} at {line}:{col} but tsc reports "
            f"TS{d['code']} at {d['line']}:{d['column']}: {d['message']}"
        )
    return False, f"TSCC reports TS{code} at {line}:{col} on a file tsc accepts"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tsccheck", help="path to the tsccheck binary")
    parser.add_argument("--require-opt-in", action="store_true",
                        help="exit 77 (CTest skip) unless TSCC_CONFORMANCE=1; "
                             "keeps the suite out of plain `ctest` runs")
    parser.add_argument("--project", help="run a single project by name")
    parser.add_argument("-v", "--verbose", action="store_true",
                        help="print passing files too")
    args = parser.parse_args()

    if args.require_opt_in and os.environ.get("TSCC_CONFORMANCE") != "1":
        print("conformance suite is opt-in: run `ninja run-conformance` or "
              "set TSCC_CONFORMANCE=1")
        return 77

    tsccheck = find_tsccheck(args.tsccheck)
    ensure_node_modules()

    projects = sorted(p for p in PROJECTS.iterdir() if p.is_dir())
    if args.project:
        projects = [p for p in projects if p.name == args.project]
        if not projects:
            sys.exit(f"no such project: {args.project}")

    total = passed = waived = failed = 0
    ts_version = None

    for project in projects:
        manifest = {}
        manifest_path = project / "conformance.json"
        if manifest_path.exists():
            manifest = json.loads(manifest_path.read_text())
        stage = manifest.get("stage", "syntax")
        if stage != "syntax":
            print(f"[skip] {project.name}: stage '{stage}' not implemented yet")
            continue
        waivers = {w["file"]: w for w in manifest.get("waivers", [])}
        for waiver in waivers.values():
            if not waiver.get("reason"):
                sys.exit(f"{project.name}: waiver for {waiver['file']} has no reason")

        files = project_files(project)
        tscc_records = run_tsccheck(tsccheck, files)
        tsc_result = run_tsc(project, files)
        ts_version = tsc_result["tsVersion"]

        for file in files:
            total += 1
            rel = str(file.relative_to(project))
            ok, detail = compare_syntax(
                tscc_records[str(file)], tsc_result["files"][str(file)]
            )
            if ok:
                passed += 1
                if args.verbose:
                    print(f"[pass] {project.name}/{rel}: {detail}")
            elif rel in waivers:
                waived += 1
                print(f"[waived] {project.name}/{rel}: {detail}")
                print(f"         reason: {waivers[rel]['reason']}")
            else:
                failed += 1
                print(f"[FAIL] {project.name}/{rel}: {detail}")

    print(
        f"\nconformance vs typescript@{ts_version}: "
        f"{passed}/{total} passed, {waived} waived, {failed} failed"
    )
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
