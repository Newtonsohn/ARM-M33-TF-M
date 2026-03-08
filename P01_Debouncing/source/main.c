/* ------------------------------------------------------------------
 * --  _____       ______  _____                                    -
 * -- |_   _|     |  ____|/ ____|                                   -
 * --   | |  _ __ | |__  | (___    Institute of Embedded Systems    -
 * --   | | | '_ \|  __|  \___ \   Zurich University of             -
 * --  _| |_| | | | |____ ____) |  Applied Sciences                 -
 * -- |_____|_| |_|______|_____/   8401 Winterthur, Switzerland     -
 * ------------------------------------------------------------------
 * --
 * -- Project     : MC1 debouncing
 * -- Description : main for MC1 lab on debouncing                         
 * --------------------------------------------------------------- */


#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stm32f4xx_hal.h>
#include "display.h"
#include "mc_board.h"

#define BITMASK_KEY_0       0x01
#define BITMASK_KEY_1       0x02
#define BITMASK_KEY_2       0x04
#define BITMASK_KEY_3       0x08
#define BITMASK_KEY_ALL     0x0F

#define NR_OF_DIP_SWITCHES  4u
#define NR_SAMPLES          80  // set to 50 for stable generic debounce

#define GPIO_P9             (uint16_t)0x8000
#define GPIO_P10_to_P7      (uint16_t)0x0780


/* global variables ----------------------------------------------------------*/
static uint32_t myTicks = 0u;
static uint32_t lock_time = 0u;

/* typedef used for task 4.4 -------------------------------------------------*/
typedef struct {
    uint8_t samples[NR_SAMPLES];   // space to store the samples
    uint8_t write_index;           // index where next sample will be written
                                   // to array
} sample_buffer_t;

/* function prototypes -------------------------------------------------------*/
static uint8_t detect_switch_change_debounce(void);
static uint8_t detect_switch_change(void);
static uint8_t generic_debounce(sample_buffer_t *sample_buffer,
                                uint8_t new_sample);

static void init_system(void);

static void init_TIM4(void);

/* MAIN FUNCTION ------------------------------------------------------------ */
int main(void)
{ 
    uint8_t switch_change = 0xff;
    uint8_t count[NR_OF_DIP_SWITCHES];
    uint32_t i;

    GPIO_InitTypeDef    gpio_init_input;
    GPIO_InitTypeDef    gpio_init_output;

    /* additional variable definitions and initializations go here */
    /// STUDENTS: To be programmed





    /// END: To be programmed
    
    /* initialize the MCU infrastructure */
    init_system();
    init_TIM4();

    /* initialize counters */
    for (i = 0; i < NR_OF_DIP_SWITCHES; i++) {
      count[i] = 0u;
    }

    __HAL_RCC_GPIOA_RELEASE_RESET();
    __HAL_RCC_GPIOB_RELEASE_RESET();

    /* configure PE10 down to PE7 as inputs with pullups */
    gpio_init_input.Pin = GPIO_P10_to_P7;
    gpio_init_input.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOE, &gpio_init_input);

    /* configure PB6 as output --> monitor */
    gpio_init_output.Pin = GPIO_P9;
    gpio_init_output.Pull = GPIO_PULLUP;
    gpio_init_output.Speed = GPIO_SPEED_FREQ_LOW;
    gpio_init_output.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOE, &gpio_init_output);

    GPIOB->BSRR = 0x040; // hal_gpio_bit_set

    while (1) {
        switch (((uint16_t) GPIOF->IDR >> 3u) & 0x3){
            case    0x00:
                /* Task 4.2: Edge detection NO debounce */
                mc_led_set(LED0,PIN_SET);
                mc_led_set(LED1,PIN_RESET);
                switch_change = detect_switch_change();

                /* Start timer to wait before writing to display.
                   Otherwise long display delay will debounce the switches */
                if(switch_change != 0xFF){
                    mc_led_set(LED3,PIN_SET);
                    TIM4->CR1 |= TIM_CR1_CEN;
                }

                /* end delay for display */
                if(myTicks > 100){
                    TIM4->CR1 &= ~TIM_CR1_CEN;
                    mc_led_set(LED3,PIN_RESET);
                    lock_time = 0;
                    myTicks = 0;
                }

                break;
                
            case    0x01:
                /* Task 4.3: Edge detection WITH debounce */
                mc_led_set(LED0,PIN_RESET);
                mc_led_set(LED1,PIN_SET);
                switch_change = detect_switch_change_debounce();
            
                /* Allow writing to display after change of a switch*/
                if(switch_change != 0xFF){
                    mc_led_set(LED3,PIN_SET);
                    TIM4->CR1 |= TIM_CR1_CEN;
                }

                /* end delay for display */
                if(myTicks > 100){
                    TIM4->CR1 &= ~TIM_CR1_CEN;
                    mc_led_set(LED3,PIN_RESET);
                    lock_time = 0;
                    myTicks = 0;
                }
                
                break;
                
            default:
                /* Task 4.4: Edge detection WITH multiple extension boards */
                mc_led_set(LED0,PIN_SET);
                mc_led_set(LED1,PIN_SET);

                /// STUDENTS: To be programmed





                /// END: To be programmed

                break;
            }

        /* increment the appropriate counter if a key has been switched */
        if (switch_change < NR_OF_DIP_SWITCHES) {
            count[switch_change]++;
        }

        /* write to display after lock time */
        if(lock_time == 0){
            display_write_text_and_data(count);
            lock_time = 1;
        }
        
        if(myTicks >60000){
            myTicks = 0;
        }
    }
}

