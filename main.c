#define F_CPU 8000000UL            /* Define CPU Frequency e.g. here 8MHz */
#include <avr/io.h>
#include <stdio.h>            /* Include AVR std. library file */
#include <util/delay.h>            /* Include Delay header file */

#define LCD_Dir  DDRB              /* Define LCD data port direction */
#define LCD_Port PORTB             /* Define LCD data port */
#define RS PB0                     /* Define Register Select pin */
#define EN PB1                     /* Define Enable signal pin */

#define BUTTON_PIN PINA
#define BUTTON_DDR DDRA
#define BUTTON_PORT PORTA
#define BUTTON1 PA0
#define BUTTON2 PA1
#define BUTTON3 PA2
#define BUTTON4 PA3

void LCD_Command(unsigned char cmnd)
{
	LCD_Port = (LCD_Port & 0x0F) | (cmnd & 0xF0); /* sending upper nibble */
	LCD_Port &= ~ (1 << RS);        /* RS=0, command reg. */
	LCD_Port |= (1 << EN);          /* Enable pulse */
	_delay_us(1);
	LCD_Port &= ~ (1 << EN);

	_delay_us(200);

	LCD_Port = (LCD_Port & 0x0F) | (cmnd << 4);  /* sending lower nibble */
	LCD_Port |= (1 << EN);
	_delay_us(1);
	LCD_Port &= ~ (1 << EN);
	_delay_ms(2);
}

void LCD_Char(unsigned char data) {
	LCD_Port = (LCD_Port & 0x0F) | (data & 0xF0); /* sending upper nibble */
	LCD_Port |= (1 << RS);        /* RS=1, data reg. */
	LCD_Port |= (1 << EN);
	_delay_us(1);
	LCD_Port &= ~ (1 << EN);

	_delay_us(200);

	LCD_Port = (LCD_Port & 0x0F) | (data << 4); /* sending lower nibble */
	LCD_Port |= (1 << EN);
	_delay_us(1);
	LCD_Port &= ~ (1 << EN);
	_delay_ms(2);
}

void LCD_Init(void) {            /* LCD Initialize function */
	LCD_Dir = 0xFF;            /* Make LCD port direction as o/p */
	_delay_ms(20);            /* LCD Power ON delay always >15ms */
	
	LCD_Command(0x02);        /* send for 4 bit initialization of LCD  */
	LCD_Command(0x28);              /* 2 line, 5*7 matrix in 4-bit mode */
	LCD_Command(0x0c);              /* Display on cursor off*/
	LCD_Command(0x06);              /* Increment cursor (shift cursor to right)*/
	LCD_Command(0x01);              /* Clear display screen*/
	_delay_ms(2);
}

void LCD_String(const char *str) {        /* Send string to LCD function */
	while (*str != '\0') {        /* Send each char of string till the NULL */
		LCD_Char(*str);
		str++;
	}
}

void LCD_String_xy(char row, char pos, const char *str) {    /* Send string to LCD with xy position */
	if (row == 0 && pos < 16)
	LCD_Command((pos & 0x0F) | 0x80);    /* Command of first row and required position<16 */
	else if (row == 1 && pos < 16)
	LCD_Command((pos & 0x0F) | 0xC0);    /* Command of second row and required position<16 */
	LCD_String(str);        /* Call LCD string function */
}

void LCD_Clear() {
	LCD_Command(0x01);        /* Clear display */
	_delay_ms(2);
	LCD_Command(0x80);        /* Cursor at home position */
}

void Init_Buttons() {
	BUTTON_DDR &= ~((1 << BUTTON1) | (1 << BUTTON2) | (1 << BUTTON3) | (1 << BUTTON4)); /* Set PA0, PA1, PA2, PA3 as input */
	BUTTON_PORT |= (1 << BUTTON1) | (1 << BUTTON2) | (1 << BUTTON3) | (1 << BUTTON4);   /* Enable pull-up resistors */
}

void Init_7Segment() {
	DDRD = 0xFF;  /* Set PORTC as output for 7-segment display */
    PORTD =0x3F;
}

void Display_7Segment(uint8_t num) {
	// Mapping for common cathode 7-segment display
	// ABCDEFG = dp,g,f,e,d,c,b,a
	uint8_t segment_map[10] = {
		0x3F, /* 0 */
		0x06, /* 1 */
		0x5B, /* 2 */
		0x4F, /* 3 */
		0x66, /* 4 */
		0x6D, /* 5 */
		0x7D, /* 6 */
		0x07, /* 7 */
		0x7F, /* 8 */
		0x6F  /* 9 */
	};

	PORTD = segment_map[num];
}

