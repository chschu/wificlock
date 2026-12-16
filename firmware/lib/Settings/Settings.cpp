#include <time.h>

#include "Settings.h"

#define SETTINGS_MAGIC 0x51d3b00b

#define SETTINGS_SSID_PARAM_NAME "ssid"
#define SETTINGS_PASSPHRASE_PARAM_NAME "passphrase"
#define SETTINGS_OPEN_NETWORK_PARAM_NAME "open-network"
#define SETTINGS_HOSTNAME_PARAM_NAME "hostname"
#define SETTINGS_SNTP_SERVER_0_PARAM_NAME "sntp-server-0"
#define SETTINGS_SNTP_SERVER_1_PARAM_NAME "sntp-server-1"
#define SETTINGS_SNTP_SERVER_2_PARAM_NAME "sntp-server-2"
#define SETTINGS_TZ_PARAM_NAME "tz"
#define SETTINGS_TZ_CUSTOM_PARAM_NAME "tz-custom"

// value of the time zone selection that uses the custom text field instead
#define SETTINGS_TZ_CUSTOM_VALUE "custom"

const char SETTINGS_PAGE_URI[] PROGMEM = "/";

struct TimeZone {
    char tz[40];
    char label[56];
};

/**
 * Selectable time zones, ordered by UTC offset. Cities with the same rules share an entry.
 * The rules are from tzdata 2026f, anything else can be entered as a custom POSIX TZ string.
 */
static const TimeZone TIME_ZONES[] PROGMEM = {
    { "SST11", "UTC-11:00 Pago Pago" },
    { "HST10", "UTC-10:00 Honolulu" },
    { "AKST9AKDT,M3.2.0,M11.1.0", "UTC-09:00 Anchorage" },
    { "PST8PDT,M3.2.0,M11.1.0", "UTC-08:00 Los Angeles, Seattle" },
    { "MST7", "UTC-07:00 Phoenix" },
    { "MST7MDT,M3.2.0,M11.1.0", "UTC-07:00 Denver" },
    { "CST6", "UTC-06:00 Mexico City" },
    { "CST6CDT,M3.2.0,M11.1.0", "UTC-06:00 Chicago, Dallas" },
    { "<-05>5", "UTC-05:00 Bogota, Lima" },
    { "EST5EDT,M3.2.0,M11.1.0", "UTC-05:00 New York, Toronto" },
    { "<-04>4", "UTC-04:00 Caracas, La Paz" },
    { "<-04>4<-03>,M9.1.6/24,M4.1.6/24", "UTC-04:00 Santiago" },
    { "AST4ADT,M3.2.0,M11.1.0", "UTC-04:00 Halifax" },
    { "NST3:30NDT,M3.2.0,M11.1.0", "UTC-03:30 St. John's" },
    { "<-03>3", "UTC-03:00 Buenos Aires, Sao Paulo" },
    { "<-02>2", "UTC-02:00 South Georgia" },
    { "<-01>1", "UTC-01:00 Cape Verde" },
    { "<-01>1<+00>,M3.5.0/0,M10.5.0/1", "UTC-01:00 Azores" },
    { "UTC0", "UTC" },
    { "GMT0BST,M3.5.0/1,M10.5.0", "UTC+00:00 London, Dublin, Lisbon" },
    { "WAT-1", "UTC+01:00 Lagos, Algiers" },
    { "CET-1CEST,M3.5.0,M10.5.0/3", "UTC+01:00 Berlin, Paris, Rome, Madrid" },
    { "SAST-2", "UTC+02:00 Johannesburg" },
    { "EET-2EEST,M4.5.5/0,M10.5.4/24", "UTC+02:00 Cairo" },
    { "EET-2EEST,M3.5.0/3,M10.5.0/4", "UTC+02:00 Athens, Helsinki, Kyiv" },
    { "EET-2EEST,M3.5.0/0,M10.5.0/0", "UTC+02:00 Beirut" },
    { "IST-2IDT,M3.4.4/26,M10.5.0", "UTC+02:00 Jerusalem" },
    { "<+03>-3", "UTC+03:00 Istanbul, Moscow, Riyadh, Nairobi" },
    { "<+0330>-3:30", "UTC+03:30 Tehran" },
    { "<+04>-4", "UTC+04:00 Dubai" },
    { "<+0430>-4:30", "UTC+04:30 Kabul" },
    { "PKT-5", "UTC+05:00 Karachi, Tashkent, Almaty" },
    { "IST-5:30", "UTC+05:30 Delhi, Mumbai, Colombo" },
    { "<+0545>-5:45", "UTC+05:45 Kathmandu" },
    { "<+06>-6", "UTC+06:00 Dhaka" },
    { "<+0630>-6:30", "UTC+06:30 Yangon" },
    { "<+07>-7", "UTC+07:00 Bangkok, Jakarta" },
    { "CST-8", "UTC+08:00 Beijing, Hong Kong, Singapore, Perth" },
    { "JST-9", "UTC+09:00 Tokyo, Seoul" },
    { "ACST-9:30", "UTC+09:30 Darwin" },
    { "ACST-9:30ACDT,M10.1.0,M4.1.0/3", "UTC+09:30 Adelaide" },
    { "AEST-10", "UTC+10:00 Brisbane" },
    { "AEST-10AEDT,M10.1.0,M4.1.0/3", "UTC+10:00 Sydney, Melbourne" },
    { "<+11>-11", "UTC+11:00 Honiara" },
    { "<+12>-12", "UTC+12:00 Fiji" },
    { "NZST-12NZDT,M9.5.0,M4.1.0/3", "UTC+12:00 Auckland" },
    { "<+13>-13", "UTC+13:00 Tonga" },
};

