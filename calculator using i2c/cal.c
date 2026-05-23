#include <reg51.h>

// I2C pins
sbit SDA = P3^0;
sbit SCL = P3^1;

#define KEYPAD P1
#define LCD_ADDR 0x4E   // PCF8574A

// ---------------- DELAY ----------------
void delay(unsigned int t)
{
    unsigned int i,j;
    for(i=0;i<t;i++)
        for(j=0;j<127;j++);
}

// ---------------- I2C ----------------
void I2C_Start()
{
    SDA = 1; SCL = 1;
    SDA = 0; SCL = 0;
}

void I2C_Stop()
{
    SDA = 0; SCL = 1;
    SDA = 1;
}

void I2C_Write(unsigned char dat)
{
    int i;
    for(i=0;i<8;i++)
    {
        SDA = (dat & 0x80);
        SCL = 1;
        SCL = 0;
        dat <<= 1;
    }

    SDA = 1; // ACK
    SCL = 1;
    SCL = 0;
}

// ---------------- LCD ----------------
void lcd_send(unsigned char dat)
{
    I2C_Start();
    I2C_Write(LCD_ADDR);
    I2C_Write(dat | 0x08); // backlight ON
    I2C_Stop();
}

void lcd_pulse(unsigned char dat)
{
    lcd_send(dat | 0x04);
    delay(1);
    lcd_send(dat & ~0x04);
}

void lcd_write4(unsigned char nibble)
{
    lcd_send(nibble);
    lcd_pulse(nibble);
}

void lcd_cmd(unsigned char cmd)
{
    lcd_write4(cmd & 0xF0);
    lcd_write4((cmd << 4) & 0xF0);
    delay(2);
}

void lcd_data(unsigned char dat)
{
    lcd_write4((dat & 0xF0) | 0x01);
    lcd_write4(((dat << 4) & 0xF0) | 0x01);
    delay(2);
}

void lcd_string(char *s)
{
    while(*s)
        lcd_data(*s++);
}

// ----------- LCD INIT (FIXED) ----------
void lcd_init()
{
    delay(100);   // Power-on delay

    lcd_write4(0x30);
    delay(5);
    lcd_write4(0x30);
    delay(5);
    lcd_write4(0x30);
    delay(5);
    lcd_write4(0x20);   // 4-bit mode

    lcd_cmd(0x28); // 2 line
    lcd_cmd(0x0C); // display ON
    lcd_cmd(0x06); // entry mode
    lcd_cmd(0x01); // clear

    delay(5);
}

// ---------------- KEYPAD ----------------
char keypad_map[4][4] = {
    {'+','-','*','/'},
    {'3','6','9','='},
    {'2','5','8','0'},
    {'1','4','7','c'}
};

char get_key()
{
    int row, col;

    while(1)
    {
        KEYPAD = 0xF0;

        for(col=0; col<4; col++)
        {
            KEYPAD = ~(1<<col);

            if((KEYPAD & 0xF0) != 0xF0)
            {
                delay(20);

                if((KEYPAD & 0xF0) != 0xF0)
                {
                    switch(KEYPAD & 0xF0)
                    {
                        case 0x70: row=0; break;
                        case 0xB0: row=1; break;
                        case 0xD0: row=2; break;
                        case 0xE0: row=3; break;
                    }

                    while((KEYPAD & 0xF0) != 0xF0);
                    delay(20);

                    return keypad_map[row][col];
                }
            }
        }
    }
}

// ---------------- DISPLAY ----------------
void display_number(int num)
{
    char buf[6];
    int i=0;

    if(num==0)
    {
        lcd_data('0');
        return;
    }

    while(num>0)
    {
        buf[i++] = (num%10)+'0';
        num/=10;
    }

    while(i--)
        lcd_data(buf[i]);
}

void display_float(float num)
{
    int int_part;
    int frac_part;

    if(num < 0)
    {
        lcd_data('-');
        num = -num;
    }

    int_part = (int)num;
    frac_part = (int)((num - int_part)*100);

    display_number(int_part);
    lcd_data('.');

    if(frac_part < 10)
        lcd_data('0');

    display_number(frac_part);
}

// ---------------- MAIN ----------------
void main()
{
    char key, op=0;
    float num1=0, num2=0, result=0;
    bit second=0;

    SDA = 1;
    SCL = 1;

    delay(200);   // IMPORTANT
    lcd_init();

    // -------- WELCOME --------
    lcd_cmd(0x80);
    lcd_string("WELCOME");
    delay(2000);

    lcd_cmd(0x01);

    lcd_cmd(0x80);
    lcd_string("PROJECT:SIMPLE");
    lcd_cmd(0xC0);
    lcd_string(" CALCULATOR ");
    delay(2000);
	lcd_cmd(0x80);
    lcd_string("  USING 8051   ");
    lcd_cmd(0xC0);
    lcd_string(" MICROCONTROLLER ");
    delay(2000);


    lcd_cmd(0x01);
    lcd_cmd(0x80);

    // -------- MAIN LOOP --------
    while(1)
    {
        key = get_key();

        if(key=='c')
        {
            num1=num2=result=0;
            op=0;
            second=0;
            lcd_cmd(0x01);
            lcd_cmd(0x80);
        }

        else if(key>='0' && key<='9')
        {
            lcd_data(key);

            if(!second)
                num1 = num1*10 + (key-'0');
            else
                num2 = num2*10 + (key-'0');
        }

        else if(key=='+' || key=='-' || key=='*' || key=='/')
        {
            op = key;
            second = 1;
            lcd_data(key);
        }

        else if(key=='=')
        {
            lcd_cmd(0xC0);

            switch(op)
            {
                case '+': result = num1 + num2; break;
                case '-': result = num1 - num2; break;
                case '*': result = num1 * num2; break;

                case '/':
                    if(num2 != 0)
                        result = num1 / num2;
                    else
                    {
                        lcd_string("ERROR");
                        continue;
                    }
                    break;
            }

            display_float(result);

            num1 = result;
            num2 = 0;
            second = 0;
        }
    }
}
