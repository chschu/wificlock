#ifndef _CLOCK_APP_H
#define _CLOCK_APP_H

#include <stdint.h>

#include <App.h>

class ClockApp : public App {
public:
    ClockApp();

    void notifyTimeSet();

    virtual void handleKeyLeft() override;
    virtual void handleKeyRight() override;
    virtual void update(AppDisplayInterface &display) override;

private:
    enum {
        _CLOCK_APP_MODE_TIME_NOT_SET,
        _CLOCK_APP_MODE_TIME,
        _CLOCK_APP_MODE_DATE,
        _CLOCK_APP_MODE_SECONDS
    } _mode;
    bool _time_synced;
    uint64_t _last_sync_ms;
    bool _time_blinking_colon;
};

#endif
