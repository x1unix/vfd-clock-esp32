
#include "reg52.h"			 // Defines special-function registers for the MCU.
	

typedef unsigned int u16;	  // Data type declaration.
typedef unsigned char u8 ;

sbit reset =P1^1;		// Reset.
sbit cs   = P1^2; 		// Chip select.
sbit clk  = P1^3; 		// Serial clock.
sbit din  = P1^4; 		// Serial data.
sbit EN   = P1^X; 			// Power enable. Pull high before initialization, or bridge module solder jumper J1.

void delay() //2US

{  
    unsigned char i;
i = 3;
while (--i);

}

void delay1(uint z)	   // Delay subroutine, approximately 1 ms.
{
   uint x,y;
   for(x=z;x>0;x--)
   for(y=1000;y>0;y--);
}
/******************************
* Transmits an 8-bit data byte or command.
*******************************/
void write_6302(unsigned char w_data)
 { 
    unsigned char i;      
    for(i=0;i<8;i++)   
  {  
        clk=0;    
        if( (w_data&0x01) == 0x01)       
  { 
           din=1;      
      }        
else       
 { 
            din=0;    
  } 
     w_data>>=1;      
     delay();      
     clk=1;    
     delay(); 
}
 }
/******************************
* Initialization.
*******************************/
void VFD_init()
 { 
  cs=0;
  write_6302(0xe0); 
  delay();  
  write_6302(0x07);//DIM 0~7 
  cs=1;
  delay();

  cs=0;
  write_6302(0xe4); 
  delay();  
  write_6302(0xff);//bright	    write_6302(0xff)
  cs=1;
  delay();
  }

/******************************
* Updates the current display contents.
*******************************/
void S1201_show(void)
{
  cs=0; // Start transmission.
  delay();    // 300 ns delay.
  write_6302(0xe8);// Address register start position.
  cs=1; // Stop transmission.
}
/******************************
* Prints one character at the specified position (user-defined or from CG-ROM).
* x: 0-11; chr: character code to display.
*******************************/
void S1201_WriteOneChar(unsigned char x, unsigned char chr)
{
  cs=0; // Start transmission.
  delay();     // 300 ns delay.
  write_6302(0x20+x);// Address register start position.
  delay(); 
  write_6302(chr+0x30); 
  cs=1; // Stop transmission.	
 // S1201_show();	
}
/******************************
* Prints a string at the specified position.
* (English letters, punctuation, and digits only.)
* x: 0-11; str: string to display.
*******************************/
void S1201_WriteStr(unsigned char x, char *str)
{
  cs=0; // Start transmission.
  delay();    // 300 ns delay.
  write_6302(0x20+x);// Address register start position.	
  while (*str) 
  {
    write_6302(*str); // Convert ASCII using the corresponding character table.
    str++;
  }  
  cs=1; // Stop transmission.	
  //S1201_show();	
}




/*******************************************************************************
* Function name : main
* Purpose       : Main function
* Input         : None
* Output        : None
*******************************************************************************/
void main()
{	
  reset=0;	
	delay1(300);
	reset=1;	
	VFD_init();

	while(1)
	{
	
	// Brightness.	
  cs=0;
  write_6302(0xe4); 
  delay();  
  write_6302(0xff);//bright 0-255
  cs=1;
  delay();
	// Brightness.

		S1201_WriteOneChar(0,0);
		S1201_WriteOneChar(1,1);
		S1201_WriteOneChar(2,2);
		S1201_WriteOneChar(3,3);
		S1201_WriteOneChar(4,4);
		S1201_WriteOneChar(5,5);
		S1201_WriteOneChar(6,6);
		S1201_WriteOneChar(7,7);
		 S1201_show();	
   
		 delay1(1000);
		 S1201_WriteStr(0,"ABCDEFGH")	;
		 S1201_show();
		 delay1(1000);
	 
 }

}










