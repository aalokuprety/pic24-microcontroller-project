/****************************************************************
* Aalok Uprety
*****************************************************************
* A state machine using timer and change notification interrupts
*****************************************************************
* Start: 
* 
* 
* 
* 
* 
*		 
*****************************************************************/
#include <stdio.h>
#include "pic24_all.h"

void update_state(void);

/* LED config */
#define config_LED1() CONFIG_RB14_AS_DIG_OUTPUT()
#define LED1 (_LATB14)

/* Pushbutton (PB) config */
void config_PB()  {
	CONFIG_RB13_AS_DIG_INPUT();
	ENABLE_RB13_PULLUP();
	DELAY_US(1);			// give the pullup time to take effect.
}
# define PB_PRESSED()   (_RB13 == 0)
# define PB_RELEASED()  (_RB13 == 1)

/* Switch config */
void config_SW()  {
	CONFIG_RB12_AS_DIG_INPUT();
	ENABLE_RB12_PULLUP();
	DELAY_US(1);			// give the pullup time to take effect.
}
#define SW (_RB12)

/* Change notification interrupt config */
void config_CN(void) {
	ENABLE_RB13_CN_INTERRUPT();
	_CNIF = 0;				// clear interrupt flag
	_CNIP = 1;				// choose priority 1
	_CNIE = 1;				// enable interrupt
}

/* Timer 3 config */
void config_TMR3(void) {
	T2CONbits.T32 = 0;		// turn off 32-bit mode
	
	T3CON = T3_OFF |		// timer off 
	T3_IDLE_CON |			// operate during sleep
	T3_GATE_OFF |			// gate time accumulation disabled
	T3_SOURCE_INT |			// internal clock source
	T3_PS_1_256;			// prescaler 1:256
  
	_T3IF = 0;				// clear timer interrupt flag
	_T3IP = 1;				// choose priority 1
	_T3IE = 1;				// enable timer interrupt
}

/* Arm Timer */
void timer3_arm(uint16_t u16_time_ms) {
	_T3IF = 0;				// clear timer interrupt flag
	PR3 = msToU16Ticks(u16_time_ms, getTimerPrescale(T3CONbits)) - 1; 
	TMR3 = 0;				// zero timer
	T3CONbits.TON = 1;		// start timer
}

/* ISR for CN interrupts */
void _ISR _CNInterrupt(void) {
	_CNIF = 0;					// clear CN interrupt flag
	_CNIE = 0;					// disable CN interrupt
	timer3_arm(DEBOUNCE_DLY);	// arm timer
}

/* ISR for Timer3 */
void _ISR _T3Interrupt(void) {
	_T3IF = 0;			// clear timer interrupt flag			
	T3CONbits.TON = 0;	// stop timer
	_CNIF = 0;			// clear CN interrupt in case switch bounce set it
	_CNIE = 1;			// re-enable CN interrupts
	update_state();		// run the state machine
}

/* State machine config */
// names of states
typedef enum  { 
	RELEASED_1,
    PRESSED_1,
    RELEASED_2,
    PRESSED_2,
    RELEASED_3,
    RELEASED_6,
    PRESSED_3,
    RELEASED_4,
    PRESSED_4,
    RELEASED_5,
    PRESSED_5
} state_t;

// state descriptions
const char* apsz_state_names[] = {		
	"RELEASED_1 - LED is ON",
    "PRESSED_1 - LED IS ON",
    "RELEASED_2 - LED IS OFF",
    "PRESSED_2 - LED IS OFF",
    "RELEASED_3 - LED BLINKS TWICE",
    "RELEASED_6 - LED IS OFF",
    "PRESSED_3 - BLINK",
    "RELEASED_4 - LED BLIINK RAPIDLY",
    "PRESSED_4 - LED START BLINKING",
    "RELEASED_5 - LED STOP BLINKING",
    "PRESSED_5 - LED IS ON"

};

// prints state descriptions
void print_state(state_t e_state) {		
	static state_t e_last_state;
	if (e_state != e_last_state) {			// only print if the state changes
		e_last_state = e_state;
		printf("%s\n", apsz_state_names[e_state]);
	}
}

/* State Machine */
void update_state(void) {
	static state_t e_state = RELEASED_1;	// starting state
	static uint16_t u16_led_toggles;		// 2 toggles = 1 blink

	switch (e_state) {
    case RELEASED_1:
        LED1 = 1;
        if (PB_PRESSED()) {
            e_state = PRESSED_1;
        }
        break;
        
    case PRESSED_1:
        if (PB_RELEASED()) {
            e_state = RELEASED_2;
            LED1 = 0;
        }
        break;
        
    case RELEASED_2:
        if (PB_PRESSED()) {
            e_state = PRESSED_2;
        }
        break;
        
    case PRESSED_2:
        if (PB_RELEASED()) {
            u16_led_toggles = 0;
            e_state = RELEASED_3;
            LED1 = 1;  
            timer3_arm(250);
        }
        break;
        
    case RELEASED_3:
        LED1 = !LED1;
        u16_led_toggles++;
        printf("toggles = %d\n", u16_led_toggles);
        timer3_arm(250);
        if(u16_led_toggles >= 4) {
            e_state = RELEASED_6;
            LED1 = 0;
        }
        break;
        
    case RELEASED_6:
        if(PB_PRESSED()) {
            e_state = PRESSED_3;
            timer3_arm(250);
        }
        break;
        
    case PRESSED_3:
        LED1 = !LED1;
        timer3_arm(250);
        LED1 = !LED1;
        if(PB_RELEASED() && !SW) {
            e_state = RELEASED_1;
            LED1 = 1;
        }
        else if (PB_RELEASED() && SW) {
            e_state = RELEASED_4;
            timer3_arm(100);
        }
        break;
        
    case RELEASED_4:
        if (PB_PRESSED()) {
            e_state = PRESSED_4;
            timer3_arm(100);
        }
        else {
            LED1 = !LED1;
            timer3_arm(100);
        }
        break;
        
    case PRESSED_4:
        if (PB_RELEASED()) {
            e_state = RELEASED_5;
            LED1 = 0;
        }
        else {
            LED1 = !LED1;
            timer3_arm(100);
        }
        break;
        
    case RELEASED_5:
        if(PB_PRESSED()) {
            e_state = PRESSED_5;
            LED1 = 1;
        }
        break;
        
    case PRESSED_5:
        if(PB_RELEASED()) {
            e_state = RELEASED_1;
            LED1 = 1;
        }
        break;



		default:
			ASSERT(0);		// something's wrong - we're not in a state
	}
	print_state(e_state);
}

int main(void) {
	/* Hardware config */
	configBasic(HELLO_MSG);
	config_PB();
	config_SW();
	config_LED1();
	config_TMR3();
	config_CN();

	printf("%s\n", apsz_state_names[0]);
	 LED1 = 1;
	while (1) {
		IDLE();
	}
}