// start of all pages up to the content, {t} is replaced by the title
const char PAGE_HEAD[] PROGMEM =
    "<!DOCTYPE html>"
    "<html lang=\"en\">"
    "<head>"
        "<meta charset=\"utf-8\"/>"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"/>"
        "<meta name=\"color-scheme\" content=\"dark\"/>"
        "<title>{t}</title>"
        "<style>"
            ":root{color-scheme:dark}"
            "*{box-sizing:border-box}"
            "body{margin:0 auto;padding:1rem;max-width:32rem;background:#121417;color:#e4e6ea;font:1rem/1.5 system-ui,sans-serif}"
            "h1{margin:.5rem 0 1rem;font-size:1.5rem}"
            "fieldset,.card{margin:0 0 1rem;padding:1rem;border:1px solid #32373f;border-radius:.5rem;background:#1c1f24}"
            "fieldset{min-width:0}"
            "legend{padding:0 .5rem;color:#ff8a80;font-weight:600}"
            "label{display:block;margin:.75rem 0 .25rem;color:#b4bac4;font-size:.9rem}"
            "input,select{width:100%;padding:.6rem;border:1px solid #6b7380;border-radius:.4rem;background:#121417;color:#e4e6ea;font:inherit}"
            "label input{width:auto;margin:0 .5rem 0 0;accent-color:#ff8a80}"
            "input:focus-visible,select:focus-visible,button:focus-visible,a:focus-visible{outline:2px solid #ff8a80;outline-offset:2px}"
            "button{width:100%;padding:.8rem;border:0;border-radius:.5rem;background:#c62828;color:#fff;font:inherit;font-weight:600;cursor:pointer}"
            "button:hover{background:#b71c1c}"
            "p{margin:0 0 .5rem}"
            "a{color:#ff8a80}"
        "</style>"
    "</head>"
    "<body>"
        "<h1>{t}</h1>";

const char PAGE_TAIL[] PROGMEM =
    "</body>"
    "</html>";

/**
 * Copies a string into a char array, truncating it if necessary.
 * Unlike strncpy(dst, src, sizeof(dst)), the result is always null-terminated.
 * The remainder of the array is zero-filled, so persistent records have no undefined bytes.
 */
template<size_t N>
static void copyString(char (&dst)[N], const char *src) {
    strncpy(dst, src, N - 1);
    dst[N - 1] = 0;
}

/**
 * Escapes a string for use in HTML text or in a double-quoted attribute value.
 */
static String escapeHtml(const char *str) {
    String escaped;
    escaped.reserve(strlen(str));
    for (const char *p = str; *p; p++) {
        switch (*p) {
        case '&': escaped += F("&amp;"); break;
        case '"': escaped += F("&quot;"); break;
        case '<': escaped += F("&lt;"); break;
        case '>': escaped += F("&gt;"); break;
        default: escaped += *p; break;
        }
    }
    return escaped;
}

