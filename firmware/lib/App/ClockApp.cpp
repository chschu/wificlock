#include <Arduino.h>

#include <stdio.h>
#include <time.h>
#include <sys/time.h>

#include <ClockApp.h>

// show the trailing dot if the last SNTP sync is at most this old (SNTP syncs hourly, so this tolerates one missed sync)
#define CLOCK_APP_SYNC_MAX_AGE_MS (2ULL * 60 * 60 * 1000)

ClockApp::ClockApp() : _mode(_CLOCK_APP_MODE_TIME_NOT_SET), _time_synced(false), _last_sync_ms(0), _time_blinking_colon(true) {
}

void ClockApp::notifyTimeSet() {
    _time_synced = true;
    _last_sync_ms = micros64() / 1000;

    // only leave the initial mode, don't reset date/seconds view on later syncs
    if (_mode == _CLOCK_APP_MODE_TIME_NOT_SET) {
        _mode = _CLOCK_APP_MODE_TIME;
    }
}

void ClockApp::handleKeyLeft() {
    switch (_mode) {
    case _CLOCK_APP_MODE_TIME_NOT_SET:
    case _CLOCK_APP_MODE_TIME:
        _time_blinking_colon = !_time_blinking_colon;
        break;
    case _CLOCK_APP_MODE_DATE:
    case _CLOCK_APP_MODE_SECONDS:
        break;
    }
}

void ClockApp::handleKeyRight() {
    switch (_mode) {
    case _CLOCK_APP_MODE_TIME_NOT_SET:
        break;
    case _CLOCK_APP_MODE_TIME:
        _mode = _CLOCK_APP_MODE_DATE;
        break;
    case _CLOCK_APP_MODE_DATE:
        _mode = _CLOCK_APP_MODE_SECONDS;
        break;
    case _CLOCK_APP_MODE_SECONDS:
        _mode = _CLOCK_APP_MODE_TIME;
        break;
    }
}

void ClockApp::update(AppDisplayInterface &display) {
    timeval now;
    gettimeofday(&now, nullptr);

    tm local;
    localtime_r(&now.tv_sec, &local);

    char chars[5] = "    ";
    bool dots[4] = { false, false, false, false };
    bool colon = false;

    switch (_mode) {
    case _CLOCK_APP_MODE_TIME:
        snprintf_P(chars, sizeof(chars), PSTR("%2d%02d"), local.tm_hour, local.tm_min);
    case _CLOCK_APP_MODE_TIME_NOT_SET:
        colon = !_time_blinking_colon || now.tv_usec < 500000;
        dots[3] = _time_synced && micros64() / 1000 - _last_sync_ms <= CLOCK_APP_SYNC_MAX_AGE_MS;
        break;
    case _CLOCK_APP_MODE_DATE:
        snprintf_P(chars, sizeof(chars), PSTR("%02d%02d"), local.tm_mday, local.tm_mon + 1);
        dots[1] = true;
        dots[3] = true;
        break;
    case _CLOCK_APP_MODE_SECONDS:
        snprintf_P(chars, sizeof(chars), PSTR("  %02d"), local.tm_sec);
        colon = now.tv_usec < 500000;
        break;
    }

    for (uint8_t i = 0; i < 4; i++) {
        display.setChar(i, chars[i], dots[i]);
    }
    display.setColon(colon);
}
