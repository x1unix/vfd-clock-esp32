// Arduino pin connections. Change the pin numbers below to match your device's I/O.
// This example uses an ESP8266-12.
// This example supports the store's 6-, 8-, 12-, and 16-digit 5x7 displays.

uint8_t din   = 11; // DA/SDI: SPI data input.
uint8_t clk   = 13; // CK/CLK: SPI clock.
uint8_t cs    = 10; // CS: SPI chip select.
uint8_t Reset = 1; // RS: active-low VFD reset. Keep high during normal operation. Modules without RESET use a built-in RC reset circuit.
uint8_t en    = 0; // EN: active-high VFD power enable. Wait at least 100 ms after setting high before sending initialization commands. If unused, bridge it to VCC; modules without EN connect EN to VCC internally.

unsigned char  ziku_data[][5]  ={  // Generate bitmap data from the lower-left, bottom to top, then left to right.
 0x04,0x02,0x04,0x08,0x30, // 0: katakana HE
 0x41,0x42,0x20,0x10,0x08, // 1: katakana N
 0x41,0x22,0x10,0x08,0x07, // 2: katakana SO
 0x08,0x44,0x26,0x15,0x0c, // 3: katakana KU
 0x14,0x14,0x7f,0x0a,0x0a, // 4: katakana KI
 0x00,0x00,0x36,0x36,0x00, // 5: colon
 0x41,0x22,0x10,0x08,0x07, // 7
 0x08,0x44,0x26,0x15,0x0c, // 8
 0x14,0x14,0x7f,0x0a,0x0a, // 9
 };
 
void spi_write_data(unsigned char w_data)
{
  unsigned char i;
  for (i = 0; i < 8; i++)
  {
    digitalWrite(clk, LOW);
    // Add delays for faster Arduino-compatible devices such as the ESP32. The manual specifies a 0.5 MHz VFD SPI clock.
    if ( (w_data & 0x01) == 0x01)
    {
      digitalWrite(din, HIGH);
    }
    else
    {
      digitalWrite(din, LOW);
    }
    w_data >>= 1;
    
    digitalWrite(clk, HIGH);
  }
}

void VFD_cmd(unsigned char command)
{
  digitalWrite(cs, LOW);
  spi_write_data(command);
  digitalWrite(cs, HIGH);
  delayMicroseconds(5);
}

void VFD_show(void)
{
  digitalWrite(cs, LOW);// Start transmission.
  spi_write_data(0xe8);     // Display-on command.
  digitalWrite(cs, HIGH); // Stop transmission.
}

void VFD_init()
{
  //SET HOW MANY digtal numbers
  // Set the number of display digits.
  digitalWrite(cs, LOW);
  spi_write_data(0xe0);
  delayMicroseconds(5);
  spi_write_data(0x07);//6 digtal 0x05 // 8 digtal 0x07//16 digtal 0x0f
  digitalWrite(cs, HIGH);
  delayMicroseconds(5);

  //set bright
  // Set the brightness.
  digitalWrite(cs, LOW);
  spi_write_data(0xe4);
  delayMicroseconds(5);
  spi_write_data(0xff);//0xff max//0x01 min 
  digitalWrite(cs, HIGH);
  delayMicroseconds(5);
}

/******************************
  Prints one character at the specified position (user-defined or from CG-ROM).
  x: position; chr: character code to display.
*******************************/
void VFD_WriteOneChar(unsigned char x, unsigned char chr)
{
  digitalWrite(cs, LOW);  // Start transmission.
  spi_write_data(0x20 + x); // Address register start position.
  spi_write_data(chr + 0x30);// Display data.
  digitalWrite(cs, HIGH); // Stop transmission.
  VFD_show();
}
/******************************
  Prints a string at the specified position.
  (English letters, punctuation, and digits only.)
  x: position; str: string to display.
*******************************/
void VFD_WriteStr(unsigned char x, char *str)
{
  digitalWrite(cs, LOW);  // Start transmission.
  spi_write_data(0x20 + x); // Address register start position.
  while (*str)
  {
    spi_write_data(*str); // Convert ASCII using the corresponding character table.
    str++;
  }
  digitalWrite(cs, HIGH); // Stop transmission.
  VFD_show();
}
/******************************
  Prints a custom character at the specified position.
  
  x: display position; y: CG-RAM slot; *s: character bitmap to display.
*******************************/
void VFD_WriteUserFont(unsigned char x, unsigned char y,unsigned char *s)
{
  unsigned char i=0;
  unsigned char ii=0;
  digitalWrite(cs, LOW); // Start transmission.
    spi_write_data(0x40+y);// Address register start position.
    for(i=0;i<7;i++)
    spi_write_data(s[i]);
  digitalWrite(cs, HIGH); // Stop transmission.

  digitalWrite(cs, LOW);
  spi_write_data(0x20+x);
  spi_write_data(0x00+y);   
  digitalWrite(cs, HIGH);

  VFD_show();
}

/******************************
  Illuminates a symbol at the specified position.
  On 12-digit modules with symbols, use the function below to control symbol display.
  ad_dat: position; on_off_flag: symbol selection.
*******************************/
void VFD_Write_ADRAM(unsigned char ad_dat , unsigned char on_off_flag)
{
  unsigned char ad_dat_temp;
  digitalWrite(cs, LOW);  // Start transmission.
  spi_write_data(0x60 + ad_dat);  //ADRAM
  if(on_off_flag==1)//logo
  {spi_write_data(0x02);}
  else if(on_off_flag==2)//just :
  {spi_write_data(0x01);}
  else if(on_off_flag==3)//logo + :
  {spi_write_data(0x03);}
  else if(on_off_flag==0)//nothing
  {spi_write_data(0x00);}
  digitalWrite(cs, HIGH); // Stop transmission.
  VFD_show();
}
void setup() {
  
  pinMode(en, OUTPUT);
  pinMode(clk, OUTPUT);
  pinMode(din, OUTPUT);
  pinMode(cs, OUTPUT);
  pinMode(Reset, OUTPUT);
  digitalWrite(en, HIGH);
  delayMicroseconds(100);
  digitalWrite(Reset, LOW);
  delayMicroseconds(5);
  digitalWrite(Reset, HIGH);
  VFD_init();
  
}

void loop() {
  // put your main code here, to run repeatedly:
  
  VFD_cmd(0xE9);// All-segments-on display test.
  delay(1000);
  
  VFD_WriteOneChar(0, 1);
  VFD_WriteOneChar(1, 2);
  VFD_WriteOneChar(2, 3);
  VFD_WriteOneChar(3, 4);
  VFD_WriteOneChar(4, 5);
  VFD_WriteOneChar(5, 6);
  VFD_WriteOneChar(6, 7);
  delay(1000);
  
  VFD_WriteStr(0, "ABCDEFGH");
  delay(1000);

  VFD_WriteUserFont(0,0,ziku_data[0]);// Custom bitmap 0 in character position 0.
  VFD_WriteUserFont(1,1,ziku_data[1]);
  VFD_WriteUserFont(2,2,ziku_data[2]);
  VFD_WriteUserFont(3,3,ziku_data[3]);
  VFD_WriteUserFont(4,4,ziku_data[4]);
  VFD_WriteUserFont(5,5,ziku_data[5]);
  delay(1000);
}
