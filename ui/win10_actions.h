/**
 * win10_actions.h — public helpers of the Win10 demo UI glue code.
 */
#ifndef WIN10_ACTIONS_H
#define WIN10_ACTIONS_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Override the clock shown on the lock screen and in the taskbar.
 * The demo starts at 2024-06-18 (Tuesday) 10:24 and advances on its own
 * (one minute every 60 s), so call this from your RTC / SNTP code if you
 * have a real time source.
 *
 * dow: 0 = Sunday ... 6 = Saturday
 */
void win10_set_clock(int hour, int minute, int day, int month, int year, int dow);

#ifdef __cplusplus
}
#endif

#endif /* WIN10_ACTIONS_H */
