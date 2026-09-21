#include "app_controller.h"
#include "lcd.h"
#include "rtc_app.h"
#include <stdio.h>
#include "app_alarm.h"

typedef enum
{
    SETTING_ITEM_HOUR = 0,
    SETTING_ITEM_MINUTE,
    SETTING_ITEM_SECOND
} SettingItem_t;

#define CONTROLLER_DISPLAY_PERIOD_MS    (200U)
#define LCD_LINE_BUFFER_SIZE            (17U)

#define SETTING_BLINK_ON_TIME_MS        (500U)
#define SETTING_BLINK_OFF_TIME_MS       (100U)

static uint32_t display_update_tick;
static AppState_t current_state;

static RTC_APP_Time alarm_time;
static RTC_APP_Time edit_time;

static SettingItem_t setting_item;

static bool alarm_time_is_set;
static bool display_update_required;

static uint32_t blink_update_tick;
static bool setting_value_visible;

static bool APP_CONTROLLER_UpdateDisplay(void);
static bool APP_CONTROLLER_DisplayClock(void);
static bool APP_CONTROLLER_DisplayAlarmSetting(void);
static bool APP_CONTROLLER_DisplayTimeSetting(void);

static void APP_CONTROLLER_ProcessClockDisplay(InputEvent_t event);
static void APP_CONTROLLER_ProcessAlarmSetting(InputEvent_t event);
static void APP_CONTROLLER_ProcessTimeSetting(InputEvent_t event);

static void APP_CONTROLLER_IncrementValue(void);
static void APP_CONTROLLER_DecrementValue(void);

static void APP_CONTROLLER_UpdateBlink(void);
/**
 * @brief アプリケーション制御を初期化する
 * @return true 初期化成功
 * @return false 初期化失敗
 */
bool APP_CONTROLLER_Init(void)
{
    current_state = APP_STATE_CLOCK_DISPLAY;

    alarm_time.hour = 0U;
    alarm_time.minute = 0U;
    alarm_time.second = 0U;

    edit_time.hour = 0U;
    edit_time.minute = 0U;
    edit_time.second = 0U;

    setting_item = SETTING_ITEM_HOUR;

    alarm_time_is_set = false;
    display_update_required = true;

    display_update_tick = HAL_GetTick();

    blink_update_tick = HAL_GetTick();
    setting_value_visible = true;

    if (APP_CONTROLLER_UpdateDisplay() == false)
    {
        return false;
    }

    return true;
}


/**
 * @brief 時計表示状態の入力処理
 * @param event 入力イベント
 */
static void APP_CONTROLLER_ProcessClockDisplay(InputEvent_t event)
{
    if (event == INPUT_EVENT_SLIDE_ON)
    {
        APP_ALARM_Enable();
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_SLIDE_OFF)
    {
        APP_ALARM_Disable();
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_MODE_UP_DOWN_LONG_PRESS)
    {
        /*
         * 展示モード
         * 現在時刻の10秒後をアラーム時刻として設定する。
         * 画面はCLOCK_DISPLAYのまま維持する。
         */
        if (RTC_APP_GetTime(&alarm_time) == false)
        {
            return;
        }

        alarm_time.second += 10U;

        if (alarm_time.second >= 60U)
        {
            alarm_time.second -= 60U;
            alarm_time.minute++;

            if (alarm_time.minute >= 60U)
            {
                alarm_time.minute = 0U;
                alarm_time.hour++;

                if (alarm_time.hour >= 24U)
                {
                    alarm_time.hour = 0U;
                }
            }
        }

        if (APP_ALARM_SetTime(&alarm_time) == false)
        {
            return;
        }

        /*
         * 展示時はスライドSWの状態にかかわらず
         * アラームを有効化する。
         */
        APP_ALARM_Enable();

        alarm_time_is_set = true;
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_MODE_LONG_PRESS)
    {
        alarm_time.hour = 0U;
        alarm_time.minute = 0U;
        alarm_time.second = 0U;

        setting_item = SETTING_ITEM_HOUR;
        current_state = APP_STATE_ALARM_SETTING;

        setting_value_visible = true;
        blink_update_tick = HAL_GetTick();

        display_update_required = true;
    }
    else if (event == INPUT_EVENT_UP_DOWN_LONG_PRESS)
    {
        if (RTC_APP_GetTime(&edit_time) == false)
        {
            return;
        }

        setting_item = SETTING_ITEM_HOUR;
        current_state = APP_STATE_TIME_SETTING;

        setting_value_visible = true;
        blink_update_tick = HAL_GetTick();

        display_update_required = true;
    }
    else
    {
        /* 状態遷移なし */
    }
}
/**
 * @brief アラーム設定状態の入力処理
 * @param event 入力イベント
 */
