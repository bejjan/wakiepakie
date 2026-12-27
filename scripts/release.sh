#!/usr/bin/env bash
# Build the firmware and publish it as a GitHub release the clock can update from.
#
#   scripts/release.sh              # release the version in src/app.h (FW_VERSION)
#   scripts/release.sh --prerelease # same, but as a pre-release: the clock's default
#                                   # "latest" check skips it; test it with serial
#                                   #   U https://github.com/<repo>/releases/download/v<version>/manifest.json
#
# The release gets two files: wakiepakie.bin and manifest.json
# ({"version", "url", "size", "sha256"}). Needs arduino-cli and gh (logged in).
set -euo pipefail
cd "$(dirname "$0")/.."

PRERELEASE=""
if [[ "${1:-}" == "--prerelease" ]]; then PRERELEASE="--prerelease"; fi

VERSION=$(sed -n 's/^#define FW_VERSION "\(.*\)"/\1/p' src/app.h)
[[ "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "FW_VERSION in src/app.h isn't a.b.c: '$VERSION'"; exit 1; }
TAG="v$VERSION"
REPO=$(gh repo view --json nameWithOwner -q .nameWithOwner)

if [[ -n "$(git status --porcelain)" ]]; then echo "Commit or stash your changes first."; exit 1; fi
if git rev-parse -q --verify "refs/tags/$TAG" >/dev/null || gh release view "$TAG" >/dev/null 2>&1; then
  echo "$TAG already exists. Bump FW_VERSION in src/app.h first."; exit 1
fi
git fetch -q origin
if [[ "$(git rev-parse HEAD)" != "$(git rev-parse '@{u}' 2>/dev/null || echo none)" ]]; then
  echo "Push this branch first, so the release points at a commit GitHub has."; exit 1
fi

OUT=build/release
rm -rf "$OUT" && mkdir -p "$OUT"
arduino-cli compile --fqbn "Inkplate_Boards:esp32:Inkplate4TEMPERA:PartitionScheme=min_spiffs" \
  --build-path build/release-build . >/dev/null
cp build/release-build/wakiepakie.ino.bin "$OUT/wakiepakie.bin"
SIZE=$(stat -f %z "$OUT/wakiepakie.bin" 2>/dev/null || stat -c %s "$OUT/wakiepakie.bin")
SHA=$(shasum -a 256 "$OUT/wakiepakie.bin" | cut -d' ' -f1)
cat > "$OUT/manifest.json" <<JSON
{
  "version": "$VERSION",
  "url": "https://github.com/$REPO/releases/download/$TAG/wakiepakie.bin",
  "size": $SIZE,
  "sha256": "$SHA"
}
JSON

echo "Releasing $TAG ($SIZE bytes, sha256 $SHA)${PRERELEASE:+ as a pre-release}"
gh release create "$TAG" "$OUT/wakiepakie.bin" "$OUT/manifest.json" --target "$(git rev-parse HEAD)" \
  --title "$TAG" --generate-notes $PRERELEASE
echo "Done: https://github.com/$REPO/releases/tag/$TAG"