/**
 * Checks if the string is a valid DNS label (RFC 1123): non-empty, only letters, digits and hyphens,
 * not starting or ending with a hyphen. The maximum length is checked separately.
 */
static bool isValidHostname(const String &hostname) {
    if (hostname.isEmpty() || hostname[0] == '-' || hostname[hostname.length() - 1] == '-') {
        return false;
    }
    for (unsigned int i = 0; i < hostname.length(); i++) {
        char ch = hostname[i];
        if (!(ch >= 'a' && ch <= 'z') && !(ch >= 'A' && ch <= 'Z') && !(ch >= '0' && ch <= '9') && ch != '-') {
            return false;
        }
    }
    return true;
}

struct SettingsPersistentDataHeader {
    uint32_t magic = 0;
    uint16_t version = 0;
} __attribute__((packed));

struct SettingsDataPersistentV1 {
    static const uint16_t VERSION = 1;

    SettingsPersistentDataHeader header;
    char ssid[SETTINGS_SSID_MAX_LENGTH + 1];
    char passphrase[SETTINGS_PASSPHRASE_MAX_LENGTH + 1];
    char sntp_server[3][SETTINGS_SNTP_SERVER_MAX_LENGTH + 1];
    char tz[SETTINGS_TZ_MAX_LENGTH + 1];

    void init() {
        header.magic = SETTINGS_MAGIC;
        header.version = VERSION;
        ssid[0] = 0;
        passphrase[0] = 0;
        copyString(sntp_server[0], "0.de.pool.ntp.org");
        copyString(sntp_server[1], "1.de.pool.ntp.org");
        copyString(sntp_server[2], "2.de.pool.ntp.org");
        copyString(tz, "CET-1CEST,M3.5.0,M10.5.0/3");
    }
} __attribute__((packed));

struct SettingsDataPersistentV2 {
    static const uint16_t VERSION = 2;

    SettingsPersistentDataHeader header;
    char ssid[SETTINGS_SSID_MAX_LENGTH + 1];
    char passphrase[SETTINGS_PASSPHRASE_MAX_LENGTH + 1];
    char hostname[SETTINGS_HOSTNAME_MAX_LENGTH + 1];
    char sntp_server[3][SETTINGS_SNTP_SERVER_MAX_LENGTH + 1];
    char tz[SETTINGS_TZ_MAX_LENGTH + 1];

    void migrateFrom(const SettingsDataPersistentV1 &v1) {
        header.magic = SETTINGS_MAGIC;
        header.version = VERSION;
        copyString(ssid, v1.ssid);
        copyString(passphrase, v1.passphrase);
        copyString(sntp_server[0], v1.sntp_server[0]);
        copyString(sntp_server[1], v1.sntp_server[1]);
        copyString(sntp_server[2], v1.sntp_server[2]);
        copyString(tz, v1.tz);

        char newHostname[17];
        snprintf_P(newHostname, sizeof(newHostname), PSTR("wificlock-%06x"), ESP.getChipId() & 0xFFFFFF);
        copyString(hostname, newHostname);
    }
} __attribute__((packed));

struct SettingsDataPersistentV3 {
    static const uint16_t VERSION = 3;

    SettingsPersistentDataHeader header;
    char ssid[SETTINGS_SSID_MAX_LENGTH + 1];
    char passphrase[SETTINGS_PASSPHRASE_MAX_LENGTH + 1];
    char hostname[SETTINGS_HOSTNAME_MAX_LENGTH + 1];
    char sntp_server[3][SETTINGS_SNTP_SERVER_MAX_LENGTH + 1];
    char tz[SETTINGS_TZ_MAX_LENGTH + 1];
    uint8_t brightness;

    void migrateFrom(const SettingsDataPersistentV2 &v2) {
        header.magic = SETTINGS_MAGIC;
        header.version = VERSION;
        copyString(ssid, v2.ssid);
        copyString(passphrase, v2.passphrase);
        copyString(hostname, v2.hostname);
        copyString(sntp_server[0], v2.sntp_server[0]);
        copyString(sntp_server[1], v2.sntp_server[1]);
        copyString(sntp_server[2], v2.sntp_server[2]);
        copyString(tz, v2.tz);
        brightness = SETTINGS_DEFAULT_BRIGHTNESS;
    }
} __attribute__((packed));

