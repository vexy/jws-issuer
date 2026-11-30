#!/usr/bin/env bash
set -euo pipefail

KEYS_DIR="keys"
ENV_FILE=".env"
RETENTION_MINUTES=15
DRY_RUN=false

usage() {
    echo "Usage: $0 [--dry-run] [--retention <minutes> | <minutes>]"
    echo "  --dry-run              Show which keys and .env entries would be removed without deleting anything"
    echo "  --retention <minutes>  Minimum age in minutes before retiring non-active keys (default: 15)"
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --dry-run|-n)
            DRY_RUN=true
            shift
            ;;
        --retention|-r)
            if [[ -z "${2:-}" || ! "$2" =~ ^[0-9]+$ ]]; then
                echo "Error: --retention requires a non-negative integer" >&2
                exit 1
            fi
            RETENTION_MINUTES="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            if [[ "$1" =~ ^[0-9]+$ ]]; then
                RETENTION_MINUTES="$1"
                shift
            else
                echo "Unknown argument: $1" >&2
                usage
                exit 1
            fi
            ;;
    esac
done

if [ ! -d "$KEYS_DIR" ]; then
    echo "No $KEYS_DIR directory found. Nothing to clean."
    exit 0
fi

ACTIVE_KID=""
if [ -f "$ENV_FILE" ]; then
    ACTIVE_KID=$(grep -E '^JWS_KEY_ID=' "$ENV_FILE" | cut -d'=' -f2- || true)
fi

if [ "$DRY_RUN" = true ]; then
    echo "[DRY-RUN] Previewing cleanup of keys older than ${RETENTION_MINUTES} minute(s) (active KID: ${ACTIVE_KID:-none})..."
else
    echo "Cleaning up retired keys older than ${RETENTION_MINUTES} minute(s) (active KID: ${ACTIVE_KID:-none})..."
fi

removed_count=0
deleted_files=()

# Find .pem files in keys/ older than RETENTION_MINUTES
# Note: -mmin +N matches files strictly older than N minutes; for N=0 use -mmin +0 or match all non-active
find_args=("$KEYS_DIR" -maxdepth 1 -type f -name "*.pem")
if [ "$RETENTION_MINUTES" -gt 0 ]; then
    find_args+=(-mmin +"$RETENTION_MINUTES")
fi

while IFS= read -r -d '' pem_file; do
    base_name=$(basename "$pem_file")
    file_kid="${base_name%.priv.pem}"
    file_kid="${file_kid%.pub.pem}"

    # Never delete the currently active key pair
    if [ -n "$ACTIVE_KID" ] && [ "$file_kid" = "$ACTIVE_KID" ]; then
        continue
    fi

    if [ "$DRY_RUN" = true ]; then
        echo "  [DRY-RUN] Would remove retired key: $pem_file"
    else
        rm -f "$pem_file"
        echo "  Removed retired key: $pem_file"
    fi

    deleted_files+=("$pem_file")
    removed_count=$((removed_count + 1))
done < <(find "${find_args[@]}" -print0)

# Clean stale PREVIOUS_* entries from .env if PREVIOUS_PUBLIC_KEY_PATH is missing or scheduled for deletion
if [ -f "$ENV_FILE" ]; then
    PREV_PUB=$(grep -E '^PREVIOUS_PUBLIC_KEY_PATH=' "$ENV_FILE" | cut -d'=' -f2- || true)
    if [ -n "$PREV_PUB" ]; then
        will_be_missing=false
        if [ ! -f "$PREV_PUB" ]; then
            will_be_missing=true
        else
            for f in "${deleted_files[@]+"${deleted_files[@]}"}"; do
                if [ "$f" = "$PREV_PUB" ]; then
                    will_be_missing=true
                    break
                fi
            done
        fi

        if [ "$will_be_missing" = true ]; then
            if [ "$DRY_RUN" = true ]; then
                echo "  [DRY-RUN] Would clear retired PREVIOUS_* entries from $ENV_FILE"
            else
                grep -vE '^(PREVIOUS_KEY_ID|PREVIOUS_PUBLIC_KEY_PATH)=' "$ENV_FILE" > "${ENV_FILE}.tmp" || true
                mv "${ENV_FILE}.tmp" "$ENV_FILE"
                echo "  Cleared retired PREVIOUS_* entries from $ENV_FILE"
            fi
        fi
    fi
fi

if [ "$DRY_RUN" = true ]; then
    echo "[DRY-RUN] Complete. $removed_count file(s) would be removed."
else
    echo "Cleanup complete. Removed $removed_count file(s)."
fi
