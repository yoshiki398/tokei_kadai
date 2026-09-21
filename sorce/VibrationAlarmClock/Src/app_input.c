#include "app_input.h"

/* イベントキュー最大数 */
#define INPUT_EVENT_QUEUE_SIZE          (8U)

/* 入力サンプリング周期 */
#define INPUT_SAMPLE_PERIOD_MS          (1U)

/* 状態確定に必要な連続一致回数 */
#define INPUT_DEBOUNCE_COUNT            (20U)

/* 長押し判定時間 */
#define INPUT_LONG_PRESS_TIME_MS        (1500U)

/* 展示モード：3ボタン同時長押し時間 */
#define INPUT_DEMO_LONG_PRESS_TIME_MS   (2000U)

/**
 * @brief 1入力分の状態管理
 */
typedef struct
{
    GPIO_TypeDef *gpio_port;
    uint16_t gpio_pin;

    GPIO_PinState stable_state;
    GPIO_PinState sampled_state;

    uint8_t same_state_count;

    uint32_t press_start_tick;

    bool long_press_reported;
} InputControl_t;

static InputControl_t mode_button;
static InputControl_t up_button;
static InputControl_t down_button;
static InputControl_t slide_switch;

static InputEvent_t event_queue[INPUT_EVENT_QUEUE_SIZE];

static uint8_t event_write_index;
static uint8_t event_read_index;
static uint8_t event_count;

static uint32_t input_sample_tick;

static uint32_t up_down_press_start_tick;
static bool up_down_long_press_pending;
static bool up_down_long_press_reported;

static uint32_t mode_up_down_press_start_tick;
static bool mode_up_down_long_press_pending;
static bool mode_up_down_long_press_reported;

/**
 * @brief イベントをキューへ登録する
 */
static void APP_INPUT_PushEvent(InputEvent_t event)
{
    if (event == INPUT_EVENT_NONE)
    {
        return;
    }

    if (event_count >= INPUT_EVENT_QUEUE_SIZE)
    {
        return;
    }

    event_queue[event_write_index] = event;

    event_write_index++;

    if (event_write_index >= INPUT_EVENT_QUEUE_SIZE)
    {
        event_write_index = 0U;
    }

    event_count++;
}

/**
 * @brief 入力管理データを初期化する
 */
static void APP_INPUT_InitializeControl(
    InputControl_t *control,
    GPIO_TypeDef *gpio_port,
    uint16_t gpio_pin
)
{
    GPIO_PinState current_state;

    if (control == NULL)
    {
        return;
    }

    current_state = HAL_GPIO_ReadPin(gpio_port, gpio_pin);

    control->gpio_port = gpio_port;
    control->gpio_pin = gpio_pin;

    control->stable_state = current_state;
    control->sampled_state = current_state;

    control->same_state_count = 0U;
    control->press_start_tick = 0U;

    control->long_press_reported = false;
}

/**
 * @brief 入力状態確定時の処理
 */
static void APP_INPUT_ProcessStateChange(
    InputControl_t *control,
    GPIO_PinState new_state
)
{
    if (control == NULL)
    {
        return;
    }

    control->stable_state = new_state;

    if (control == &slide_switch)
    {
        if (new_state == GPIO_PIN_RESET)
        {
            APP_INPUT_PushEvent(INPUT_EVENT_SLIDE_ON);
        }
        else
        {
            APP_INPUT_PushEvent(INPUT_EVENT_SLIDE_OFF);
        }

        return;
    }

    /*
     * アクティブLow入力
     */
    if (new_state == GPIO_PIN_RESET)
    {
        control->press_start_tick = HAL_GetTick();
        control->long_press_reported = false;

        return;
    }

    /*
     * 解放時、長押し済みでなければ短押しイベント発行
     */
    if (control->long_press_reported == false)
    {
        if (control == &mode_button)
        {
            APP_INPUT_PushEvent(INPUT_EVENT_MODE_PRESS);
        }
        else if (control == &up_button)
        {
            APP_INPUT_PushEvent(INPUT_EVENT_UP_PRESS);
        }
        else if (control == &down_button)
        {
            APP_INPUT_PushEvent(INPUT_EVENT_DOWN_PRESS);
        }
        else
        {
            /* 対象外 */
        }
    }
}

/**
 * @brief 1入力分をサンプリングする
 */
static void APP_INPUT_SampleControl(InputControl_t *control)
{
    GPIO_PinState current_state;

    if (control == NULL)
    {
        return;
    }

    current_state = HAL_GPIO_ReadPin(
        control->gpio_port,
        control->gpio_pin
    );

    /*
     * 前回サンプルと同じ場合は連続一致回数を加算
     */
    if (current_state == control->sampled_state)
    {
        if (control->same_state_count < INPUT_DEBOUNCE_COUNT)
        {
            control->same_state_count++;
        }
    }
    else
    {
        control->sampled_state = current_state;
        control->same_state_count = 1U;
    }

    /*
     * 20回連続一致し、確定状態と異なる場合のみ状態更新
     */
    if (control->same_state_count >= INPUT_DEBOUNCE_COUNT)
    {
        if (control->sampled_state != control->stable_state)
        {
            APP_INPUT_ProcessStateChange(
                control,
                control->sampled_state
            );
        }

        control->same_state_count = INPUT_DEBOUNCE_COUNT;
    }
}

/**
 * @brief MODE長押し判定
 */