using SettingsDataPersistentLatest = SettingsDataPersistentV3;

SettingsData createTransientFromPersistent(const SettingsDataPersistentLatest &persistent) {
    SettingsData transient;
    copyString(transient.ssid, persistent.ssid);
    copyString(transient.passphrase, persistent.passphrase);
    copyString(transient.hostname, persistent.hostname);
    copyString(transient.sntp_server[0], persistent.sntp_server[0]);
    copyString(transient.sntp_server[1], persistent.sntp_server[1]);
    copyString(transient.sntp_server[2], persistent.sntp_server[2]);
    copyString(transient.tz, persistent.tz);
    transient.brightness = persistent.brightness;
    return transient;
}

SettingsDataPersistentLatest createPersistentFromTransient(const SettingsData &transient) {
    SettingsDataPersistentLatest persistent;
    persistent.header.magic = SETTINGS_MAGIC;
    persistent.header.version = SettingsDataPersistentLatest::VERSION;
    copyString(persistent.ssid, transient.ssid);
    copyString(persistent.passphrase, transient.passphrase);
    copyString(persistent.hostname, transient.hostname);
    copyString(persistent.sntp_server[0], transient.sntp_server[0]);
    copyString(persistent.sntp_server[1], transient.sntp_server[1]);
    copyString(persistent.sntp_server[2], transient.sntp_server[2]);
    copyString(persistent.tz, transient.tz);
    persistent.brightness = transient.brightness;
    return persistent;
}

Settings::Settings(DNSServer &dns_server, ESP8266WebServer &web_server)
    : _dns_server(dns_server), _web_server(web_server) {
}

void Settings::begin(const char *ap_ssid, const char *ap_passphrase, bool force_config_mode) {
    SettingsPersistentDataHeader header;
    EEPROM.begin(sizeof(header));
    EEPROM.get(0, header);
    EEPROM.end();

    uint16_t cur_version = 0;

    // initialize or read version 1
    SettingsDataPersistentV1 v1;
    if (header.magic != SETTINGS_MAGIC) {
        // initialize config if magic number is not found in EEPROM
        v1.init();
        cur_version = SettingsDataPersistentV1::VERSION;
    } else if (header.version == SettingsDataPersistentV1::VERSION) {
        EEPROM.begin(sizeof(v1));
        EEPROM.get(0, v1);
        EEPROM.end();
        cur_version = SettingsDataPersistentV1::VERSION;
    }

    // migrate or read version 2
    SettingsDataPersistentV2 v2;
    if (cur_version == SettingsDataPersistentV1::VERSION) {
        v2.migrateFrom(v1);
        cur_version = SettingsDataPersistentV2::VERSION;
    } else if (header.version == SettingsDataPersistentV2::VERSION) {
        EEPROM.begin(sizeof(v2));
        EEPROM.get(0, v2);
        EEPROM.end();
        cur_version = SettingsDataPersistentV2::VERSION;
    }

    // migrate or read version 3
    SettingsDataPersistentV3 v3;
    if (cur_version == SettingsDataPersistentV2::VERSION) {
        v3.migrateFrom(v2);
        cur_version = SettingsDataPersistentV3::VERSION;
    } else if (header.version == SettingsDataPersistentV3::VERSION) {
        EEPROM.begin(sizeof(v3));
        EEPROM.get(0, v3);
        EEPROM.end();
        cur_version = SettingsDataPersistentV3::VERSION;
    }

    // reset default config if version is not latest after migration
    if (cur_version != SettingsDataPersistentLatest::VERSION) {
        v1.init();
        v2.migrateFrom(v1);
        v3.migrateFrom(v2);
    }
    SettingsDataPersistentLatest latest = v3;

    // convert to transient representation
    this->_data = createTransientFromPersistent(latest);

    // WiFi config is stored in EEPROM, don't store it in Flash
    WiFi.persistent(false);
    WiFi.setAutoConnect(false);
    WiFi.setAutoReconnect(true);

    // start with WiFi off
    WiFi.mode(WIFI_OFF);

    // enable config mode if it is forced, or if WiFi is not configured (an empty passphrase means an open network)
    this->_config_mode = force_config_mode || !this->_data.ssid[0];

    if (this->_config_mode) {
        // enable AP
        WiFi.softAP(ap_ssid, ap_passphrase);

        // start DNS server for captive portal
        this->_dns_server.setErrorReplyCode(DNSReplyCode::NoError);
        this->_dns_server.start(53, "*", WiFi.softAPIP());
    } else {
        // enable STA with configured network and hostname (must be done in this order)
        WiFi.enableSTA(true);
        WiFi.hostname(this->_data.hostname);
        WiFi.begin(this->_data.ssid, this->_data.passphrase);
    }

    // configure web server handlers, the configuration page is available in both modes
    this->_web_server.onNotFound([this] {
        if (!this->handleCaptivePortal()) {
            this->handleNotFound();
        }
    });
    this->_web_server.on(FPSTR(SETTINGS_PAGE_URI), HTTP_GET, [this] {
        this->handleGetConfigPage();
    });
    this->_web_server.on(FPSTR(SETTINGS_PAGE_URI), HTTP_POST, [this] {
        this->handlePostConfigPage();
    });

    // required for the cross-site check
    this->_web_server.collectHeaders("Origin");

    this->_web_server.begin();
}

