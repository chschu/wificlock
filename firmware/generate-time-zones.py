#!/usr/bin/env python3
"""Generates lib/Settings/TimeZones.h, the time zones selectable on the settings page.

Usage: ./generate-time-zones.py [zoneinfo directory]

The rules are read from the compiled tz database of the system (/usr/share/zoneinfo by default),
so make sure that it is up to date. To change the selectable cities, edit CITIES below.
Cities that currently have the same rules are combined into a single entry.

The generated header is checked in, the firmware build does not run this script.
"""

import os
import re
import sys

OUTPUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "lib", "Settings", "TimeZones.h")

# must match SETTINGS_TZ_MAX_LENGTH
TZ_MAX_LENGTH = 63

# (tz database name, displayed name); entries are sorted by UTC offset, and by this order for the same offset;
# combined entries use the POSIX TZ string of their first city
CITIES = [
    ("Pacific/Pago_Pago", "Pago Pago"),
    ("Pacific/Honolulu", "Honolulu"),
    ("America/Anchorage", "Anchorage"),
    ("America/Los_Angeles", "Los Angeles"),
    ("America/Los_Angeles", "Seattle"),
    ("America/Phoenix", "Phoenix"),
    ("America/Denver", "Denver"),
    ("America/Mexico_City", "Mexico City"),
    ("America/Chicago", "Chicago"),
    ("America/Chicago", "Dallas"),
    ("America/Bogota", "Bogota"),
    ("America/Lima", "Lima"),
    ("America/New_York", "New York"),
    ("America/Toronto", "Toronto"),
    ("America/Caracas", "Caracas"),
    ("America/La_Paz", "La Paz"),
    ("America/Santiago", "Santiago"),
    ("America/Halifax", "Halifax"),
    ("America/St_Johns", "St. John's"),
    ("America/Argentina/Buenos_Aires", "Buenos Aires"),
    ("America/Sao_Paulo", "Sao Paulo"),
    ("Atlantic/South_Georgia", "South Georgia"),
    ("Atlantic/Cape_Verde", "Cape Verde"),
    ("Atlantic/Azores", "Azores"),
    ("UTC", "UTC"),
    ("Europe/London", "London"),
    ("Europe/Dublin", "Dublin"),
    ("Europe/Lisbon", "Lisbon"),
    ("Africa/Lagos", "Lagos"),
    ("Africa/Algiers", "Algiers"),
    ("Europe/Berlin", "Berlin"),
    ("Europe/Paris", "Paris"),
    ("Europe/Rome", "Rome"),
    ("Europe/Madrid", "Madrid"),
    ("Africa/Johannesburg", "Johannesburg"),
    ("Africa/Cairo", "Cairo"),
    ("Europe/Athens", "Athens"),
    ("Europe/Helsinki", "Helsinki"),
    ("Europe/Kyiv", "Kyiv"),
    ("Asia/Beirut", "Beirut"),
    ("Asia/Jerusalem", "Jerusalem"),
    ("Europe/Istanbul", "Istanbul"),
    ("Europe/Moscow", "Moscow"),
    ("Asia/Riyadh", "Riyadh"),
    ("Africa/Nairobi", "Nairobi"),
    ("Asia/Tehran", "Tehran"),
    ("Asia/Dubai", "Dubai"),
    ("Asia/Kabul", "Kabul"),
    ("Asia/Karachi", "Karachi"),
    ("Asia/Tashkent", "Tashkent"),
    ("Asia/Almaty", "Almaty"),
    ("Asia/Kolkata", "Delhi"),
    ("Asia/Kolkata", "Mumbai"),
    ("Asia/Colombo", "Colombo"),
    ("Asia/Kathmandu", "Kathmandu"),
    ("Asia/Dhaka", "Dhaka"),
    ("Asia/Yangon", "Yangon"),
    ("Asia/Bangkok", "Bangkok"),
    ("Asia/Jakarta", "Jakarta"),
    ("Asia/Shanghai", "Beijing"),
    ("Asia/Hong_Kong", "Hong Kong"),
    ("Asia/Singapore", "Singapore"),
    ("Australia/Perth", "Perth"),
    ("Asia/Tokyo", "Tokyo"),
    ("Asia/Seoul", "Seoul"),
    ("Australia/Darwin", "Darwin"),
    ("Australia/Adelaide", "Adelaide"),
    ("Australia/Brisbane", "Brisbane"),
    ("Australia/Sydney", "Sydney"),
    ("Australia/Melbourne", "Melbourne"),
    ("Pacific/Guadalcanal", "Honiara"),
    ("Pacific/Fiji", "Fiji"),
    ("Pacific/Auckland", "Auckland"),
    ("Pacific/Tongatapu", "Tonga"),
]

