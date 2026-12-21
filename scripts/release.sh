#!/usr/bin/env zsh
# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
set -euo pipefail
trap 'exit 130' INT
trap 'exit 143' TERM

[[ -z "$(git status --porcelain)" ]] || (git status --short; exit 1)

REV_PARSE_HEAD="$(git rev-parse HEAD)"

uv run poe vendor
uv run pytest

[[ -z "$(git status --porcelain)" ]] || (git status --short; exit 1)

OLD_VERSION="v$(uv version --short)"
git log --reverse --oneline --no-decorate "${OLD_VERSION}..HEAD"
BUMP="$( gum choose \
	--header "Version bump $(uv version)?" \
	--selected bail \
	bail patch minor major \
	)"

[[ "$BUMP" == bail ]] && exit 1
gum confirm --default=false "Release $(uv version --bump "${BUMP}" --dry-run)?"

NEW_VERSION="v$(uv version --bump "${BUMP}" --short)"
rollback() {
	git tag -d "${NEW_VERSION}" || true
	git reset --hard "${REV_PARSE_HEAD}"
	uv version --short
}
trap rollback EXIT

git commit pyproject.toml -m "release: ${NEW_VERSION}" -m \
	"$(git log --reverse --format='⭒ %s' "${OLD_VERSION}..HEAD")"

git tag -a "${NEW_VERSION}" -m "release: ${NEW_VERSION}"
git log --reverse --oneline --no-decorate "${OLD_VERSION}..${NEW_VERSION}"
git push --follow-tags

trap - EXIT
exit 0
#