void Countdown_7Segment(uint8_t start) {
	const uint16_t total_time = (start + 1) * 300; // Total countdown time in milliseconds
	const uint16_t delay_per_count = 300; // 2 seconds delay per count

	for (int8_t i = start; i >= 0; i--) {
		Display_7Segment(i);
		char buffer[16];
		snprintf(buffer, sizeof(buffer), "REMAINING KM: %d", i);
		LCD_Clear();
		LCD_String_xy(0, 0, buffer);

		_delay_ms(delay_per_count);

		if (i == 0) {
			_delay_ms(200);  /* 1 second delay */
			LCD_Clear();
			LCD_String_xy(0, 0, "You have reached");
			LCD_String_xy(1, 0, "Your Destination");
		}
	}
}

int main() {
	LCD_Init();            /* Initialize LCD */
	LCD_Clear();
	
	Init_Buttons();        /* Initialize Buttons */
	Init_7Segment();       /* Initialize 7-Segment Display */
	
	LCD_String_xy(0, 0, "Welcome to");
	LCD_String_xy(1, 0, "Route Vision");

	uint8_t menu = 0;
	uint8_t prev_button1_state = 1;  /* Variable to track previous state of button 1 */
	uint8_t prev_button2_state = 1;  /* Variable to track previous state of button 2 */
	uint8_t prev_button3_state = 1;  /* Variable to track previous state of button 3 */
	uint8_t prev_button4_state = 1;  /* Variable to track previous state of button 4 */

	while (1) {
		if (!(BUTTON_PIN & (1 << BUTTON1)) && prev_button1_state) {   /* If button 1 is pressed */
			_delay_ms(50); /* Debounce delay */
			if (!(BUTTON_PIN & (1 << BUTTON1))) { /* Check again for stable state */
				if (menu == 0) {
					LCD_Clear();
					LCD_String_xy(0, 0, "MENU");
					menu = 1;
					} else if (menu == 1) {
					LCD_Clear();
					LCD_String_xy(0, 0, "BGM--HYD 7KM");
					LCD_String_xy(1, 0, "BGM--BLR 6KM");
					menu = 2;
					} else if (menu == 2 || menu == 3) {
					LCD_Clear();
					LCD_String_xy(0, 0, "MENU");
					menu = 1;
				}
				prev_button1_state = 0;  /* Update previous state to indicate button is pressed */
			}
			} else if (BUTTON_PIN & (1 << BUTTON1)) {
			prev_button1_state = 1;  /* Update previous state to indicate button is released */
		}

		if (!(BUTTON_PIN & (1 << BUTTON2)) && prev_button2_state) {   /* If button 2 is pressed */
			_delay_ms(50); /* Debounce delay */
			if (!(BUTTON_PIN & (1 << BUTTON2))) { /* Check again for stable state */
				if (menu == 1 || menu == 2) {
					LCD_Clear();
					LCD_String_xy(0, 0, "BGM--HYD 7KM");
					menu = 2;
				}
				while (!(BUTTON_PIN & (1 << BUTTON2))); /* Wait for button release */
			}
			prev_button2_state = 0;  /* Update previous state to indicate button is pressed */
			} else if (BUTTON_PIN & (1 << BUTTON2)) {
			prev_button2_state = 1;  /* Update previous state to indicate button is released */
		}

		if (!(BUTTON_PIN & (1 << BUTTON3)) && prev_button3_state) {   /* If button 3 is pressed */
			_delay_ms(50); /* Debounce delay */
			if (!(BUTTON_PIN & (1 << BUTTON3))) { /* Check again for stable state */
				if (menu == 1 || menu == 2) {
					LCD_Clear();
					LCD_String_xy(0, 0, "BGM--BLR 6KM");
					menu = 3;
				}
				while (!(BUTTON_PIN &(1 << BUTTON3))); /* Wait for button release */
			}
			prev_button3_state = 0;  /* Update previous state to indicate button is pressed */
			} else if (BUTTON_PIN & (1 << BUTTON3)) {
			prev_button3_state = 1;  /* Update previous state to indicate button is released */
		}

		if (!(BUTTON_PIN & (1 << BUTTON4)) && prev_button4_state) {   /* If button 4 is pressed */
			_delay_ms(50); /* Debounce delay */
			if (!(BUTTON_PIN & (1 << BUTTON4))) { /* Check again for stable state */
				if (menu == 2) { /* HYD option was selected */
					Countdown_7Segment(7);
					} else if (menu == 3) { /* BLR option was selected */
					Countdown_7Segment(6);
				}
				while (!(BUTTON_PIN & (1 << BUTTON4))); /* Wait for button release */
			}
			prev_button4_state = 0;  /* Update previous state to indicate button is pressed */
			} else if (BUTTON_PIN & (1 << BUTTON4)) {
			prev_button4_state = 1;  /* Update previous state to indicate button is released */
		}
	}
}

