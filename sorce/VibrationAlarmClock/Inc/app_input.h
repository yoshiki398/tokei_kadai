#ifndef APP_INPUT_H
#define APP_INPUT_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

/*
 * ボタンイベント
 */
typedef enum
{
    INPUT_EVENT_NONE = 0,

    INPUT_EVENT_MODE_PRESS,
    INPUT_EVENT_MODE_LONG_PRESS,

    INPUT_EVENT_UP_PRESS,
    INPUT_EVENT_DOWN_PRESS,

    INPUT_EVENT_UP_DOWN_LONG_PRESS,
	INPUT_EVENT_MODE_UP_DOWN_LONG_PRESS,
    INPUT_EVENT_SLIDE_ON,
    INPUT_EVENT_SLIDE_OFF

} InputEvent_t;

bool APP_INPUT_Init(void);

void APP_INPUT_Task(void);

InputEvent_t APP_INPUT_GetEvent(void);

#endif
