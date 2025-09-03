/****************************************************************
* Aalok Uprety
*****************************************************************/
#include <stdio.h>
#include "pic24_all.h"

// Output the square wave on RB2.
#define WAVEOUT (_LATB2)  
#define config_WAVEOUT() CONFIG_RB2_AS_DIG_OUTPUT()

// starting default period
#define ISR_PERIOD  (20)

void  config_TMR2(void) {
	T2CON = T2_OFF |		// timer off 
	T2_IDLE_CON |			// operate during sleep
	T2_GATE_OFF |			// gate time accumulation disabled
	T2_32BIT_MODE_OFF |		// do not run TMR2:TMR3 as a 32-bit timer
	T2_SOURCE_INT |			// internal clock source
	T2_PS_1_64;				// prescaler 1:64
	
	// Set PR2 to default period
	PR2 = msToU16Ticks(ISR_PERIOD, getTimerPrescale(T2CONbits)) - 1;
	 
	TMR2  = 0;				// start with a cleared Timer2 value
  	_T2IF = 0;				// clear timer interrupt flag
	_T2IP = 1;				// choose priority 1
	_T2IE = 1;				// enable timer interrupt
	
	T2CONbits.TON = 1;		// start timer
}

/* ISR for Timer3 */
void _ISR _T2Interrupt(void) {
	WAVEOUT = !WAVEOUT;	 // toggle output pin to generate a square wave
	update_state();		 // run state machine
	_T2IF = 0;			 // clear timer interrupt flag
}

/* State machine config */
// names of states
typedef enum  {
	STATE_Y1,
    STATE_Y2,
    STATE_Y3,
    STATE_Y4,
    STATE_Y5,
    STATE_Y6,
    STATE_Y7,
    STATE_Y8,
    STATE_Y9,
	
	STATE_20
} state_t;

/* State Machine */
void update_state(void) {
	static state_t e_state = STATE_Y1;
	switch(e_state) {
		case STATE_Y1:
			PR2 = msToU16Ticks(10, getTimerPrescale(T2CONbits));
			e_state = STATE_Y2;
			printf("1");
			break;
        case STATE_Y2:
			PR2 = msToU16Ticks(1, getTimerPrescale(T2CONbits));
			e_state = STATE_Y3;
			printf("2");
			break;
        case STATE_Y3:
			PR2 = msToU16Ticks(4, getTimerPrescale(T2CONbits));
			e_state = STATE_Y4;
			printf("3");
			break;
        case STATE_Y4:
			PR2 = msToU16Ticks(7, getTimerPrescale(T2CONbits));
			e_state = STATE_Y5;
			printf("4");
			break;
        case STATE_Y5:
			PR2 = msToU16Ticks(7, getTimerPrescale(T2CONbits));
			e_state = STATE_Y6;
			printf("5");
			break;
        case STATE_Y6:
			PR2 = msToU16Ticks(2, getTimerPrescale(T2CONbits));
			e_state = STATE_Y7;
			printf("6");
			break;
        case STATE_Y7:
			PR2 = msToU16Ticks(3, getTimerPrescale(T2CONbits));
			e_state = STATE_Y8;
			printf("7");
			break;
        case STATE_Y8:
			PR2 = msToU16Ticks(5, getTimerPrescale(T2CONbits));
			e_state = STATE_Y9;
			printf("8");
			break;
        case STATE_Y9:
			PR2 = msToU16Ticks(1, getTimerPrescale(T2CONbits));
			e_state = STATE_20;
			printf("9");
			break;
		  
		case STATE_20:
			PR2 = msToU16Ticks(20, getTimerPrescale(T2CONbits));
			e_state = STATE_Y1;
			printf("X\n");
			break;
		  
    default:
      ASSERT(0);
  }
}

int main (void) {
	configBasic(HELLO_MSG);
	config_WAVEOUT();
	config_TMR2();

	while (1) {
		IDLE();
	}
}

