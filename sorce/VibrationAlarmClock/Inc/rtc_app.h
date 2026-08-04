#ifndef RTC_APP_H
#define RTC_APP_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} RTC_APP_Time;

bool RTC_APP_Init(void);

bool RTC_APP_GetTime(RTC_APP_Time *time);

bool RTC_APP_SetTime(const RTC_APP_Time *time);

#endif /* RTC_APP_H */
