/* ------------------------------------------------------------------
 * --  _____       ______  _____                                    -
 * -- |_   _|     |  ____|/ ____|                                   -
 * --   | |  _ __ | |__  | (___    Institute of Embedded Systems    -
 * --   | | | '_ \|  __|  \___ \   Zurich University of             -
 * --  _| |_| | | | |____ ____) |  Applied Sciences                 -
 * -- |_____|_| |_|______|_____/   8401 Winterthur, Switzerland     -
 * ------------------------------------------------------------------
 * --
 * -- Project     : MC1 labs
 * -- Description : This module provides base functionality for the
 * --               MC1 filesystem board
 * --
 * -- $Id:          mc_board.h 2020-10-05 ruan $
 * -- $Revision:    1) 2024-05-17 kapd: unified clockconfig with mc_board.c$
 * --------------------------------------------------------------- */

#ifndef __mc_board_H
#define __mc_board_H

/** 
  * @brief  LED Bit SET and Bit RESET enumeration 
  */
typedef enum
{
  PIN_RESET = 0,
  PIN_SET
}PinState;

/** 
  * @brief  LED0...4 GPIO definition
  */
typedef enum
{
  LED0 = 0x0001,
  LED1 = 0x0002,
  LED2 = 0x0004,
  LED3 = 0x0008
}LED_Pin;

/** 
  * @brief  BUTTON0...4 GPIO definition 
  */
typedef enum
{
  BUTTON0 = 0x0001,
  BUTTON1 = 0x0002,
  BUTTON2 = 0x0004,
  BUTTON3 = 0x0008
}BUTTON_Pin;

/** 
  * @brief  SWITCH0...4 GPIO definition
  */
typedef enum
{
  SWITCH0 = 0x0008,
  SWITCH1 = 0x0010,
  SWITCH2 = 0x0020,
  SWITCH3 = 0x0040
}SWITCH_Pin;

/**
 * \brief  Sets the corresponding LED to the desired value
 * \param  LEDx   specifies the LED to be written. This parameter can be one of LEDx where x can be (0..3)
 * \param  PinState – specifies the value to be written to the selected bit. This parameter can be one of the GPIO_PinState enum values: GPIO_PIN_RESET: to clear the port pin GPIO_PIN_SET: to set the port pin
 * \retval None
 */
void mc_led_set(LED_Pin LEDx,PinState PinState);

/**
 * \brief  Sets the corresponding LED to the desired value
 * \param  SWITCHx   specifies the Switch to read. This parameter can be one of SWITCHx where x can be (0..3)
 * \retval The input port pin value.
 */
PinState mc_read_switch(SWITCH_Pin SWITCHx);

/**
 * \brief  Sets the corresponding LED to the desired value
 * \param  BUTTONx   specifies the Button to read. This parameter can be one of BUTTONx where x can be (0..3)
 * \retval The input port pin value.
 */
PinState mc_read_button(BUTTON_Pin BUTTONx);

/**
 * \brief Initialize the inputs and outputs of the MC1 filesystem board
 *        LEDs, switches and buttons
 *
 */
void mc_board_init(void);

/**
 * \brief  System Clock Configuration
 *         The system Clock is configured as follow :
 *            System Clock source            = PLL (HSE)
 *            SYSCLK(Hz)                     = 96000000
 *            HCLK(Hz)                       = 96000000
 *            AHB Prescaler                  = 1
 *            APB1 Prescaler                 = 4
 *            APB2 Prescaler                 = 2
 *            HSE Frequency(Hz)              = 8000000
 *            PLL_M                          = 4
 *            PLL_N                          = 192
 *            PLL_P                          = 4
 *            PLL_Q                          = 8
 *            VDD(V)                         = 3.3
 *            Main regulator output voltage  = Scale1 mode
 *            Flash Latency(WS)              = 5
 *         The LTDC Clock is configured as follow :
 *            PLLSAIN                        = 192
 *            PLLSAIR                        = 4
 *            PLLSAIDivR                     = 16
 * \param  None
 * \retval None
 */
void mc_board_sysclock_init(void);

/*
 *   \brief  Sets the MCO2 to out the SYSCLK to PC9 with a prescaler of 5
*/
void mc_board_mco2_setup(void);
#endif
