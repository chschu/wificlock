#!/bin/bash
# Builds the firmware once and uploads it over WiFi to several clocks.
#
# Usage: ./ota-upload.sh [host ...]
# Without arguments, the hosts are read from ota_hosts.txt (one per line, # starts a comment).
# Hosts are mDNS names (e.g. wificlock-1a2b3c.local) or IP addresses.

set -u
cd "$(dirname "$0")"

if [ $# -gt 0 ]; then
    hosts=("$@")
elif [ -f ota_hosts.txt ]; then
    hosts=()
    while read -r line; do
        line="${line%%#*}"
        line="$(echo "$line" | tr -d '[:space:]')"
        [ -n "$line" ] && hosts+=("$line")
    done < ota_hosts.txt
else
    echo "Usage: $0 host [host ...]  (or list the hosts in ota_hosts.txt)" >&2
    exit 2
fi

if [ ${#hosts[@]} -eq 0 ]; then
    echo "No hosts given." >&2
    exit 2
fi

# the upload port is only given to keep the platform from warning about a missing one
pio run -e wificlock-ota --upload-port "${hosts[0]}" || exit 1

failed=()
for host in "${hosts[@]}"; do
    echo "=== $host ==="
    pio run -e wificlock-ota -t upload --upload-port "$host" || failed+=("$host")
done

echo
if [ ${#failed[@]} -gt 0 ]; then
    echo "Failed: ${failed[*]}" >&2
    exit 1
fi
echo "Updated ${#hosts[@]} clock(s)."
