#ifndef _SETTINGS_H
#define _SETTINGS_H

#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>

#define SETTINGS_SSID_MAX_LENGTH         32
#define SETTINGS_PASSPHRASE_MIN_LENGTH   8
#define SETTINGS_PASSPHRASE_MAX_LENGTH   63
#define SETTINGS_HOSTNAME_MAX_LENGTH     24
#define SETTINGS_SNTP_SERVER_MAX_LENGTH  63
#define SETTINGS_TZ_MAX_LENGTH           63

#define SETTINGS_DEFAULT_BRIGHTNESS      4

struct SettingsData {
    char ssid[SETTINGS_SSID_MAX_LENGTH + 1];
    char passphrase[SETTINGS_PASSPHRASE_MAX_LENGTH + 1];
    char hostname[SETTINGS_HOSTNAME_MAX_LENGTH + 1];
    char sntp_server[3][SETTINGS_SNTP_SERVER_MAX_LENGTH + 1];
    char tz[SETTINGS_TZ_MAX_LENGTH + 1];
    uint8_t brightness;
};

class Settings {
public:
    Settings(DNSServer &dns_server, ESP8266WebServer &web_server);

    void begin(const char *ap_ssid, const char *ap_passphrase, bool force_config_mode);
    void doLoop();

    /**
     * Returns true iff the config mode is currently active.
     */
    bool isConfigMode();

    /**
     * Checks if the current web request is a captive portal request, i.e. targeted at another host.
     * If it is, responds with a redirect, and returns true. Otherwise, returns false.
     * Outside of config mode, the configured hostname is accepted in addition to the IP address.
     * 
     * Must be called in every handler added to the web server before handling the actual request.
     */
    bool handleCaptivePortal();

    /**
     * Handles requests that don't have a matching handler registered.
     */
    void handleNotFound();

    /**
     * Handles a GET request to the config page.
     * Renders the configuration page.
     */
    void handleGetConfigPage();

    /**
     * Handles a POST request to the config page, i.e. a form submit.
     */
    void handlePostConfigPage();

    const SettingsData &getData();

    /**
     * Sets the brightness level. Call save() to persist it.
     */
    void setBrightness(uint8_t brightness);

    /**
     * Writes the current configuration to EEPROM.
     * The flash is only written if the record changed, because EEPROM.put() compares before marking it dirty.
     */
    void save();

private:
    DNSServer &_dns_server;
    ESP8266WebServer &_web_server;

    bool _config_mode;

    SettingsData _data;

    bool _isOwnHost(const String &host, const String &local_ip);

    /**
     * Sends a complete page with the given HTML content.
     */
    void _sendMessagePage(int code, const String &title, const String &content);
    void _sendErrorPage(int code, const String &message);
    void _sendConfigPageHtml(const std::function<void()> &inner);
    void _sendFieldset(const char *legend, const std::function<void()> &inner);
    void _sendInput(const char *type, const char *label, const char *name, uint16_t maxLength, const char *value);
    void _sendTextInput(const char *label, const char *name, uint16_t max_length, const char *value);
    void _sendPasswordInput(const char *label, const char *name, uint16_t max_length, const char *value);
    void _sendCheckbox(const char *label, const char *name, bool checked);
    void _sendTimeZoneSelect();
};

#endif
