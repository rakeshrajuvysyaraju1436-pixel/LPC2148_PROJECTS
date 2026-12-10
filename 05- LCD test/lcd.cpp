#include <LPC214x.h>

/*LCD CONNECTION DETAILS
LCD is operated in 8-bit mode.

LPC2148 Pin          LCD Pin
-----------------------------
P0.8  - P0.15   -->  D0 - D7
P0.16           -->  RS
P0.17           -->  RW
P0.18           -->  EN

RS = Register Select
RS = 0 --> Command Register
RS = 1 --> Data Register

RW = Read/Write
RW = 0 --> Write operation
RW = 1 --> Read operation

EN = Enable
A High-to-Low pulse on EN causes the LCD to latch the data/command.
*/

/* 
Write an ECP to develop the driver for 16*2 alphanumeric LCD.
	a) To display a character
	b) To display a string
	c) To display an integer
	d) To display float number up to three decimal places.
	e) To display any custom character. 
*/

#define LCD_DATA   8        // LCD D0 starts from P0.8
#define LCD_RS     16       // LCD RS connected to P0.16
#define LCD_RW     17       // LCD RW connected to P0.17
#define LCD_EN     18       // LCD EN connected to P0.18


//FUNCTION PROTOTYPES
void delay_us(unsigned int);
void delay_ms(unsigned int);

void WriteLCD(unsigned char);
void CmdLCD(unsigned char);
void InitLCD(void);
void CharLCD(unsigned char);
void StrLCD(char *);
void IntLCD(int);
void FloatLCD(float, unsigned char);
void BuildCGRAM(unsigned char *, unsigned char);


/*
CUSTOM CHARACTER DATA:
HD44780-compatible LCDs provide CGRAM (Character Generator RAM)
for storing user-defined characters.

Each custom character requires 8 bytes.

Here:
24 bytes = 3 custom characters   8 bytes
Only the lower 5 bits of each byte are normally used because
a standard LCD character matrix is 5   8 pixels.
*/

unsigned char cgramLUT[24] =
{
    /* Custom Character 0 */
    0x1D,0x05,0x05,0x1F,0x14,0x14,0x17,0x00,

    /* Custom Character 1 */
    0x15,0x15,0x15,0x1F,0x04,0x04,0x04,0x00,

    /* Custom Character 2 */
    0x04,0x0A,0x04,0x1F,0x04,0x0A,0x11,0x00
};


int main()
{
    //Initialize LCD GPIO pins and configure LCD.
    InitLCD();


		//Display a single ASCII character. 'A' has ASCII value 65 (0x41).
    CharLCD('A');		//CharLCD(65);	//CharLCD(0x41);
    delay_ms(1000);

		//Clears the LCD and returns the cursor to the home position.
    CmdLCD(0x01);

    //Display string.
    StrLCD("SRKR CLG");
    delay_ms(1000);


    //Move cursor to second line first position.
    CmdLCD(0xC0);
		//display integer value
    IntLCD(1234);
    delay_ms(1000);

    //Clear LCD
    CmdLCD(0xC8);

		//Display a negative integer.
    IntLCD(-1234);
    delay_ms(1000);


    //Clear LCD
    CmdLCD(0x01);

		//Display floating-point value.
    FloatLCD(123.456, 3);
    delay_ms(1000);

    //Clear LCD
    CmdLCD(0x01);
	


		//Load 24 bytes into LCD CGRAM.
		// 24 bytes represent three custom characters.
    BuildCGRAM(cgramLUT, 24);
	while(1)
	{
		CmdLCD(0x80);
    //Display first custom character stored at CGRAM location starting from 0x40.
    CharLCD(0);	//0x40 + (8xindex) = 0x40+(8x0) = 0x40
		delay_ms(500);
		//Display first custom character stored at CGRAM location starting from 0x48.
    CharLCD(1); //0x40 + (8xindex) = 0x40+(8x1) = 0x48
		delay_ms(500);
		//Display first custom character stored at CGRAM location starting from 0x50.
    CharLCD(2); //0x40 + (8xindex) = 0x40+(8x2) = 0x50
		delay_ms(500);
		//Clear LCD
    CmdLCD(0x80);
		StrLCD("   ");
		delay_ms(500);		
	}
}


/* Delay for microseconds */
void delay_us(unsigned int dlyUS)
{
	dlyUS *= 12;		// Scale the input value.
	                // Each loop iteration consumes ~5 CPU cycles.
	                // 5 cycles   12 iterations = 60 cycles = 1  s (for 60 MHz CPU).

	while(dlyUS--);  // Decrement then dlyUS value until it reaches 0.
}

/* Delay for milliseconds */
void delay_ms(unsigned int dlyMS)
{
	dlyMS *= 12000;	// Each ms = 1,000  s, so 12   1,000 = 12,000 iterations per ms.
	                // Each iteration ~5 cycles ? 5   12,000 = 60,000 cycles = 1 ms.

	while(dlyMS--); // Decrement the dlyMS value until it reaches 0.
}

