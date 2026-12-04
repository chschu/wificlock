# Provides the OTA password to the firmware build and to the espota uploader.
#
# The password is read from the WIFICLOCK_OTA_PASSWORD environment variable or,
# if that is not set, from the (git-ignored) file ota_password.txt next to platformio.ini.
# Only its MD5 hash is compiled into the firmware.
#
# Runs twice (pre: and post: in extra_scripts), because the platform builder
# replaces the uploader flags between the two phases.

import hashlib
import os
import sys

Import("env")  # noqa: F821

PASSWORD_ENV_VAR = "WIFICLOCK_OTA_PASSWORD"
PASSWORD_FILE = "ota_password.txt"


def read_password():
    password = os.environ.get(PASSWORD_ENV_VAR)
    if password:
        return password
    path = os.path.join(env.subst("$PROJECT_DIR"), PASSWORD_FILE)
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as f:
            password = f.readline().rstrip("\r\n")
        if password:
            return password
    sys.stderr.write(
        "Error: No OTA password set. Set the %s environment variable or put the password "
        "into %s (first line).\n" % (PASSWORD_ENV_VAR, PASSWORD_FILE))
    env.Exit(1)


password = read_password()

if "_WIFICLOCK_OTA_PRE_DONE" not in env:
    # pre phase: compile the password hash into the firmware
    env["_WIFICLOCK_OTA_PRE_DONE"] = True
    md5 = hashlib.md5(password.encode("utf-8")).hexdigest()
    env.Append(CPPDEFINES=[("OTA_PASSWORD_MD5", env.StringifyMacro(md5))])
elif env.subst("$UPLOAD_PROTOCOL") == "espota":
    # post phase: authenticate OTA uploads
    env.Append(UPLOADERFLAGS=["--auth=" + password])
