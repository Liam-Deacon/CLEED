#!/bin/bash
# Puts the files of the current folder, the packages, into the draft of a release on GitHub. release.yaml calls it.
#    packaging/draft.sh <tag> <commit of master>
# It never changes a public release, or a draft which does not belong to master. Needs gh, GH_TOKEN and GH_REPO.
set -euo pipefail
tag="$1" commit="$2"
fail() { echo "::error::$*"; exit 1; }

tagged="$(gh api "repos/$GH_REPO/commits/$tag" --jq .sha 2> /dev/null || true)"
if [[ "$tagged" =~ ^[0-9a-f]{40}$ && "$tagged" != "$commit" ]]; then
    fail "the tag $tag belongs to another commit, $tagged"
fi

# all releases with this tag, also drafts: "draft" or "public", and the branch or commit which gets the tag
releases="$(gh api --paginate "repos/$GH_REPO/releases" \
    --jq ".[] | select(.tag_name == \"$tag\") | (if .draft then \"draft \" else \"public \" end) + .target_commitish")"
while read -r state target; do
    case "$state" in
        "") continue ;;
        draft) ;;
        *) fail "$tag is already public" ;;
    esac
    if [[ "$target" =~ ^[0-9a-f]{40}$ ]]; then # an earlier commit of master, from an earlier run
        case "$(gh api "repos/$GH_REPO/compare/$target...$commit" --jq .status)" in
            ahead | identical) continue ;;
        esac
    fi
    [[ "$target" =~ ^(refs/heads/)?master$ ]] \
        || fail "there is a draft of $tag for $target, not for master. Delete it, or give it another tag"
done <<< "$releases"
[ "$(grep -c . <<< "$releases")" -le 1 ] || fail "there are several drafts of $tag. Delete all but one"

case "$tag" in *-*) prerelease=true ;; *) prerelease=false ;; esac
if [ -n "$releases" ]; then # from release-drafter.yaml or an earlier run: its text stays
    gh release view "$tag" --json assets --jq '.assets[].name' | while read -r name; do
        gh release delete-asset "$tag" "$name" --yes
    done
    gh release edit "$tag" --draft --prerelease="$prerelease" --target "$commit"
    gh release upload "$tag" -- *
else
    gh release create "$tag" --draft --prerelease="$prerelease" --target "$commit" --title "$tag" --generate-notes -- *
fi