/**
 *  \brief  Evaluates dip switch changes on PB[3:0] since last function call.
 *
 *  Evaluates whether one of the dip switches has changed since the last call
 *  to this function. The function takes a sample of ports PB[3:0] and compares
 *  it to the sample values taken during the previous function call. In cases
 *  where more than one dip_switch has changed, only the changed dip_switch
 *  with the lowest index is returned. The others are ignored.
 *
 *  \param  none
 *  \return 00  --> change on PB0
 *          01  --> change on PB1
 *          02  --> change on PB2
 *          03  --> change on PB3
 *          FF  --> no change
 *
 */
uint8_t detect_switch_change(void)
{
    static uint8_t previous_switch_values = 0x00;
    uint8_t switch_values;
    uint8_t changing_bits;
    uint8_t ret_val;

    /* make function entry visible on oscilloscope */
    HAL_GPIO_TogglePin(GPIOE, GPIO_P9);

    switch_values = (uint8_t)((GPIOE->IDR) >> 7); // read GPIOE(10:7)
    changing_bits = previous_switch_values ^ switch_values;
    previous_switch_values = switch_values;

    /* This code could be moved to an own function to allow reuse.
       However this would make the pre-defined frame for the students more
       difficult to understand. */
    if (changing_bits & BITMASK_KEY_0) {
        ret_val = 0;
    } else if (changing_bits & BITMASK_KEY_1) {
        ret_val = 1;
    } else if (changing_bits & BITMASK_KEY_2) {
        ret_val = 2;
    } else if (changing_bits & BITMASK_KEY_3) {
        ret_val = 3;
    } else {
        ret_val = 0xFF;
    }
    return(ret_val);
}


/**
 *  \brief  Evaluates dip switch changes on PB[3:0] with debouncing.
 *
 *  The function keeps a window of the last NR_SAMPLES on port PB[3:0]. On each
 *  call a new sample is taken and the oldest sample is discarded. The window
 *  is then searched for rising and falling edges. The lowest index with an
 *  edge is returned. Other edges are ignored.
 *
 *  \param  none
 *  \return 00  --> change on PB0
 *          01  --> change on PB1
 *          02  --> change on PB2
 *          03  --> change on PB3
 *          FF  --> no change
 *
 */
static uint8_t detect_switch_change_debounce(void)
{
    /// STUDENTS: To be programmed





    /// END: To be programmed
}


/**
 *  \brief  Maintain sample history and look for edges with debouncing applied.
 *
 *  On each call the oldest sample is discarded and new_sample is added to the
 *  history. The history window is then searched for rising and falling edges.
 *  The lowest index with an edge is returned. Other edges are ignored.
 *
 *  \param  sample_buffer   pointer to a struct allocated by caller
 *                          The struct is organized as a ring buffer. It 
 *                          contains the sample history and an index where a
 *                          new sample shall be inserted.
 *                           
 *  \param  new_sample      The current 4-bit sample as read from the GPIO pins
 *
 *  \return 00  --> edge on bit0
 *          01  --> edge on bit1
 *          02  --> edge on bit2
 *          03  --> edge on bit3
 *          FF  --> no edge
 *
 */
static uint8_t generic_debounce(sample_buffer_t *sample_buffer,
                                uint8_t new_sample)
{
    /// STUDENTS: To be programmed





    /// END: To be programmed
}


/**
 *  \brief  performs all the configurations and initializations
 */
static void init_system(void)
{
    /* STM32F4xx HAL library initialization:
        - Configure the Flash prefetch, instruction and Data caches
        - Configure the Systick to generate an interrupt each 1 msec
        - Set NVIC Group Priority to 4
        - Global MSP (MCU Support Package) initialization
     */
    HAL_Init();

    /* Configure the system clock to 96 MHz */
    mc_board_sysclock_init();
    
    display_init();
    mc_board_init();

}

void init_TIM4(void)
{
    // enable TIM2 clock gating
    RCC -> APB1ENR |= RCC_APB1ENR_TIM4EN;

    //config tim4 with specific time base
    TIM4 -> PSC     =   96u;                // prescaler = 0
    TIM4 -> ARR     =   1000u;              // count to 72
    TIM4 -> CR1     |=  TIM_CR1_URS;        // Only counter overflow / underflow generates an update interrupt
    TIM4 -> DIER    |=  TIM_DIER_UIE;       // UIE: update interrupt enable
    TIM4 -> EGR     |=  TIM_EGR_UG;	        // UG: Update generation
    //TIM4 -> CR1   |=  TIM_CR1_CEN;        // enable

    NVIC_EnableIRQ(TIM4_IRQn); // enable the TIM4 IRQ
}


void TIM4_IRQHandler(void)
{
    myTicks++;
    TIM4->SR &= ~TIM_SR_UIF;    // reset the status register
}
