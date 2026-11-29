#!/usr/bin/env bash
# desc: コミット済みの画面スナップショット(docs/images/screens/)が、今のソースで描いたものと同じか確かめる(REQ-111、ADR-0015)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
"$REPO_ROOT/scripts/tasks/build-host.sh" || exit 1
fresh=build/snapshot-check
rm -rf "$REPO_ROOT/$fresh"
in_host_builder "mkdir -p $fresh && build/host/kyou-snapshot $fresh" || exit 1
cd "$REPO_ROOT"
rc=0
for f in "$fresh"/*.png; do
  name="$(basename "$f")"
  if [[ ! -f "docs/images/screens/$name" ]]; then echo "snapshot-check: missing docs/images/screens/$name"; rc=1
  elif ! cmp -s "$f" "docs/images/screens/$name"; then echo "snapshot-check: differs: docs/images/screens/$name"; rc=1
  else echo "snapshot-check: same: $name"; fi
done
for f in docs/images/screens/*.png; do
  [[ -f "$fresh/$(basename "$f")" ]] || { echo "snapshot-check: no such screen any more: $f"; rc=1; }
done
[[ $rc -eq 0 ]] || echo "snapshot-check: FAIL — run 'scripts/run.sh snapshot' and commit docs/images/screens/"
exit $rc
