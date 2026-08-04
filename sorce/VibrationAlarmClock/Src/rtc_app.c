#include "rtc_app.h"
#include "rtc.h"

/**
 * @brief RTCアプリケーションを初期化する
 * @return true 初期化成功
 * @return false 初期化失敗
 */
bool RTC_APP_Init(void)
{
    RTC_APP_Time current_time;

    /*
     * RTCから時刻を読み出せることを確認する。
     */
    if (RTC_APP_GetTime(&current_time) == false)
    {
        return false;
    }

    return true;
}

/**
 * @brief RTCから現在時刻を取得する
 * @param time 取得した時刻の格納先
 * @return true 取得成功
 * @return false 取得失敗
 */
bool RTC_APP_GetTime(RTC_APP_Time *time)
{
    RTC_TimeTypeDef rtc_time;
    RTC_DateTypeDef rtc_date;
    HAL_StatusTypeDef status;

    if (time == NULL)
    {
        return false;
    }

    /*
     * バイナリ形式でRTC時刻を取得する。
     */
    status = HAL_RTC_GetTime(
        &hrtc,
        &rtc_time,
        RTC_FORMAT_BIN
    );

    if (status != HAL_OK)
    {
        return false;
    }

    /*
     * STM32のRTCでは、時刻取得後に日付を読み出して
     * シャドーレジスタを解放する必要がある。
     *
     * 今回は日付を使用しないが、この呼び出しは必要。
     */
    status = HAL_RTC_GetDate(
        &hrtc,
        &rtc_date,
        RTC_FORMAT_BIN
    );

    if (status != HAL_OK)
    {
        return false;
    }

    time->hour = rtc_time.Hours;
    time->minute = rtc_time.Minutes;
    time->second = rtc_time.Seconds;

    return true;
}

/**
 * @brief RTCへ現在時刻を設定する
 * @param time 設定する時刻
 * @return true 設定成功
 * @return false 設定失敗
 */
bool RTC_APP_SetTime(const RTC_APP_Time *time)
{
    RTC_TimeTypeDef rtc_time;
    HAL_StatusTypeDef status;

    if (time == NULL)
    {
        return false;
    }

    /*
     * 設定範囲を確認する。
     */
    if (time->hour > 23U)
    {
        return false;
    }

    if (time->minute > 59U)
    {
        return false;
    }

    if (time->second > 59U)
    {
        return false;
    }

    /*
     * 構造体を0クリアする。
     */
    rtc_time.Hours = 0U;
    rtc_time.Minutes = 0U;
    rtc_time.Seconds = 0U;
    rtc_time.TimeFormat = RTC_HOURFORMAT12_AM;
    rtc_time.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    rtc_time.StoreOperation = RTC_STOREOPERATION_RESET;

    rtc_time.Hours = time->hour;
    rtc_time.Minutes = time->minute;
    rtc_time.Seconds = time->second;

    /*
     * バイナリ形式でRTCへ時刻を書き込む。
     */
    status = HAL_RTC_SetTime(
        &hrtc,
        &rtc_time,
        RTC_FORMAT_BIN
    );

    if (status != HAL_OK)
    {
        return false;
    }

    return true;
}