static void APP_CONTROLLER_ProcessAlarmSetting(InputEvent_t event)
{
    if (event == INPUT_EVENT_UP_PRESS)
    {
        APP_CONTROLLER_IncrementValue();
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_DOWN_PRESS)
    {
        APP_CONTROLLER_DecrementValue();
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_MODE_PRESS)
    {
        if (setting_item == SETTING_ITEM_HOUR)
        {
            setting_item = SETTING_ITEM_MINUTE;
        }
        else
        {
            alarm_time.second = 0U;

            if (APP_ALARM_SetTime(&alarm_time) == false)
            {
                return;
            }

            alarm_time_is_set = true;
            current_state = APP_STATE_CLOCK_DISPLAY;
        }

        display_update_required = true;
    }
    else
    {
        /* 状態遷移なし */
    }
}
/**
 * @brief 現在時刻設定状態の入力処理
 * @param event 入力イベント
 */
static void APP_CONTROLLER_ProcessTimeSetting(InputEvent_t event)
{
    if (event == INPUT_EVENT_UP_PRESS)
    {
        APP_CONTROLLER_IncrementValue();
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_DOWN_PRESS)
    {
        APP_CONTROLLER_DecrementValue();
        display_update_required = true;
    }
    else if (event == INPUT_EVENT_MODE_PRESS)
    {
        if (setting_item == SETTING_ITEM_HOUR)
        {
            setting_item = SETTING_ITEM_MINUTE;
        }
        else if (setting_item == SETTING_ITEM_MINUTE)
        {
            setting_item = SETTING_ITEM_SECOND;
        }
        else
        {
            if (RTC_APP_SetTime(&edit_time) == false)
            {
                return;
            }

            current_state = APP_STATE_CLOCK_DISPLAY;
        }

        display_update_required = true;
    }
    else
    {
        /* 状態遷移なし */
    }
}

/**
 * @brief 選択中の設定値を1増加する
 */
static void APP_CONTROLLER_IncrementValue(void)
{
    RTC_APP_Time *target_time;

    if (current_state == APP_STATE_ALARM_SETTING)
    {
        target_time = &alarm_time;
    }
    else if (current_state == APP_STATE_TIME_SETTING)
    {
        target_time = &edit_time;
    }
    else
    {
        return;
    }

    if (setting_item == SETTING_ITEM_HOUR)
    {
        if (target_time->hour >= 23U)
        {
            target_time->hour = 0U;
        }
        else
        {
            target_time->hour++;
        }
    }
    else if (setting_item == SETTING_ITEM_MINUTE)
    {
        if (target_time->minute >= 59U)
        {
            target_time->minute = 0U;
        }
        else
        {
            target_time->minute++;
        }
    }
    else
    {
        if (target_time->second >= 59U)
        {
            target_time->second = 0U;
        }
        else
        {
            target_time->second++;
        }
    }
}

/**
 * @brief 選択中の設定値を1減少する
 */
static void APP_CONTROLLER_DecrementValue(void)
{
    RTC_APP_Time *target_time;

    if (current_state == APP_STATE_ALARM_SETTING)
    {
        target_time = &alarm_time;
    }
    else if (current_state == APP_STATE_TIME_SETTING)
    {
        target_time = &edit_time;
    }
    else
    {
        return;
    }

    if (setting_item == SETTING_ITEM_HOUR)
    {
        if (target_time->hour == 0U)
        {
            target_time->hour = 23U;
        }
        else
        {
            target_time->hour--;
        }
    }
    else if (setting_item == SETTING_ITEM_MINUTE)
    {
        if (target_time->minute == 0U)
        {
            target_time->minute = 59U;
        }
        else
        {
            target_time->minute--;
        }
    }
    else
    {
        if (target_time->second == 0U)
        {
            target_time->second = 59U;
        }
        else
        {
            target_time->second--;
        }
    }
}