bool Settings::_isOwnHost(const String &host, const String &local_ip) {
    if (host == local_ip) {
        return true;
    }
    if (this->_config_mode) {
        // redirect everything else to the IP address, so the captive portal is detected
        return false;
    }
    // accept the hostname on its own or with any domain (mDNS uses .local, routers have their own)
    String own = this->_data.hostname;
    String requested = host;
    own.toLowerCase();
    requested.toLowerCase();
    return requested == own || requested.startsWith(own + '.');
}

bool Settings::handleCaptivePortal() {
    const String &host = this->_web_server.hostHeader();
    String local_ip = this->_web_server.client().localIP().toString();
    if (!this->_isOwnHost(host, local_ip)) {
        this->_web_server.sendHeader(String(F("Location")), String(F("http://")) + local_ip + String(FPSTR(SETTINGS_PAGE_URI)));
        this->_web_server.setContentLength(0);
        this->_web_server.send(302, "text/plain", "");
        return true;
    }
    return false;
}

void Settings::handleNotFound() {
    this->_web_server.send(404, "text/plain", "");
}

void Settings::handleGetConfigPage() {
    if (this->handleCaptivePortal()) {
        return;
    }

    this->_web_server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    this->_web_server.sendHeader("Pragma", "no-cache");
    this->_web_server.sendHeader("Expires", "-1");
    // the server handles one connection at a time, so don't let an idle one block the others
    this->_web_server.keepAlive(false);
    this->_web_server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    this->_web_server.send(200, "text/html; charset=utf-8", "");

    this->_sendConfigPageHtml([this] {
        this->_sendFieldset("WiFi", [this]() {
            this->_sendTextInput("SSID", SETTINGS_SSID_PARAM_NAME, SETTINGS_SSID_MAX_LENGTH, this->_data.ssid);
            this->_sendCheckbox("Open network (no passphrase)", SETTINGS_OPEN_NETWORK_PARAM_NAME, this->_data.ssid[0] && !this->_data.passphrase[0]);
            this->_web_server.sendContent(F("<div id=\"passphrase\">"));
            this->_sendPasswordInput("Passphrase (empty to keep)", SETTINGS_PASSPHRASE_PARAM_NAME, SETTINGS_PASSPHRASE_MAX_LENGTH, "");
            // only show the passphrase when it is used, and don't submit a hidden one (it is rejected for open networks),
            // pageshow also covers a checkbox state restored by the browser
            this->_web_server.sendContent(F(
                "</div>"
                "<script>"
                    "(function(){"
                        "var o=document.querySelector('[name=" SETTINGS_OPEN_NETWORK_PARAM_NAME "]'),d=document.getElementById('passphrase');"
                        "function u(){d.hidden=d.querySelector('input').disabled=o.checked}"
                        "o.onchange=u;window.addEventListener('pageshow',u);u()"
                    "})()"
                "</script>"
            ));
            this->_sendTextInput("Hostname", SETTINGS_HOSTNAME_PARAM_NAME, SETTINGS_HOSTNAME_MAX_LENGTH, this->_data.hostname);
        });
        this->_sendFieldset("Time", [this]() {
            this->_sendTextInput("SNTP Server (primary)", SETTINGS_SNTP_SERVER_0_PARAM_NAME, SETTINGS_SNTP_SERVER_MAX_LENGTH, this->_data.sntp_server[0]);
            this->_sendTextInput("SNTP Server (1st fallback)", SETTINGS_SNTP_SERVER_1_PARAM_NAME, SETTINGS_SNTP_SERVER_MAX_LENGTH, this->_data.sntp_server[1]);
            this->_sendTextInput("SNTP Server (2nd fallback)", SETTINGS_SNTP_SERVER_2_PARAM_NAME, SETTINGS_SNTP_SERVER_MAX_LENGTH, this->_data.sntp_server[2]);
            this->_sendTimeZoneSelect();
        });
    });

    // send the final chunk before closing the connection, otherwise the response is incomplete
    // and some browsers (e.g. Safari) never stop loading
    this->_web_server.chunkedResponseFinalize();
    this->_web_server.client().stop();
}

