#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <coredecls.h>

#include <memory>

#include <HT16K33.h>
#include <Settings.h>
#include <SevenSegment.h>

#include <AppController.h>
#include <ClockApp.h>
#include <BrightnessApp.h>
#include <ScrollerApp.h>
#include <OtaApp.h>

// MD5 hash of the OTA password, injected by ota.py at build time
#ifndef OTA_PASSWORD_MD5
#error "OTA_PASSWORD_MD5 is not defined, see ota.py"
#endif

#define PIN_STATUS LED_BUILTIN
#define PIN_SCL D1
#define PIN_SDA D2

DNSServer dns_server;
ESP8266WebServer web_server(80);
Settings settings(dns_server, web_server);
HT16K33 display(0x70);
AppController app_controller(display);

char ap_ssid[12];
char ap_passphrase[9];

WiFiEventHandler got_ip;

// set by the WiFi event handler, OTA is started from loop() to stay out of the SDK callback context
volatile bool ota_start_requested = false;
bool ota_started = false;

std::shared_ptr<OtaApp> ota_app;

// set by the OTA error handler and shown from loop(), because auth errors are reported from the
// UDP receive callback in the SDK context, where delay() busy-waits and blocking trips the watchdog
volatile int16_t ota_pending_error = -1;

// how long an OTA error stays on the display, and when the current one was shown (0 if none)
#define OTA_ERROR_DISPLAY_MILLIS 3000
uint32_t ota_error_millis = 0;

void setupOta() {
    ota_app = std::make_shared<OtaApp>();

    ArduinoOTA.setHostname(settings.getData().hostname);
    ArduinoOTA.setPasswordHash(OTA_PASSWORD_MD5);

    ArduinoOTA.onStart([] {
        // the app is reused for every update, so clear the error of a previous one
        ota_app->reset();
        ota_pending_error = -1;
        ota_error_millis = 0;
        app_controller.setOverrideApp(ota_app);
        app_controller.update();
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        // update() blocks loop(), so refresh the display from here, but only when the percentage changes
        static uint8_t last_percent = 255;
        uint8_t percent = total ? (uint64_t) progress * 100 / total : 0;
        if (percent != last_percent) {
            last_percent = percent;
            ota_app->setProgress(percent);
            app_controller.update();
        }
    });
    ArduinoOTA.onError([](ota_error_t error) {
        // only record the error, this may run in the SDK context (see ota_pending_error)
        ota_pending_error = error;
    });

    ArduinoOTA.begin();
}

void setup() {
    Wire.begin(PIN_SDA, PIN_SCL);
    Wire.setClock(100000);

    display.begin();

    bool force_config_mode = display.getKeyColumn(0) == 0b111;

    snprintf_P(ap_ssid, sizeof(ap_ssid), PSTR("CL-%08u"), ESP.getChipId());
    snprintf_P(ap_passphrase, sizeof(ap_passphrase), PSTR("%08u"), (ESP.getChipId() ^ ESP.getFlashChipId()) % 100000000U);

    settings.begin(ap_ssid, ap_passphrase, force_config_mode);

    if (settings.isConfigMode()) {
        // there is no brightness app in config mode, but use the saved brightness anyway
        display.setBrightness(BrightnessApp::toDisplayBrightness(settings.getData().brightness));

        char ap_ssid_scroller[16];
        snprintf_P(ap_ssid_scroller, sizeof(ap_ssid_scroller), PSTR("- %s -"), ap_ssid);
        auto ap_ssid_scroller_app = std::make_shared<ScrollerApp>(ap_ssid_scroller, 500);

        char ap_passphrase_scroller[13];
        snprintf_P(ap_passphrase_scroller, sizeof(ap_passphrase_scroller), PSTR("- %s -"), ap_passphrase);
        auto ap_passphrase_scroller_app = std::make_shared<ScrollerApp>(ap_passphrase_scroller, 500);

        app_controller.addApp(ap_ssid_scroller_app);
        app_controller.addApp(ap_passphrase_scroller_app);
    } else {
        // configure time stuff when we got an IP
        got_ip = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP &event) {
            const SettingsData &data = settings.getData();
            // pass nullptr for unset fallback servers, an empty name would be looked up on every sync
            auto server = [&data](uint8_t i) { return data.sntp_server[i][0] ? data.sntp_server[i] : nullptr; };
            configTime(data.tz, server(0), server(1), server(2));
            ota_start_requested = true;
        });

        auto clock_app = std::make_shared<ClockApp>();

        // show time as soon as it is set (which is only done by SNTP here),
        // trailing dot shows whether the last sync is recent
        settimeofday_cb([clock_app] {
            clock_app->notifyTimeSet();
        });

        app_controller.addApp(clock_app);
        auto brightness_app = std::make_shared<BrightnessApp>(settings.getData().brightness, [](uint8_t brightness) {
            settings.setBrightness(brightness);
            settings.save();
        });

        app_controller.addApp(brightness_app);
    }
}

void loop() {
    settings.doLoop();

    if (ota_start_requested && !ota_started) {
        setupOta();
        ota_started = true;
    }
    if (ota_started) {
        ArduinoOTA.handle();
    }
    if (ota_pending_error >= 0) {
        // show the error briefly; auth and begin errors are reported before onStart, so the app may not be shown yet
        ota_app->reset();
        ota_app->setError(ota_pending_error);
        ota_pending_error = -1;
        app_controller.setOverrideApp(ota_app);
        ota_error_millis = millis() | 1; // never 0, which means "no error shown"
    }
    if (ota_error_millis && millis() - ota_error_millis >= OTA_ERROR_DISPLAY_MILLIS) {
        ota_error_millis = 0;
        app_controller.setOverrideApp(nullptr);
    }

    app_controller.update();
}
