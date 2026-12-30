"""Private dialogue and level curves for the portable recorder. No UE or source writes."""
from pathlib import Path
import argparse
import json
import foley
import prepare
import stage


def main(args):
    out = args.dialogue
    stage.require(not out.exists() and out.parent.is_dir(), "Use a fresh directory beneath an existing private folder")
    for source in (args.library, args.media):
        stage.require(not out.is_relative_to(source) and not source.is_relative_to(out), "Keep the inputs apart")
    lines = stage.timed_script(args.library)
    prepare.audit_generated(args.media)
    spec = json.loads((stage.ROOT / "Assets/Dialogue.v1.json").read_text(encoding="utf8"))
    stage.check(args.media, spec["files"])
    out.mkdir()
    (out / "Reporter.tsv").write_text(lines, encoding="utf8", newline="\n")
    foley.performance(args.library / "Freedom-Bridge.wav", out / "Voice.tsv")
    prepare.dialogue(args.media, out, out)
    print("Verified reference and sound hashes. Private dialogue ready for Record.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    for key in ("library", "media", "dialogue"):
        cli.add_argument(key, type=stage.clean)
    main(cli.parse_args())
