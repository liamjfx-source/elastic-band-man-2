"""Inspect detached chapter evidence without opening Unreal or updating any file."""
import argparse
from dataclasses import asdict
import json
from pathlib import Path

from intake import Hold, detached, require
from journal import compare
from observation import Log, crash_report


def inspect(args):
    result = {"scope": "storage evidence only, no repair, gameplay or release verdict", "holds": []}
    if not (args.copies or args.log or args.crash):
        raise Hold("supply detached journal copies, a session log or crash context")
    if (args.expect is not None or args.event) and not args.copies:
        raise Hold("expected generation or event requires both copies")
    if args.resume and not (args.copies and args.log):
        raise Hold("a cold comparison requires both copies and the preceding log")

    def collect(label, action):
        try:
            return action()
        except Hold as exc:
            result["holds"].append(f"{label} - {exc}")
        except OSError:
            result["holds"].append(f"{label} - input unavailable")
        return None

    def journal():
        first, second = (detached(args.copies / name, 4096) for name in ("First.bte", "Next.bte"))
        before, after, event = compare(first, second)
        result["journal"] = {"before": asdict(before), "after": asdict(after), "storage_delta": event}
        require(args.expect is None or args.expect == after.generation, "unexpected last generation")
        require(not args.event or args.event == event, "expected transition absent")
        return after

    page = collect("pair", journal) if args.copies else None
    if args.crash:
        result["context"] = collect("context", lambda: crash_report(args.crash))
    if args.log:
        original = collect("log", lambda: Log(args.log))
        if original:
            result["log"] = original.report()
            if page:
                result["write"] = collect("write", lambda: original.link(page))
                if result["write"] and result["write"].get("camp_agrees") is False:
                    result["holds"].append("write - post-write camp differs from the copied page")
                if args.resume and result["write"]:
                    resumed = collect("resume", lambda: Log(args.resume))
                    if resumed:
                        result["resume"] = resumed.report()
                        result["cold_comparison"] = collect("cold read", lambda: resumed.link_resume(original, page))
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--copies", type=Path, help="detached directory containing First.bte and Next.bte")
    parser.add_argument("--expect", type=int, help="require this final generation")
    parser.add_argument("--event", choices=["craft", "place", "stow", "move", "retrieve", "unchanged"])
    parser.add_argument("--log", type=Path, help="copy of the closed session log")
    parser.add_argument("--crash", type=Path, help="copy of CrashContext.runtime-xml")
    parser.add_argument("--resume", type=Path, help="separate cold process log on an isolated disposable profile")
    try:
        result = inspect(parser.parse_args(argv))
    except Hold as exc:
        parser.error(str(exc))
    print(json.dumps(result, indent=2, allow_nan=False))
    return 2 if result["holds"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
