#ifndef APP_ALARM_H
#define APP_ALARM_H

#include "rtc_app.h"
#include <stdbool.h>

bool APP_ALARM_Init(void);

bool APP_ALARM_SetTime(
    const RTC_APP_Time *alarm_time
);

bool APP_ALARM_GetTime(
    RTC_APP_Time *alarm_time
);

void APP_ALARM_Enable(void);

void APP_ALARM_Disable(void);

bool APP_ALARM_IsEnabled(void);

void APP_ALARM_Task(void);

#endif
