#ifndef LCD_H
#define LCD_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* LCD command definitions */
#define LCD_COMMAND_FUNCTION_SET_4BIT_2LINE   (0x28U)
#define LCD_COMMAND_DISPLAY_OFF               (0x08U)
#define LCD_COMMAND_DISPLAY_ON                (0x0CU)
#define LCD_COMMAND_CLEAR_DISPLAY             (0x01U)
#define LCD_COMMAND_ENTRY_MODE_SET            (0x06U)

/* LCD initialization data */
#define LCD_INITIALIZE_8BIT_MODE               (0x03U)
#define LCD_INITIALIZE_4BIT_MODE               (0x02U)

/* LCD delay times */
#define LCD_POWER_ON_WAIT_MS                   (50U)
#define LCD_FIRST_FUNCTION_WAIT_MS             (5U)
#define LCD_SECOND_FUNCTION_WAIT_MS            (1U)
#define LCD_COMMAND_WAIT_MS                    (1U)
#define LCD_CLEAR_WAIT_MS                      (2U)

bool LCD_Init(void);

void LCD_Clear(void);

void LCD_Home(void);

void LCD_SetCursor(uint8_t row, uint8_t col);

void LCD_WriteChar(char c);

void LCD_WriteString(const char *str);

void LCD_WriteLine(uint8_t row, const char line[16]);

void LCD_DisplayOn(void);

void LCD_DisplayOff(void);

#endif
