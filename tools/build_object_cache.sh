#!/bin/bash

# Return success only when a nonempty output exists and is newer than every
# dependency. Canonical producers publish atomically, so an empty output is
# evidence of an interrupted or invalid build rather than a valid cache.
object_is_newer_than_all() {
    if (( $# < 2 )); then
        return 2
    fi

    local output="$1"
    shift

    if [ ! -s "$output" ]; then
        return 1
    fi

    local dependency
    for dependency in "$@"; do
        if [ ! -e "$dependency" ] || [ ! "$output" -nt "$dependency" ]; then
            return 1
        fi
    done

    return 0
}

# Return success only when every output before ``--`` is newer than every
# dependency after it. This keeps multi-format object triplets fail-closed.
object_set_is_newer_than_all() {
    local -a outputs=()
    while (( $# > 0 )) && [ "$1" != "--" ]; do
        outputs+=("$1")
        shift
    done
    if (( ${#outputs[@]} == 0 || $# < 2 )) || [ "$1" != "--" ]; then
        return 2
    fi
    shift

    local output
    for output in "${outputs[@]}"; do
        if ! object_is_newer_than_all "$output" "$@"; then
            return 1
        fi
    done
    return 0
}

# Preserve a dependency stamp's mtime when its identity has not changed.
# Cache users can include this file in their dependency set to invalidate
# outputs when a selected tool or command line changes, without rebuilding on
# every invocation.
update_dependency_stamp() {
    if (( $# != 2 )); then
        return 2
    fi

    local stamp="$1"
    local identity="$2"
    local current=""
    if [ -f "$stamp" ]; then
        IFS= read -r current < "$stamp" || true
        if [ "$current" = "$identity" ]; then
            return 0
        fi
    fi

    mkdir -p "$(dirname "$stamp")"
    local temporary="${stamp}.tmp.$$"
    if ! printf '%s\n' "$identity" > "$temporary"; then
        rm -f "$temporary"
        return 1
    fi
    mv -f "$temporary" "$stamp"
}
