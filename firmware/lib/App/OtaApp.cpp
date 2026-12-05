#include <Arduino.h>

#include <stdio.h>

#include <OtaApp.h>

OtaApp::OtaApp() : _percent(0), _error(false), _error_code(0) {
}

void OtaApp::reset() {
    _percent = 0;
    _error = false;
    _error_code = 0;
}

void OtaApp::setProgress(uint8_t percent) {
    _percent = percent > 100 ? 100 : percent;
}

void OtaApp::setError(uint8_t error) {
    _error = true;
    _error_code = error;
}

void OtaApp::update(AppDisplayInterface &display) {
    char chars[5];
    if (_error) {
        snprintf_P(chars, sizeof(chars), PSTR("Er%2u"), _error_code % 100);
    } else {
        snprintf_P(chars, sizeof(chars), PSTR("u%3u"), _percent);
    }
    for (uint8_t i = 0; i < 4; i++) {
        display.setChar(i, chars[i], false, true);
    }
    display.setColon(false);
}
