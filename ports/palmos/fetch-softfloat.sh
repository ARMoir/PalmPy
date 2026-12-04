#!/usr/bin/env bash
# LLVM 18.1.8 (Apache-2.0 WITH LLVM-exception). Fetch by exact commit.
set -euo pipefail
dir="${1:?checkout directory required}"
revision=3b5b5c1ec4a3095ab096dd780e84d7ab81f3d7ff
if [[ ! -d "$dir/.git" ]]; then
    git init "$dir"
    git -C "$dir" remote add origin https://github.com/llvm/llvm-project.git
    git -C "$dir" config remote.origin.promisor true
    git -C "$dir" config remote.origin.partialclonefilter blob:none
    git -C "$dir" sparse-checkout init --cone
    git -C "$dir" sparse-checkout set compiler-rt/lib/builtins
    git -C "$dir" fetch --depth 1 --filter=blob:none origin "$revision"
    git -C "$dir" checkout --detach FETCH_HEAD
fi
test "$(git -C "$dir" rev-parse HEAD)" = "$revision"
test -f "$dir/compiler-rt/lib/builtins/adddf3.c"