static bool APP_CONTROLLER_DisplayClock(void)
{
    RTC_APP_Time current_time={0};
    char upper_line[LCD_LINE_BUFFER_SIZE];
    char lower_line[LCD_LINE_BUFFER_SIZE];
    int32_t result;

    if (RTC_APP_GetTime(&current_time) == false)
    {
        return false;
    }

    if (alarm_time_is_set == true)
    {
        if (APP_ALARM_IsEnabled() == true)
        {
            result = snprintf(
                upper_line,
                sizeof(upper_line),
                "ALARM:ON %02u:%02u",
                (unsigned int)alarm_time.hour,
                (unsigned int)alarm_time.minute
            );
        }
        else
        {
            result = snprintf(
                upper_line,
                sizeof(upper_line),
                "ALARM:OFF %02u:%02u",
                (unsigned int)alarm_time.hour,
                (unsigned int)alarm_time.minute
            );
        }
    }
    else
    {
        result = snprintf(
            upper_line,
            sizeof(upper_line),
            "ALARM:NOT SET"
        );
    }

    if ((result < 0) ||
        (result >= (int32_t)sizeof(upper_line)))
    {
        return false;
    }

    result = snprintf(
        lower_line,
        sizeof(lower_line),
        "%02u:%02u:%02u",
        (unsigned int)current_time.hour,
        (unsigned int)current_time.minute,
        (unsigned int)current_time.second
    );

    if ((result < 0) ||
        (result >= (int32_t)sizeof(lower_line)))
    {
        return false;
    }

    LCD_WriteLine(0U, upper_line);
    LCD_WriteLine(1U, lower_line);

    return true;
}

static bool APP_CONTROLLER_DisplayAlarmSetting(void)
{
    char upper_line[LCD_LINE_BUFFER_SIZE];
    char lower_line[LCD_LINE_BUFFER_SIZE];
    int32_t result;

    if (setting_item == SETTING_ITEM_HOUR)
    {
        result = snprintf(
            upper_line,
            sizeof(upper_line),
            "SET ALARM HOUR"
        );
    }
    else
    {
        result = snprintf(
            upper_line,
            sizeof(upper_line),
            "SET ALARM MIN"
        );
    }

    if ((result < 0) ||
        (result >= (int32_t)sizeof(upper_line)))
    {
        return false;
    }

    result = snprintf(
        lower_line,
        sizeof(lower_line),
        "%02u:%02u:00",
        (unsigned int)alarm_time.hour,
        (unsigned int)alarm_time.minute
    );

    if ((result < 0) ||
        (result >= (int32_t)sizeof(lower_line)))
    {
        return false;
    }

    if (setting_value_visible == false)
    {
        if (setting_item == SETTING_ITEM_HOUR)
        {
            lower_line[0] = ' ';
            lower_line[1] = ' ';
        }
        else
        {
            lower_line[3] = ' ';
            lower_line[4] = ' ';
        }
    }

    LCD_WriteLine(0U, upper_line);
    LCD_WriteLine(1U, lower_line);

    return true;
}