void Settings::handlePostConfigPage() {
    if (this->handleCaptivePortal()) {
        return;
    }

    // keep other web sites from changing the settings through the browser of someone in the same network,
    // browsers always send the origin with cross-site POST requests
    const String &origin = this->_web_server.header("Origin");
    if (!this->_config_mode && !origin.isEmpty() && !origin.equalsIgnoreCase(String(F("http://")) + this->_web_server.hostHeader())) {
        this->_sendErrorPage(403, F("Request from another web site was rejected."));
        return;
    }

    const String &ssid = this->_web_server.arg(SETTINGS_SSID_PARAM_NAME);
    const String &passphrase = this->_web_server.arg(SETTINGS_PASSPHRASE_PARAM_NAME);
    bool open_network = this->_web_server.hasArg(SETTINGS_OPEN_NETWORK_PARAM_NAME);
    const String &hostname = this->_web_server.arg(SETTINGS_HOSTNAME_PARAM_NAME);
    const String &sntp_server_0 = this->_web_server.arg(SETTINGS_SNTP_SERVER_0_PARAM_NAME);
    const String &sntp_server_1 = this->_web_server.arg(SETTINGS_SNTP_SERVER_1_PARAM_NAME);
    const String &sntp_server_2 = this->_web_server.arg(SETTINGS_SNTP_SERVER_2_PARAM_NAME);
    bool custom_tz = this->_web_server.arg(SETTINGS_TZ_PARAM_NAME) == SETTINGS_TZ_CUSTOM_VALUE;
    const String &tz = this->_web_server.arg(custom_tz ? SETTINGS_TZ_CUSTOM_PARAM_NAME : SETTINGS_TZ_PARAM_NAME);

    // the maxlength attributes are not enough, they count characters instead of UTF-8 bytes
    const struct {
        const String &value;
        unsigned int max_length;
        const char *label;
    } fields[] = {
        { ssid, SETTINGS_SSID_MAX_LENGTH, "SSID" },
        { passphrase, SETTINGS_PASSPHRASE_MAX_LENGTH, "Passphrase" },
        { hostname, SETTINGS_HOSTNAME_MAX_LENGTH, "Hostname" },
        { sntp_server_0, SETTINGS_SNTP_SERVER_MAX_LENGTH, "SNTP Server (primary)" },
        { sntp_server_1, SETTINGS_SNTP_SERVER_MAX_LENGTH, "SNTP Server (1st fallback)" },
        { sntp_server_2, SETTINGS_SNTP_SERVER_MAX_LENGTH, "SNTP Server (2nd fallback)" },
        { tz, SETTINGS_TZ_MAX_LENGTH, "Time zone" },
    };
    for (const auto &field : fields) {
        if (field.value.length() > field.max_length) {
            char message[80];
            snprintf_P(message, sizeof(message), PSTR("%s is longer than %u bytes."), field.label, field.max_length);
            this->_sendErrorPage(400, message);
            return;
        }
    }

    // an open network has no passphrase, and an empty passphrase needs a current one to keep
    if (open_network && !passphrase.isEmpty()) {
        this->_sendErrorPage(400, F("Passphrase must be empty for an open network."));
        return;
    }
    if (!open_network && passphrase.isEmpty() && !this->_data.passphrase[0]) {
        this->_sendErrorPage(400, F("Passphrase is required unless the network is open."));
        return;
    }
    // WPA requires 8 to 63 characters, an empty passphrase keeps the current one
    if (!passphrase.isEmpty() && passphrase.length() < SETTINGS_PASSPHRASE_MIN_LENGTH) {
        this->_sendErrorPage(400, F("Passphrase must be at least 8 bytes long."));
        return;
    }
    // the hostname is used for DHCP and mDNS, so it must be a valid DNS label
    if (!isValidHostname(hostname)) {
        this->_sendErrorPage(400, F("Hostname must consist of letters, digits and hyphens, and must not start or end with a hyphen."));
        return;
    }
    // the fallbacks are optional
    if (sntp_server_0.isEmpty()) {
        this->_sendErrorPage(400, F("SNTP Server (primary) must not be empty."));
        return;
    }
    if (tz.isEmpty()) {
        this->_sendErrorPage(400, F("Time zone must not be empty."));
        return;
    }

    copyString(this->_data.ssid, ssid.c_str());
    if (open_network) {
        this->_data.passphrase[0] = 0;
    } else if (!passphrase.isEmpty()) {
        copyString(this->_data.passphrase, passphrase.c_str());
    }
    copyString(this->_data.hostname, hostname.c_str());
    copyString(this->_data.sntp_server[0], sntp_server_0.c_str());
    copyString(this->_data.sntp_server[1], sntp_server_1.c_str());
    copyString(this->_data.sntp_server[2], sntp_server_2.c_str());
    copyString(this->_data.tz, tz.c_str());

    this->save();

    this->_sendMessagePage(200, F("Settings saved"), F(
        "<p>The clock is restarting now.</p>"
        "<p>If it cannot connect to the WiFi network, hold all three keys while powering it on to get back to setup mode.</p>"
    ));

    // stop client to finish response immediately
    this->_web_server.client().stop();

    // restart the thing
    ESP.restart();
}

