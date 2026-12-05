#ifndef _BRIGHTNESS_APP_H
#define _BRIGHTNESS_APP_H

#include <functional>

#include <App.h>

class BrightnessApp : public App {
public:
    using SaveCallback = std::function<void(uint8_t brightness)>;

    /**
     * Creates the app with the given initial brightness level (1-4).
     * The save callback is invoked when a changed level should be persisted,
     * i.e. a few seconds after the last change or when leaving the app.
     */
    BrightnessApp(uint8_t brightness, SaveCallback save_callback);

    /**
     * Converts a brightness level (1-4, out-of-range values are clamped) to the display's brightness value (0-15).
     */
    static uint8_t toDisplayBrightness(uint8_t brightness);

    virtual void init(AppDisplayInterface &display) override;

    virtual void leave() override;
    virtual void handleKeyLeft() override;
    virtual void handleKeyRight() override;
    virtual void update(AppDisplayInterface &display) override;

private:
    uint8_t _brightness;
    bool _changed;
    bool _save_pending;
    uint32_t _last_change_millis;
    SaveCallback _save_callback;

    void _markChanged();
    void _savePending();
};

#endif
