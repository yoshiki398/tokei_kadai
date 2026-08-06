#include "app_alarm.h"

static RTC_APP_Time configured_alarm_time;
static bool alarm_enabled;
static bool alarm_running;
static uint32_t alarm_start_tick;
static bool alarm_running;
static bool alarm_match_latched;

#define ALARM_DURATION_MS    (20000U)

static bool APP_ALARM_IsTimeMatched(void);
static void APP_ALARM_Start(void);
static void APP_ALARM_Stop(void);

/**
 * @brief アラーム機能を初期化する
 * @return true 初期化成功
 * @return false 初期化失敗
 */
bool APP_ALARM_Init(void)
{
    configured_alarm_time.hour = 0U;
    configured_alarm_time.minute = 0U;
    configured_alarm_time.second = 0U;

    alarm_enabled = false;
    alarm_running = false;
    alarm_match_latched = false;

    alarm_start_tick = 0U;

    HAL_GPIO_WritePin(
        ERROR_LED_GPIO_Port,
        ERROR_LED_Pin,
        GPIO_PIN_RESET
    );

    return true;
}

/**
 * @brief アラーム時刻を設定する
 * @param alarm_time 設定するアラーム時刻
 * @return true 設定成功
 * @return false 設定値不正
 */
bool APP_ALARM_SetTime(
    const RTC_APP_Time *alarm_time
)
{
    if (alarm_time == NULL)
    {
        return false;
    }

    if (alarm_time->hour > 23U)
    {
        return false;
    }

    if (alarm_time->minute > 59U)
    {
        return false;
    }

    /*
     * アラーム秒は仕様上00固定。
     */
    configured_alarm_time.hour = alarm_time->hour;
    configured_alarm_time.minute = alarm_time->minute;
    configured_alarm_time.second = 0U;

    return true;
}

/**
 * @brief 設定済みアラーム時刻を取得する
 * @param alarm_time アラーム時刻の格納先
 * @return true 取得成功
 * @return false 引数不正
 */
bool APP_ALARM_GetTime(
    RTC_APP_Time *alarm_time
)
{
    if (alarm_time == NULL)
    {
        return false;
    }

    alarm_time->hour = configured_alarm_time.hour;
    alarm_time->minute = configured_alarm_time.minute;
    alarm_time->second = configured_alarm_time.second;

    return true;
}

/**
 * @brief アラーム機能を有効にする
 */
void APP_ALARM_Enable(void)
{
    alarm_enabled = true;
}

/**
 * @brief アラーム有効状態を取得する
 * @return true 有効
 * @return false 無効
 */
bool APP_ALARM_IsEnabled(void)
{
    return alarm_enabled;
}

/**
 * @brief アラーム周期処理
 *
 * @note
 * 現時点では未実装。
 * 次工程でRTC比較とモータ制御を追加する。
 */
/**
 * @brief アラーム周期処理
 */
void APP_ALARM_Task(void)
{
    bool time_matched;

    if (alarm_enabled == false)
    {
        return;
    }

    if (alarm_running == true)
    {
        if ((HAL_GetTick() - alarm_start_tick) >= ALARM_DURATION_MS)
        {
            APP_ALARM_Stop();
        }

        return;
    }

    time_matched = APP_ALARM_IsTimeMatched();

    if (time_matched == false)
    {
        /*
         * 一致時刻を抜けたら、次回の一致を許可する。
         */
        alarm_match_latched = false;
        return;
    }

    if (alarm_match_latched == true)
    {
        return;
    }

    alarm_match_latched = true;
    APP_ALARM_Start();
}

/**
 * @brief 現在時刻とアラーム時刻の一致を確認する
 * @return true 一致
 * @return false 不一致またはRTC取得失敗
 */
static bool APP_ALARM_IsTimeMatched(void)
{
    RTC_APP_Time current_time;

    if (RTC_APP_GetTime(&current_time) == false)
    {
        return false;
    }

    if (current_time.hour != configured_alarm_time.hour)
    {
        return false;
    }

    if (current_time.minute != configured_alarm_time.minute)
    {
        return false;
    }

    if (current_time.second != configured_alarm_time.second)
    {
        return false;
    }

    return true;
}
/**
 * @brief アラーム動作を開始する
 */
static void APP_ALARM_Start(void)
{
    alarm_running = true;
    alarm_start_tick = HAL_GetTick();

    HAL_GPIO_WritePin(
        ERROR_LED_GPIO_Port,
        ERROR_LED_Pin,
        GPIO_PIN_SET
    );
}

/**
 * @brief アラーム動作を停止する
 */
static void APP_ALARM_Stop(void)
{
    alarm_running = false;

    HAL_GPIO_WritePin(
        ERROR_LED_GPIO_Port,
        ERROR_LED_Pin,
        GPIO_PIN_RESET
    );
}
void APP_ALARM_Disable(void)
{
    alarm_enabled = false;
    alarm_match_latched = false;

    APP_ALARM_Stop();
}
