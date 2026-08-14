

#include<STC15.h>
#include<intrins.h> 
#define uint  unsigned int
#define uchar unsigned char
#define uchar unsigned char
#define unt unsigned int



sbit cs=P2^2; 
sbit clk=P2^3; 
sbit din=P2^4; 
sbit reset =P2^1;// Note: if the module has no RESET pin, its built-in RC reset circuit is used and this I/O is unnecessary.






unsigned char  ziku_data[][5]  ={	
 0x7f,0x7f,0x41,0x7f,0x7f, // 0
 0x00,0x06,0x7f,0x7f,0x00, // 1
 0x79,0x79,0x49,0x4f,0x4f, //	2
 0x49,0x49,0x49,0x7f,0x7f, //	3
 0x0f,0x0f,0x08,0x7f,0x7f, //	4
 0x4f,0x4f,0x49,0x79,0x79, //	5
 0x7f,0x7f,0x49,0x79,0x78, // 6
 0x01,0x01,0x71,0x7f,0x0f, // 7
 0x7f,0x7f,0x49,0x7f,0x7f, //	8
 0x0f,0x4f,0x49,0x7f,0x7f, //	9
 0x00,0x00,0x36,0x36,0x00, // : 10

  };



                                                                                              
uchar liang;	   // Brightness adjustment.


int  temp8;

	
/////////////////////////////////////////////////////////////////////////
void delay();  

void write_6302(unsigned char w_data); 

void VFD_cmd(unsigned char command); 

void VFD_addr(unsigned char addr); 

void S1201_show(void);

void S1201_WriteOneChar(unsigned char x, unsigned char chr);

void S1201_WriteStr(unsigned char x, char *str);

void S1201_WriteUserFont(unsigned char x,unsigned char y, unsigned char *str);

void delay2(); 

void delay3(); 

void VFD_init();

/////////////////////////////////////////////////////////////////////////

void delayx(uint z)	   // Delay subroutine, approximately 1 ms.
{
   uint x,y;
   for(x=z;x>0;x--)
   for(y=1000;y>0;y--);
}

void delay() //2US

{  
unsigned char i;

	i = 3;
	while (--i);

} 

void delay3(uint z)
{ 
 
   uint x,y;
   for(x=z;x>0;x--)
   for(y=1000;y>0;y--);
}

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
     clk=1;    
   
	}
 }
 
 
  
void VFD_cmd(unsigned char command) 
{ 
  cs=0;    
  write_6302(command);    
	cs=1;    
	delay();
} 

void VFD_init()
 { 
   cs=0;
	 write_6302(0xe0);  
	 write_6302(0x0f);// Display digit count: use 0x0F for 16 digits.
	 cs=1;
	 delay();

	 cs=0;
	 write_6302(0xe4); 
	 write_6302(0xff);// Brightness: 0-255.
	 cs=1;
	 delay();
//	VFD_cmd(0xe9);
	} 


/******************************
* Updates the current display contents.
*******************************/
void S1201_show(void)
{
  cs=0; // Start transmission.
  write_6302(0xe8);// Address register start position.
  cs=1; // Stop transmission.
}

/******************************
* Sets the brightness.
*******************************/
void liangset()
{

  cs=0;
  write_6302(0xe4);  
  write_6302(liang);// Brightness value.
  cs=1;
  delay();
		
}

/******************************
* Prints one character at the specified position (user-defined or from CG-ROM).
* x: 0-11; chr: character code to display.
*******************************/
void S1201_WriteOneChar(unsigned char x, unsigned char chr)
{
  cs=0; // Start transmission.
  write_6302(0x20+x);// Address register start position.
  write_6302(chr+0x30); 
  cs=1; // Stop transmission.
	//S1201_show();	
}



/******************************
* Prints a string at the specified position.
* (English letters, punctuation, and digits only.)
* x: 0-11; str: string to display.
*******************************/
void S1201_WriteStr(unsigned char x, char *str)
{
  cs=0; // Start transmission.
  write_6302(0x20+x);// Address register start position.
	
  while (*str) 
  {
    write_6302(*str); // Convert ASCII using the corresponding character table.
    str++;
  } 
  cs=1; // Stop transmission.
	
	//S1201_show();	
}

/******************************
* Custom characters (up to eight are supported).
* Generate bitmap data from top to bottom, low bit to high bit, then left to right.
* x: 0-7; str: character bitmap (an array of five 8-bit values).
*******************************/
void S1201_WriteUserFont(unsigned char x, unsigned char y,unsigned char *s)
{
	unsigned char i=0;
		unsigned char ii=0;
  cs=0; // Start transmission.
  write_6302(0x40+y);// Address register start position.
	
    for(i=0;i<5;i++)
     write_6302(s[i]);
  cs=1; // Stop transmission.

  cs=0;
  write_6302(0x20+x);
  write_6302(0x00+y);   
  cs=1;

	//S1201_show();
}


void main() 
{      
   
  P1M0=0x00; 
	P1M1=0x00;    
	P2M0=0x00; 
	P2M1=0x00;
	P3M0=0x00;
  P3M1=0x00;


  reset=0;
		delay3(50);// Ensure the reset pulse meets the display's timing requirements.
  reset=1;
	
	VFD_init();
  VFD_cmd(0xE9);// all test
  delayx(1000);
	
  VFD_init();
   
   while(1)
 {
	   S1201_WriteOneChar(0,0);// Character 0 in the first position.
		 S1201_WriteStr(1,"L");// Character L in the second position.
		 S1201_WriteUserFont(2,2,ziku_data[2]);// Custom bitmap character in the third position.
	 S1201_WriteUserFont(3,3,ziku_data[3]);
	 S1201_WriteUserFont(4,4,ziku_data[4]);
	 S1201_WriteUserFont(5,5,ziku_data[5]);
	 S1201_WriteUserFont(6,6,ziku_data[6]);
	 S1201_WriteUserFont(7,7,ziku_data[7]);
   S1201_show();
	 
  }	  //while
}	 //main


