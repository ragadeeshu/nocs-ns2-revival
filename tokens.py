#!/usr/bin/env python3
"""Sum Claude Code token usage for this project, for the SweClockers submission.

The form asks for "Tokens bearbetade lokalt" vs "Tokens betalda i molnet" and how the
figure was obtained. Everything here runs in the cloud (Anthropic API via Claude Code),
so the cloud figure is the one to report, from a real token counter -- not an estimate.

Usage:  ./tokens.py [--json]
"""
import glob, json, os, sys
from collections import Counter

PROJECT_DIR = os.path.expanduser(
    "~/.claude/projects/-Users-tassemark-git-nocs")


def collect():
    totals = Counter()
    models = Counter()
    turns = 0
    for path in glob.glob(os.path.join(PROJECT_DIR, "*.jsonl")):
        for line in open(path, errors="replace"):
            try:
                d = json.loads(line)
            except Exception:
                continue
            m = d.get("message")
            if not isinstance(m, dict):
                continue
            u = m.get("usage")
            if not isinstance(u, dict):
                continue
            turns += 1
            if m.get("model"):
                models[m["model"]] += 1
            for k in ("input_tokens", "output_tokens",
                      "cache_creation_input_tokens", "cache_read_input_tokens"):
                totals[k] += u.get(k) or 0
            det = u.get("output_tokens_details") or {}
            totals["thinking_tokens"] += det.get("thinking_tokens") or 0
            st = u.get("server_tool_use") or {}
            totals["web_search_requests"] += st.get("web_search_requests") or 0
            totals["web_fetch_requests"] += st.get("web_fetch_requests") or 0
    return totals, models, turns


def main():
    totals, models, turns = collect()
    # Every input token is billed, whether fresh, cache-write or cache-read.
    billed_in = (totals["input_tokens"]
                 + totals["cache_creation_input_tokens"]
                 + totals["cache_read_input_tokens"])
    grand = billed_in + totals["output_tokens"]

    if "--json" in sys.argv:
        print(json.dumps({"totals": dict(totals), "models": dict(models),
                          "assistant_turns": turns, "billed_input": billed_in,
                          "grand_total": grand}, indent=2))
        return

    print(f"Assistant turns : {turns:>12,}")
    print(f"Models          : {', '.join(sorted(models)) or '(none recorded)'}")
    print()
    print(f"  input (fresh) : {totals['input_tokens']:>12,}")
    print(f"  cache writes  : {totals['cache_creation_input_tokens']:>12,}")
    print(f"  cache reads   : {totals['cache_read_input_tokens']:>12,}")
    print(f"  INPUT TOTAL   : {billed_in:>12,}")
    print(f"  output        : {totals['output_tokens']:>12,}"
          f"   (of which thinking: {totals['thinking_tokens']:,})")
    print(f"  GRAND TOTAL   : {grand:>12,}")
    print()
    print(f"  web searches  : {totals['web_search_requests']:>12,}")
    print(f"  web fetches   : {totals['web_fetch_requests']:>12,}")
    print()
    print("For the form: report GRAND TOTAL as 'Tokens betalda i molnet',")
    print("0 locally, and tick 'Fran en tokenraknare'.")


if __name__ == "__main__":
    main()