static bool APP_CONTROLLER_DisplayTimeSetting(void)
{
    char upper_line[LCD_LINE_BUFFER_SIZE];
    char lower_line[LCD_LINE_BUFFER_SIZE];
    int32_t result;

    if (setting_item == SETTING_ITEM_HOUR)
    {
        result = snprintf(
            upper_line,
            sizeof(upper_line),
            "SET TIME HOUR"
        );
    }
    else if (setting_item == SETTING_ITEM_MINUTE)
    {
        result = snprintf(
            upper_line,
            sizeof(upper_line),
            "SET TIME MIN"
        );
    }
    else
    {
        result = snprintf(
            upper_line,
            sizeof(upper_line),
            "SET TIME SEC"
        );
    }

    if ((result < 0) ||
        (result >= (int32_t)sizeof(upper_line)))
    {
        return false;
    }

    result = snprintf(
        lower_line,
        sizeof(lower_line),
        "%02u:%02u:%02u",
        (unsigned int)edit_time.hour,
        (unsigned int)edit_time.minute,
        (unsigned int)edit_time.second
    );

    if ((result < 0) ||
        (result >= (int32_t)sizeof(lower_line)))
    {
        return false;
    }

    if (setting_value_visible == false)
    {
        if (setting_item == SETTING_ITEM_HOUR)
        {
            lower_line[0] = ' ';
            lower_line[1] = ' ';
        }
        else if (setting_item == SETTING_ITEM_MINUTE)
        {
            lower_line[3] = ' ';
            lower_line[4] = ' ';
        }
        else
        {
            lower_line[6] = ' ';
            lower_line[7] = ' ';
        }
    }

    LCD_WriteLine(0U, upper_line);
    LCD_WriteLine(1U, lower_line);

    return true;
}

static bool APP_CONTROLLER_UpdateDisplay(void)
{
    bool result;

    result = false;

    if (current_state == APP_STATE_CLOCK_DISPLAY)
    {
        result = APP_CONTROLLER_DisplayClock();
    }
    else if (current_state == APP_STATE_ALARM_SETTING)
    {
        result = APP_CONTROLLER_DisplayAlarmSetting();
    }
    else if (current_state == APP_STATE_TIME_SETTING)
    {
        result = APP_CONTROLLER_DisplayTimeSetting();
    }
    else
    {
        result = false;
    }

    if (result == true)
    {
        display_update_required = false;
    }

    return result;
}

void APP_CONTROLLER_Task(void)
{
    InputEvent_t event;

    event = APP_INPUT_GetEvent();

    if (event != INPUT_EVENT_NONE)
    {
        if (current_state == APP_STATE_CLOCK_DISPLAY)
        {
            APP_CONTROLLER_ProcessClockDisplay(event);
        }
        else if (current_state == APP_STATE_ALARM_SETTING)
        {
            APP_CONTROLLER_ProcessAlarmSetting(event);
        }
        else if (current_state == APP_STATE_TIME_SETTING)
        {
            APP_CONTROLLER_ProcessTimeSetting(event);
        }
        else
        {
            current_state = APP_STATE_CLOCK_DISPLAY;
            display_update_required = true;
        }
    }

    APP_CONTROLLER_UpdateBlink();

    /*
     * 時計表示中は定期更新する。
     */
    if (current_state == APP_STATE_CLOCK_DISPLAY)
    {
        if ((HAL_GetTick() - display_update_tick) >=
            CONTROLLER_DISPLAY_PERIOD_MS)
        {
            display_update_tick = HAL_GetTick();
            display_update_required = true;
        }
    }

    if (display_update_required == true)
    {
        if (APP_CONTROLLER_UpdateDisplay() == false)
        {
            LCD_WriteLine(0U, "RTC ERROR");

            LCD_WriteLine(1U, "");

            Error_Handler();
        }
    }
}

/**
 * @brief 設定値の点滅状態を更新する
 */
static void APP_CONTROLLER_UpdateBlink(void)
{
    uint32_t elapsed_time;

    if ((current_state != APP_STATE_ALARM_SETTING) &&
        (current_state != APP_STATE_TIME_SETTING))
    {
        setting_value_visible = true;
        return;
    }

    elapsed_time = HAL_GetTick() - blink_update_tick;

    if (setting_value_visible == true)
    {
        if (elapsed_time >= SETTING_BLINK_ON_TIME_MS)
        {
            setting_value_visible = false;
            blink_update_tick = HAL_GetTick();
            display_update_required = true;
        }
    }
    else
    {
        if (elapsed_time >= SETTING_BLINK_OFF_TIME_MS)
        {
            setting_value_visible = true;
            blink_update_tick = HAL_GetTick();
            display_update_required = true;
        }
    }
}
