#ifndef _OTA_APP_H
#define _OTA_APP_H

#include <stdint.h>

#include <App.h>

/**
 * Shows the progress of an OTA update ("u 42"), or an error code ("Er 3").
 */
class OtaApp : public App {
public:
    OtaApp();

    /**
     * Clears progress and error, to be called when a new update starts.
     */
    void reset();
    void setProgress(uint8_t percent);
    void setError(uint8_t error);

    virtual void update(AppDisplayInterface &display) override;

private:
    uint8_t _percent;
    bool _error;
    uint8_t _error_code;
};

#endif