static void APP_INPUT_ProcessModeLongPress(void)
{
    uint32_t elapsed_time;

    if ((up_button.stable_state == GPIO_PIN_RESET) ||
        (down_button.stable_state == GPIO_PIN_RESET))
    {
        return;
    }

    if (mode_button.stable_state != GPIO_PIN_RESET)
    {
        return;
    }

    if (mode_button.long_press_reported == true)
    {
        return;
    }

    elapsed_time = HAL_GetTick() - mode_button.press_start_tick;

    if (elapsed_time >= INPUT_LONG_PRESS_TIME_MS)
    {
        APP_INPUT_PushEvent(INPUT_EVENT_MODE_LONG_PRESS);
        mode_button.long_press_reported = true;
    }
}

/**
 * @brief UP＋DOWN同時長押し判定
 */
static void APP_INPUT_ProcessUpDownLongPress(void)
{
    bool both_pressed;
    uint32_t elapsed_time;

    /* MODEも押されている場合は3ボタン同時押し判定を優先する */
    if (mode_button.stable_state == GPIO_PIN_RESET)
    {
        up_down_long_press_pending = false;
        up_down_long_press_reported = false;
        return;
    }

    both_pressed = false;

    if ((up_button.stable_state == GPIO_PIN_RESET) &&
        (down_button.stable_state == GPIO_PIN_RESET))
    {
        both_pressed = true;
    }

    if (both_pressed == false)
    {
        up_down_long_press_pending = false;
        up_down_long_press_reported = false;
        return;
    }

    if (up_down_long_press_pending == false)
    {
        up_down_press_start_tick = HAL_GetTick();
        up_down_long_press_pending = true;
        up_down_long_press_reported = false;
        return;
    }

    if (up_down_long_press_reported == true)
    {
        return;
    }

    elapsed_time = HAL_GetTick() - up_down_press_start_tick;

    if (elapsed_time >= INPUT_LONG_PRESS_TIME_MS)
    {
        APP_INPUT_PushEvent(INPUT_EVENT_UP_DOWN_LONG_PRESS);

        up_down_long_press_reported = true;

        up_button.long_press_reported = true;
        down_button.long_press_reported = true;
    }
}

/**
 * @brief MODE＋UP＋DOWN同時長押し判定
 */
static void APP_INPUT_ProcessModeUpDownLongPress(void)
{
    bool all_pressed;
    uint32_t elapsed_time;

    all_pressed = false;

    if ((mode_button.stable_state == GPIO_PIN_RESET) &&
        (up_button.stable_state == GPIO_PIN_RESET) &&
        (down_button.stable_state == GPIO_PIN_RESET))
    {
        all_pressed = true;
    }

    if (all_pressed == false)
    {
        mode_up_down_long_press_pending = false;
        mode_up_down_long_press_reported = false;
        return;
    }

    if (mode_up_down_long_press_pending == false)
    {
        mode_up_down_press_start_tick = HAL_GetTick();
        mode_up_down_long_press_pending = true;
        mode_up_down_long_press_reported = false;
        return;
    }

    if (mode_up_down_long_press_reported == true)
    {
        return;
    }

    elapsed_time = HAL_GetTick() - mode_up_down_press_start_tick;

    if (elapsed_time >= INPUT_DEMO_LONG_PRESS_TIME_MS)
    {
        APP_INPUT_PushEvent(INPUT_EVENT_MODE_UP_DOWN_LONG_PRESS);

        mode_up_down_long_press_reported = true;

        mode_button.long_press_reported = true;
        up_button.long_press_reported = true;
        down_button.long_press_reported = true;
    }
}

/**
 * @brief 入力モジュール初期化
 */
bool APP_INPUT_Init(void)
{
    uint8_t index;

    APP_INPUT_InitializeControl(
        &mode_button,
        MODE_SW_GPIO_Port,
        MODE_SW_Pin
    );

    APP_INPUT_InitializeControl(
        &up_button,
        UP_SW_GPIO_Port,
        UP_SW_Pin
    );

    APP_INPUT_InitializeControl(
        &down_button,
        DOWN_SW_GPIO_Port,
        DOWN_SW_Pin
    );

    APP_INPUT_InitializeControl(
        &slide_switch,
        ALARM_SW_GPIO_Port,
        ALARM_SW_Pin
    );

    for (index = 0U; index < INPUT_EVENT_QUEUE_SIZE; index++)
    {
        event_queue[index] = INPUT_EVENT_NONE;
    }

    event_write_index = 0U;
    event_read_index = 0U;
    event_count = 0U;

    input_sample_tick = HAL_GetTick();

    up_down_press_start_tick = 0U;
    up_down_long_press_pending = false;
    up_down_long_press_reported = false;

    mode_up_down_press_start_tick = 0U;
    mode_up_down_long_press_pending = false;
    mode_up_down_long_press_reported = false;

    return true;
}

/**
 * @brief 入力周期処理
 */
void APP_INPUT_Task(void)
{
    if ((HAL_GetTick() - input_sample_tick) < INPUT_SAMPLE_PERIOD_MS)
    {
        return;
    }

    input_sample_tick = HAL_GetTick();

    APP_INPUT_SampleControl(&mode_button);
    APP_INPUT_SampleControl(&up_button);
    APP_INPUT_SampleControl(&down_button);
    APP_INPUT_SampleControl(&slide_switch);

    APP_INPUT_ProcessModeUpDownLongPress();
    APP_INPUT_ProcessModeLongPress();
    APP_INPUT_ProcessUpDownLongPress();
}

/**
 * @brief 入力イベント取得
 */
InputEvent_t APP_INPUT_GetEvent(void)
{
    InputEvent_t event;

    if (event_count == 0U)
    {
        return INPUT_EVENT_NONE;
    }

    event = event_queue[event_read_index];

    event_read_index++;

    if (event_read_index >= INPUT_EVENT_QUEUE_SIZE)
    {
        event_read_index = 0U;
    }

    event_count--;

    return event;
}
