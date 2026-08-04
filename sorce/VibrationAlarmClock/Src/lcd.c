#include "lcd.h"

#define LCD_COMMAND_RETURN_HOME                (0x02U)

#define LCD_COLUMN_COUNT                       (16U)
#define LCD_FIRST_LINE_ADDRESS                 (0x00U)
#define LCD_SECOND_LINE_ADDRESS                (0x40U)
#define LCD_COMMAND_SET_DDRAM_ADDRESS          (0x80U)
/**
 * @brief LCDのEnable信号へ取り込みパルスを出力する
 */
static void LCD_EnablePulse(void)
{
    /*
     * E端子をHighにして、LCDへデータ取り込みを通知する。
     */
    HAL_GPIO_WritePin(LCD_E_GPIO_Port, LCD_E_Pin, GPIO_PIN_SET);

    /*
     * SYSCLK=8MHzの場合、1サイクルは約125ns。
     * HAL_GPIO_WritePin()自体にも処理時間があるが、
     * 最低High時間を確実に満たすためNOPを追加する。
     */
    __NOP();
    __NOP();
    __NOP();
    __NOP();

    /*
     * E端子の立下りでデータがLCDへ取り込まれる。
     */
    HAL_GPIO_WritePin(LCD_E_GPIO_Port, LCD_E_Pin, GPIO_PIN_RESET);

    /*
     * 次のデータ設定までの余裕時間。
     */
    __NOP();
    __NOP();
    __NOP();
    __NOP();
}

/**
 * @brief LCDのDB4～DB7へ4ビットデータを出力する
 * @param data 下位4ビットに送信値を格納する
 */
