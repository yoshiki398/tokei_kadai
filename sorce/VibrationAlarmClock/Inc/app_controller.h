#ifndef APP_CONTROLLER_H
#define APP_CONTROLLER_H

#include "main.h"
#include "app_input.h"
#include <stdbool.h>

typedef enum
{
    APP_STATE_CLOCK_DISPLAY = 0,
    APP_STATE_ALARM_SETTING,
    APP_STATE_TIME_SETTING
} AppState_t;

bool APP_CONTROLLER_Init(void);

void APP_CONTROLLER_Task(void);

#endif /* APP_CONTROLLER_H */
