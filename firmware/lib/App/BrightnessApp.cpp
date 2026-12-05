#include <Arduino.h>

#include <BrightnessApp.h>

#define BRIGHTNESS_MIN 1
#define BRIGHTNESS_MAX 4

// delay before persisting a changed brightness, to avoid a flash write on every key press
#define BRIGHTNESS_SAVE_DELAY_MILLIS 3000

BrightnessApp::BrightnessApp(uint8_t brightness, SaveCallback save_callback) :
    _brightness(constrain(brightness, BRIGHTNESS_MIN, BRIGHTNESS_MAX)),
    _changed(true),
    _save_pending(false),
    _last_change_millis(0),
    _save_callback(save_callback) {
}

void BrightnessApp::init(AppDisplayInterface &display) {
    display.setBrightness(toDisplayBrightness(_brightness));
    _changed = false;
}

void BrightnessApp::leave() {
    _savePending();
}

void BrightnessApp::handleKeyLeft() {
    if (_brightness > BRIGHTNESS_MIN) {
        _brightness--;
        _markChanged();
    }
}

void BrightnessApp::handleKeyRight() {
    if (_brightness < BRIGHTNESS_MAX) {
        _brightness++;
        _markChanged();
    }
}

void BrightnessApp::update(AppDisplayInterface &display) {
    if (_changed) {
        display.setBrightness(toDisplayBrightness(_brightness));
        _changed = false;
    }
    if (_save_pending && millis() - _last_change_millis >= BRIGHTNESS_SAVE_DELAY_MILLIS) {
        _savePending();
    }
    display.setChar(0, 'B', false, true);
    display.setChar(1, 'R', false, true);
    display.setChar(2, ' ');
    display.setChar(3, '0' + _brightness);
    display.setColon(true);
}

void BrightnessApp::_markChanged() {
    _changed = true;
    _save_pending = true;
    _last_change_millis = millis();
}

void BrightnessApp::_savePending() {
    if (_save_pending) {
        _save_pending = false;
        if (_save_callback) {
            _save_callback(_brightness);
        }
    }
}

uint8_t BrightnessApp::toDisplayBrightness(uint8_t brightness) {
    brightness = constrain(brightness, BRIGHTNESS_MIN, BRIGHTNESS_MAX);
    // 0, 3, 8 and 15 give somewhat uniform perceived brightness steps
    return brightness * brightness - 1;
}