static void LCD_Send4Bit(uint8_t data)
{
    /* DB4 */
    if ((data & 0x01U) != 0U)
    {
        HAL_GPIO_WritePin(LCD_D4_GPIO_Port, LCD_D4_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(LCD_D4_GPIO_Port, LCD_D4_Pin, GPIO_PIN_RESET);
    }

    /* DB5 */
    if ((data & 0x02U) != 0U)
    {
        HAL_GPIO_WritePin(LCD_D5_GPIO_Port, LCD_D5_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(LCD_D5_GPIO_Port, LCD_D5_Pin, GPIO_PIN_RESET);
    }

    /* DB6 */
    if ((data & 0x04U) != 0U)
    {
        HAL_GPIO_WritePin(LCD_D6_GPIO_Port, LCD_D6_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(LCD_D6_GPIO_Port, LCD_D6_Pin, GPIO_PIN_RESET);
    }

    /* DB7 */
    if ((data & 0x08U) != 0U)
    {
        HAL_GPIO_WritePin(LCD_D7_GPIO_Port, LCD_D7_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(LCD_D7_GPIO_Port, LCD_D7_Pin, GPIO_PIN_RESET);
    }

    /* LCDへデータを取り込ませる */
    LCD_EnablePulse();
}

/**
 * @brief LCDへ8ビットデータを4ビットずつ送信する
 * @param data 送信する8ビットデータ
 * @param is_data true：文字データ、false：コマンド
 */
static void LCD_Write8Bit(uint8_t data, bool is_data)
{
    uint8_t upper_data;
    uint8_t lower_data;

    /* RS端子を設定する */
    if (is_data == true)
    {
        HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_RESET);
    }

    /* 上位4ビットを下位側へ移動する */
    upper_data = (uint8_t)((data >> 4U) & 0x0FU);

    /* 下位4ビットを取り出す */
    lower_data = (uint8_t)(data & 0x0FU);

    /* 上位4ビットを先に送信する */
    LCD_Send4Bit(upper_data);

    /* 下位4ビットを送信する */
    LCD_Send4Bit(lower_data);
}

/**
 * @brief LCDへコマンドを送信する
 * @param command 送信するコマンド
 */
static void LCD_SendCommand(uint8_t command)
{
    /* RSをLowにして、コマンドとして送信する */
    LCD_Write8Bit(command, false);

    /*
     * 通常コマンドの実行時間を考慮して待機する。
     * HAL_Delayは1ms単位のため、余裕を持って1ms待つ。
     */
    HAL_Delay(1U);
}

/**
 * @brief LCDへ文字データを送信する
 * @param data 送信する文字データ
 */
static void LCD_SendData(uint8_t data)
{
    /* RSをHighにして、文字データとして送信する */
    LCD_Write8Bit(data, true);

    /*
     * 文字データ書き込み完了まで待機する。
     */
    HAL_Delay(1U);
}

/**
 * @brief LCDを4ビット・2行表示モードで初期化する
 * @return true 初期化シーケンス送信完了
 *
 * @note
 * R/W端子をGNDへ固定しているため、LCDから応答を読み出せない。
 * 戻り値trueは、LCDの動作確認ではなく初期化シーケンスの送信完了を示す。
 */
bool LCD_Init(void)
{
    /*
     * LCD制御端子を初期状態へ設定する。
     * RSはコマンド選択、Eおよびデータ線はLowとする。
     */
    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_E_GPIO_Port, LCD_E_Pin, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(LCD_D4_GPIO_Port, LCD_D4_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D5_GPIO_Port, LCD_D5_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D6_GPIO_Port, LCD_D6_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D7_GPIO_Port, LCD_D7_Pin, GPIO_PIN_RESET);

    /*
     * 電源投入後、LCD内部回路が安定するまで待機する。
     * データシートの初期化条件に対して余裕を持たせる。
     */
    HAL_Delay(LCD_POWER_ON_WAIT_MS);

    /*
     * 初期状態ではLCDが8ビットモードになっている可能性がある。
     * 0x03を3回、上位4ビットとして送信して8ビットモードを確定させる。
     */
    LCD_Send4Bit(LCD_INITIALIZE_8BIT_MODE);
    HAL_Delay(LCD_FIRST_FUNCTION_WAIT_MS);

    LCD_Send4Bit(LCD_INITIALIZE_8BIT_MODE);
    HAL_Delay(LCD_SECOND_FUNCTION_WAIT_MS);

    LCD_Send4Bit(LCD_INITIALIZE_8BIT_MODE);
    HAL_Delay(LCD_SECOND_FUNCTION_WAIT_MS);

    /*
     * 0x02を送信し、4ビットインターフェースへ切り替える。
     * ここまでは8ビット単位のLCD_Write8Bit()を使用しない。
     */
    LCD_Send4Bit(LCD_INITIALIZE_4BIT_MODE);
    HAL_Delay(LCD_COMMAND_WAIT_MS);

    /*
     * 4ビット、2行表示、5×8ドットフォントへ設定する。
     */
    LCD_SendCommand(LCD_COMMAND_FUNCTION_SET_4BIT_2LINE);

    /*
     * 初期化中の不要な表示を防ぐため、一度表示をOFFにする。
     */
    LCD_SendCommand(LCD_COMMAND_DISPLAY_OFF);

    /*
     * 表示内容を消去する。
     * Clear Displayは通常コマンドより実行時間が長いため、
     * LCD_SendCommand()内の1msに加えて待機時間を追加する。
     */
    LCD_SendCommand(LCD_COMMAND_CLEAR_DISPLAY);
    HAL_Delay(LCD_CLEAR_WAIT_MS);

    /*
     * 文字書き込み後にカーソル位置を右へ移動し、
     * 表示全体はシフトさせない設定とする。
     */
    LCD_SendCommand(LCD_COMMAND_ENTRY_MODE_SET);

    /*
     * 表示ON、カーソルOFF、カーソル点滅OFFへ設定する。
     * 設定値の点滅はソフトウェアで文字を消去して実現する。
     */
    LCD_SendCommand(LCD_COMMAND_DISPLAY_ON);

    return true;
}

/**
 * @brief LCDの表示内容をすべて消去する
 */
void LCD_Clear(void)
{
    /*
     * Clear Displayコマンドを送信する。
     * DDRAMの内容を空白へ変更し、カーソル位置を先頭へ戻す。
     */
    LCD_SendCommand(LCD_COMMAND_CLEAR_DISPLAY);

    /*
     * Clear Displayは通常コマンドより処理時間が長いため、
     * 追加で待機する。
     */
    HAL_Delay(LCD_CLEAR_WAIT_MS);
}

/**
 * @brief LCDのカーソル位置を先頭へ戻す
 */
void LCD_Home(void)
{
    /*
     * Return Homeコマンドを送信する。
     * 表示内容は消去せず、カーソル位置を先頭へ戻す。
     */
    LCD_SendCommand(LCD_COMMAND_RETURN_HOME);

    /*
     * Return Homeは通常コマンドより処理時間が長いため、
     * 追加で待機する。
     */
    HAL_Delay(LCD_CLEAR_WAIT_MS);
}

/**
 * @brief LCD表示を有効にする
 */
void LCD_DisplayOn(void)
{
    /*
     * 表示ON、カーソルOFF、点滅OFFに設定する。
     */
    LCD_SendCommand(LCD_COMMAND_DISPLAY_ON);
}

/**
 * @brief LCD表示を無効にする
 */
void LCD_DisplayOff(void)
{
    /*
     * 表示をOFFにする。
     * DDRAM内の文字データは保持される。
     */
    LCD_SendCommand(LCD_COMMAND_DISPLAY_OFF);
}

/**
 * @brief LCDのカーソル位置を設定する
 * @param row 行番号。0：上段、1：下段
 * @param col 列番号。0～15
 */
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address;

    if (col >= LCD_COLUMN_COUNT)
    {
        col = LCD_COLUMN_COUNT - 1U;
    }

    if (row == 0U)
    {
        address = (uint8_t)LCD_FIRST_LINE_ADDRESS  + col;
    }
    else
    {
        address = (uint8_t)(LCD_SECOND_LINE_ADDRESS  + col);
    }

    LCD_SendCommand((uint8_t)(LCD_COMMAND_SET_DDRAM_ADDRESS  | address));
}

/**
 * @brief LCDへ1文字を表示する
 * @param character 表示する文字
 */
void LCD_WriteChar(char character)
{
    LCD_SendData((uint8_t)character);
}

/**
 * @brief LCDへ文字列を表示する
 * @param text NULL終端文字列
 */
void LCD_WriteString(const char *text)
{
    if (text == NULL)
    {
        return;
    }

    while (*text != '\0')
    {
        LCD_WriteChar(*text);
        text++;
    }
}

/**
 * @brief LCDの指定行へ16文字分を書き込む
 * @param row 行番号
 * @param line 表示文字列
 */
void LCD_WriteLine(uint8_t row, const char *line)
{
    uint8_t index;

    LCD_SetCursor(row, 0U);

    if (line == NULL)
    {
        for (index = 0U; index < LCD_COLUMN_COUNT; index++)
        {
            LCD_WriteChar(' ');
        }

        return;
    }

    index = 0U;

    /*
     * NULL終端まで表示する。
     */
    while ((*line != '\0') && (index < LCD_COLUMN_COUNT))
    {
        LCD_WriteChar(*line);

        line++;
        index++;
    }

    /*
     * 残りを空白で埋める。
     */
    while (index < LCD_COLUMN_COUNT)
    {
        LCD_WriteChar(' ');
        index++;
    }
}
