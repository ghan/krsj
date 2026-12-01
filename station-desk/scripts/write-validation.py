#!/usr/bin/env python3
"""Write station-desk/tests/VALIDATION.md from a CI run's test results.

The release workflow runs this after every build, so the validation record
always describes the release it belongs to. It is not edited by hand.
"""
import argparse
import json
import re
from pathlib import Path


def count_feed_tests(log: Path) -> int:
    # node --test prints a summary line such as "# pass 8" or "ℹ pass 8".
    for line in log.read_text(errors='replace').splitlines():
        match = re.match(r'^\s*(?:#|ℹ)\s*pass (\d+)\s*$', line)
        if match:
            return int(match.group(1))
    raise SystemExit(f'No pass count found in {log}')


def scheduler_defects(log: Path) -> tuple[int, int]:
    lines = log.read_text(errors='replace').splitlines()
    detected = sum(line.startswith('PASS ') for line in lines)
    missed = sum(line.startswith('FAIL ') for line in lines)
    return detected, detected + missed


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, fromfile_prefix_chars='@')
    parser.add_argument('--results', type=Path, required=True, help='run_tests.py results folder')
    parser.add_argument('--feed-log', type=Path, required=True)
    parser.add_argument('--playlist-log', type=Path, required=True)
    parser.add_argument('--version', required=True)
    parser.add_argument('--commit', required=True)
    parser.add_argument('--repository', required=True, help='owner/name')
    parser.add_argument('--run-id', required=True)
    parser.add_argument('--runner', required=True)
    parser.add_argument('--dmg-sha256', type=Path, required=True, help='the .sha256 file written by package-dmg.sh')
    parser.add_argument('--published-commit', help='commit the installer was published from, when an earlier run published it')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()

    report = json.loads((args.results / 'results.json').read_text())
    if report.get('status') != 'passed':
        raise SystemExit('The native checks did not pass, so there is nothing to record.')
    commands = report['commands']
    suites = [c for c in commands if c['passed'] and not c['name'].startswith('negative')]
    if any(c['failed'] or c['exit'] for c in suites):
        raise SystemExit('A native suite reported failures.')
    native_total = sum(len(c['passed']) for c in suites)
    negative = next((c for c in commands if c['name'].startswith('negative')), None)
    feed = count_feed_tests(args.feed_log)
    detected, defects = scheduler_defects(args.playlist_log)
    if detected != defects:
        raise SystemExit('A deliberately introduced scheduler defect was not rejected.')
    dmg_hash = args.dmg_sha256.read_text().split()[0]
    date = report['finished'][:10]
    tag = f'station-desk-{args.version}'
    base = f'https://github.com/{args.repository}'
    dmg = f'Station-Desk-{args.version}-universal.dmg'

    published = ''
    if args.published_commit and args.published_commit != args.commit:
        published = (f' It was published from [`{args.published_commit[:7]}`]({base}/commit/{args.published_commit}) by an earlier run;'
                     ' this run rebuilt and rechecked the same app source and recorded the result.')
    rows = '\n'.join(f"| {c['name']} | {len(c['passed'])} |" for c in suites)
    hashes = '\n'.join(f'- `{path}`: `{digest}`' for path, digest in sorted(report['source_sha256'].items()))
    negative_text = ''
    if negative:
        rejected = negative['exit'] == 1 and negative['failed']
        negative_text = (f"\n\nThe silent-audio negative control {'failed as intended' if rejected else 'did NOT fail as intended'}"
                         f" ({len(negative['failed'])} audible-output checks rejected).")

    text = f"""# Validation — Station Desk {args.version}

<!-- Written by station-desk/scripts/write-validation.py in the release workflow. Do not edit by hand. -->

Recorded {date} by the GitHub milestone workflow on {args.runner}: [run {args.run_id}]({base}/actions/runs/{args.run_id}), source commit [`{args.commit[:7]}`]({base}/commit/{args.commit}).

{native_total} native app, model, audio, and window checks passed, plus {feed} hosted-feed tests. {detected} of {defects} deliberately introduced scheduler defects were rejected by their intended assertions.

| Suite | Passed |
|---|---:|
{rows}
| Hosted feed | {feed} |{negative_text}

Scope: {report['scope']} The feature run uses the production panel and engine with a simulated audio device and isolated preferences. The release build has test entry points disabled and contains x86_64 and arm64 slices. The DMG is ad hoc signed and is not Apple notarized.

Not covered by these checks: Cloudflare account setup and live app-to-website delivery, real broadcast hardware, an internet DJ session, and the compressor's on-air listening check. Behavioral authority and remaining assumptions: [SPEC.md](../SPEC.md) and [ASSUMPTIONS.md](ASSUMPTIONS.md). Full logs are kept as the run's `station-desk-validation` artifact.

## Evaluated source hashes

{hashes}

## Published installer

[Station Desk {args.version} universal DMG]({base}/releases/download/{tag}/{dmg})

Release: [`{tag}`]({base}/releases/tag/{tag}). SHA-256: `{dmg_hash}`.{published}
"""
    args.output.write_text(text)
    print(f'Wrote {args.output} for Station Desk {args.version}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