ABBREVIATION = r"(?:<[A-Za-z0-9+-]+>|[A-Za-z]{3,})"
TIME = r"[+-]?\d+(?::\d+){0,2}"
POSIX_TZ = re.compile(
    r"%s(?P<std>%s)(?:%s(?P<dst>%s)?,(?P<start>[^,/]+)(?:/(?P<start_time>%s))?,(?P<end>[^,/]+)(?:/(?P<end_time>%s))?)?"
    % (ABBREVIATION, TIME, ABBREVIATION, TIME, TIME, TIME))


def read_posix_tz(zoneinfo, name):
    """Returns the POSIX TZ string from the footer of a TZif file, i.e. the rules for the future."""
    with open(os.path.join(zoneinfo, name), "rb") as f:
        data = f.read()
    if data[:4] != b"TZif" or data[4:5] < b"2" or data[-1:] != b"\n":
        sys.exit("Error: %s is not a TZif file with a footer." % name)
    return data[:-1].rpartition(b"\n")[2].decode("ascii")


def read_version(zoneinfo):
    """Returns the version of the tz database, or None if the system does not provide it."""
    path = os.path.join(zoneinfo, "+VERSION")  # macOS, BSD
    if os.path.isfile(path):
        with open(path, encoding="ascii") as f:
            return f.read().strip()
    path = os.path.join(zoneinfo, "tzdata.zi")  # Linux
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as f:
            match = re.match(r"# version (\S+)", f.readline())
            return match and match[1]
    return None


def parse_time(time):
    sign = -1 if time.startswith("-") else 1
    parts = [int(part) for part in time.lstrip("+-").split(":")] + [0, 0]
    return sign * (parts[0] * 3600 + parts[1] * 60 + parts[2])


def parse_rules(tz):
    """Returns the rules without the abbreviations, starting with the standard offset in seconds east of UTC."""
    match = POSIX_TZ.fullmatch(tz)
    if not match:
        sys.exit("Error: Cannot parse POSIX TZ string '%s'." % tz)
    std = -parse_time(match["std"])
    if match["start"] is None:
        return (std,)
    dst = -parse_time(match["dst"]) if match["dst"] else std + 3600
    start = (match["start"], parse_time(match["start_time"] or "2"))
    end = (match["end"], parse_time(match["end_time"] or "2"))
    if dst < std:
        # "negative DST" in winter (Dublin), same as regular DST with everything swapped
        return (dst, std, end, start)
    return (std, dst, start, end)


def c_string(value):
    return '"%s"' % value.replace("\\", "\\\\").replace('"', '\\"')


def main():
    if len(sys.argv) > 2 or sys.argv[1:] in (["-h"], ["--help"]):
        sys.exit(__doc__.strip())
    zoneinfo = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/zoneinfo"

    # UTC is kept separate, its label has no offset
    groups = {}
    for name, city in CITIES:
        tz = read_posix_tz(zoneinfo, name)
        if len(tz) > TZ_MAX_LENGTH:
            sys.exit("Error: POSIX TZ string of %s is too long." % name)
        _, cities = groups.setdefault((name == "UTC", parse_rules(tz)), (tz, []))
        cities.append(city)

    entries = []
    for (is_utc, rules), (tz, cities) in sorted(groups.items(), key=lambda group: group[0][1][0]):
        hours, minutes = divmod(abs(rules[0]) // 60, 60)
        offset = "UTC%s%02d:%02d " % ("-" if rules[0] < 0 else "+", hours, minutes)
        entries.append((tz, "UTC" if is_utc else offset + ", ".join(cities)))

    lines = [
        "// Generated by generate-time-zones.py from tzdata %s, do not edit." % (read_version(zoneinfo) or "(unknown version)"),
        "",
        "#ifndef _TIME_ZONES_H",
        "#define _TIME_ZONES_H",
        "",
        "#include <Arduino.h>",
        "",
        "struct TimeZone {",
        "    char tz[%d];" % (max(len(tz) for tz, _ in entries) + 1),
        "    char label[%d];" % (max(len(label.encode("utf-8")) for _, label in entries) + 1),
        "};",
        "",
        "/**",
        " * Selectable time zones as POSIX TZ strings, ordered by UTC offset. Cities with the same rules share an entry.",
        " */",
        "static const TimeZone TIME_ZONES[] PROGMEM = {",
    ]
    lines += ["    { %s, %s }," % (c_string(tz), c_string(label)) for tz, label in entries]
    lines += ["};", "", "#endif"]

    with open(OUTPUT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("Wrote %d time zones to %s" % (len(entries), os.path.relpath(OUTPUT)))


if __name__ == "__main__":
    main()
