/* ------------------------------------------------------------------
 * --  _____       ______  _____                                    -
 * -- |_   _|     |  ____|/ ____|                                   -
 * --   | |  _ __ | |__  | (___    Institute of Embedded Systems    -
 * --   | | | '_ \|  __|  \___ \   Zurich University of             -
 * --  _| |_| | | | |____ ____) |  Applied Sciences                 -
 * -- |_____|_| |_|______|_____/   8401 Winterthur, Switzerland     -
 * ------------------------------------------------------------------
 * --
 * -- Project     : MC1 lab - energy efficient sensors
 * -- Description : This modul handles the interface to the Display
 * --               on the Discovery board
 * --------------------------------------------------------------- */
 
#ifndef __DISPLAY_H
#define __DISPLAY_H

/**
 * @brief  Initialize the display and write the initial content
 * 
 * @param  None
 * @retval None
 */
 void display_init(void);
 
/**
 * @brief  write user text and x, y and z values to display
 * @note   range of integer value: -9999 ... 9999
 * @param  x, y, z: 16 bit integer values
 * @retval None
 */
 void display_write_text_and_data(uint8_t values[]);
 

/**
 * see header file
 */
void display_write_text(uint8_t line_nr, const char* out_text);

#endif