//This function places one byte on LCD D0-D7 and generates an Enable pulse.
void WriteLCD(unsigned char byte)
{
    //RW = 0 --> Select LCD WRITE operation.
    IOCLR0 = 1 << LCD_RW;

		// Place the byte on P0.8 - P0.15.
    IOPIN0 = (IOPIN0 & ~(0xFF << LCD_DATA)) | (byte << LCD_DATA);

    //EN = 1 --> Start LCD Enable pulse.
    IOSET0 = 1 << LCD_EN;
    //Small delay to satisfy LCD Enable pulse width.
    delay_us(1);

		//EN = 0 --> High-to-Low transition latches the byte into the LCD.
    IOCLR0 = 1 << LCD_EN;

		//Wait for LCD internal operation to complete.
    delay_ms(2);
}

//Sends a COMMAND to the LCD.
void CmdLCD(unsigned char cmd)
{
    //RS = 0 --> Select LCD Instruction/Command Register.
    IOCLR0 = 1 << LCD_RS;

		//Send command byte to LCD.
    WriteLCD(cmd);
}

//Initializes GPIO pins and configures the LCD for 8-bit operation.
void InitLCD(void)
{
		//Configure LCD data lines and control signals as OUTPUT pins.
    IODIR0 |= (0xFF << LCD_DATA)
            | (1 << LCD_RS)
            | (1 << LCD_RW)
            | (1 << LCD_EN);


    //LCD requires a delay after power is applied
    //before initialization commands are sent.
    delay_ms(15);

    //Standard HD44780 8-bit initialization sequence.
		// Send Function Set command 0x30.
    CmdLCD(0x30);
    delay_ms(4);

    // Wait at least approximately 100 us.
    delay_us(100);

		//Send Function Set again.
    CmdLCD(0x30);
    delay_us(100);

		//Send Function Set for the third time.
    CmdLCD(0x30);

		//8-bit interface, 2-line display, 5x8 character font
    CmdLCD(0x38);

		//display on cursor off
    CmdLCD(0x0C);

		//Clear Display
    CmdLCD(0x01);

		//Cursor moves to the right after every character is written
    CmdLCD(0x06);
}


/***************************************************************************
 *                           CharLCD()
 *
 * Displays one character on the LCD.
 ***************************************************************************/

void CharLCD(unsigned char asciiVal)
{
    //RS = 1 -->Select LCD Data Register.
    IOSET0 = 1 << LCD_RS;
		//Write ASCII value into LCD DDRAM.
    WriteLCD(asciiVal);
}

//Displays a string on LCD.
void StrLCD(char *s)
{
    while(*s)          // Check for end of string
    {
        CharLCD(*s++); // Display character and move to next
				//delay_ms(500);
		}
}

//Displays an integer number (+/-) on LCD.
void IntLCD(int n)
{
    signed int i = 0;
    unsigned char a[10];   // Array to store digits

    // Check for negative number
    if(n < 0)
    {
        CharLCD('-');      // Display minus sign
        n = -n;            // Convert to positive number
    }

    // If number is zero
    if(n == 0)
    {
        CharLCD('0');
    }
    else
    {
        // Extract digits and store in reverse order
        while(n > 0)
        {
            a[i++] = (n % 10) + 48;  // Convert digit to ASCII
            n /= 10;                 // Remove last digit
        }

        // Display digits in correct order
        for(--i; i >= 0; i--)
        {
            CharLCD(a[i]);
        }
    }
}

//Displays a floating-point number on LCD.
void FloatLCD(float fn, unsigned char nDP)
{
    unsigned int n, i;

    // Check for negative number
    if(fn < 0.0)
    {
        CharLCD('-');       // Display minus sign
        fn = -fn;           // Convert to positive number
    }

    // Get integer part
    n = fn;

    // Display integer part
    IntLCD(n);

    // Display decimal point
    CharLCD('.');

    // Extract and display digits after decimal point
    for(i = 0; i < nDP; i++)
    {
        fn = (fn - n) * 10; // Move next decimal digit forward
        n = fn;             // Get the decimal digit
        CharLCD(n + 48);    // Convert digit to ASCII and display
    }
}

/*
 * BuildCGRAM()
 * Stores custom character patterns in LCD CGRAM.
 *
 * Each custom character requires 8 bytes.
 *
 *  8 bytes --> 1 character
 * 16 bytes --> 2 characters
 * 24 bytes --> 3 characters
 *
 * p      = Address of character pattern array
 * nBytes = Number of bytes to store
 */

void BuildCGRAM(unsigned char *p, unsigned char nBytes)
{
    unsigned int i;

    // Select starting address of CGRAM
    CmdLCD(0x40);

    // Select LCD write operation
    IOCLR0 = 1 << LCD_RW;

    // Select LCD data register
    IOSET0 = 1 << LCD_RS;

    // Store character pattern bytes into CGRAM
    for(i = 0; i < nBytes; i++)
    {
        WriteLCD(p[i]);
    }

    // Return to DDRAM for normal character display
    CmdLCD(0x80);
}