const SettingsData &Settings::getData() {
    return this->_data;
}

void Settings::setBrightness(uint8_t brightness) {
    this->_data.brightness = brightness;
}

void Settings::save() {
    // convert configuration to persistent EEPROM layout,
    // always write the complete record because EEPROM.commit() erases the whole flash sector,
    // EEPROM.put() only marks it dirty (and EEPROM.end() only commits) if the record changed
    SettingsDataPersistentLatest persistent = createPersistentFromTransient(this->_data);
    EEPROM.begin(sizeof(persistent));
    EEPROM.put(0, persistent);
    EEPROM.end();
}

void Settings::doLoop() {
    if (this->_config_mode) {
        this->_dns_server.processNextRequest();
    }
    this->_web_server.handleClient();
}

bool Settings::isConfigMode() {
    return this->_config_mode;
}

void Settings::_sendConfigPageHtml(const std::function<void()> &inner) {
    String head = FPSTR(PAGE_HEAD);
    head.replace(F("{t}"), F("Clock settings"));
    this->_web_server.sendContent(head);

    this->_web_server.sendContent(F("<form action=\"\" method=\"POST\">"));

    inner();

    this->_web_server.sendContent(F(
            "<button type=\"submit\">Save and restart</button>"
        "</form>"
    ));
    this->_web_server.sendContent(FPSTR(PAGE_TAIL));
}

void Settings::_sendMessagePage(int code, const String &title, const String &content) {
    String page = FPSTR(PAGE_HEAD);
    page.replace(F("{t}"), title);
    page += F("<div class=\"card\">");
    page += content;
    page += F("</div>");
    page += FPSTR(PAGE_TAIL);

    this->_web_server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    this->_web_server.sendHeader("Pragma", "no-cache");
    this->_web_server.sendHeader("Expires", "-1");
    this->_web_server.send(code, "text/html; charset=utf-8", page);
}

void Settings::_sendErrorPage(int code, const String &message) {
    String content = F("<p>");
    content += message;
    content += F("</p><p><a href=\"javascript:history.back()\">Back to the settings</a></p>");
    this->_sendMessagePage(code, F("Settings not saved"), content);
}

void Settings::_sendFieldset(const char *legend, const std::function<void()> &inner) {
    String prefix = F(
        "<fieldset>"
            "<legend>{l}</legend>"
    );

    prefix.replace(F("{l}"), legend);

    this->_web_server.sendContent(prefix);

    inner();

    this->_web_server.sendContent(F(
        "</fieldset>"
    ));
}

void Settings::_sendInput(const char *type, const char *label, const char *name, uint16_t max_length, const char *value) {
    static uint32_t next_id = 0;
    char id_str[11];
    snprintf_P(id_str, sizeof(id_str), PSTR("id%x"), next_id++);

    char max_length_str[11];
    snprintf_P(max_length_str, sizeof(max_length_str), PSTR("%u"), max_length);

    String content = F(
        "<label for=\"{i}\">{l}</label>"
        "<input type=\"{t}\" id=\"{i}\" name=\"{n}\" maxlength=\"{m}\" value=\"{v}\"/>"
    );

    content.replace(F("{i}"), id_str);
    content.replace(F("{l}"), label);
    content.replace(F("{t}"), type);
    content.replace(F("{n}"), name);
    content.replace(F("{m}"), max_length_str);
    // replaced last, so placeholders in the value are kept as they are
    content.replace(F("{v}"), escapeHtml(value));

    this->_web_server.sendContent(content);
}

void Settings::_sendTextInput(const char *label, const char *name, uint16_t max_length, const char *value) {
    this->_sendInput("text", label, name, max_length, value);
}

void Settings::_sendPasswordInput(const char *label, const char *name, uint16_t max_length, const char *value) {
    this->_sendInput("password", label, name, max_length, value);
}

void Settings::_sendCheckbox(const char *label, const char *name, bool checked) {
    String content = F(
        "<label><input type=\"checkbox\" name=\"{n}\" value=\"1\"{c}/>{l}</label>"
    );

    content.replace(F("{n}"), name);
    content.replace(F("{c}"), checked ? F(" checked") : F(""));
    content.replace(F("{l}"), label);

    this->_web_server.sendContent(content);
}

void Settings::_sendTimeZoneSelect() {
    String content = F(
        "<label for=\"tz\">Time zone</label>"
        "<select id=\"tz\" name=\"" SETTINGS_TZ_PARAM_NAME "\">"
    );

    bool found = false;
    for (const TimeZone &entry_P : TIME_ZONES) {
        TimeZone entry;
        memcpy_P(&entry, &entry_P, sizeof(entry));
        bool selected = !strcmp(entry.tz, this->_data.tz);
        found |= selected;

        content += F("<option value=\"");
        content += escapeHtml(entry.tz);
        content += selected ? F("\" selected>") : F("\">");
        content += entry.label;
        content += F("</option>");

        // send in parts to limit the memory usage
        if (content.length() >= 1024) {
            this->_web_server.sendContent(content);
            content = "";
        }
    }

    // a stored value that is not in the list is kept as a custom one
    content += F("<option value=\"" SETTINGS_TZ_CUSTOM_VALUE "\"");
    content += found ? F(">") : F(" selected>");
    content += F("Custom...</option></select><div id=\"tz-custom\">");
    this->_web_server.sendContent(content);

    this->_sendTextInput("Custom time zone (POSIX TZ string)", SETTINGS_TZ_CUSTOM_PARAM_NAME, SETTINGS_TZ_MAX_LENGTH, this->_data.tz);

    // only show the custom field when it is used, pageshow also covers a selection restored by the browser
    this->_web_server.sendContent(F(
        "</div>"
        "<script>"
            "(function(){"
                "var s=document.getElementById('tz'),c=document.getElementById('tz-custom');"
                "function u(){c.hidden=s.value!=='" SETTINGS_TZ_CUSTOM_VALUE "'}"
                "s.onchange=u;window.addEventListener('pageshow',u);u()"
            "})()"
        "</script>"
    ));
}
