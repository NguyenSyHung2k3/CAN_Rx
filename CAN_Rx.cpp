// see blink.oil head of file for information about the compilation process.

#include "tpl_os.h"
#include "Arduino.h"
#include <Wire.h>
#include <SPI.h>

#include "./libs/mcp2515/mcp_can_dfs.h"
#include "./libs/mcp2515/mcp_canbus.h"
#include "./libs/LiquidCrystal_I2C/LiquidCrystal_I2C.h"

MCP_CAN CAN0(10); 
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BTN_LEFT  3
#define BTN_RIGHT 4

volatile bool can_ready = false;
bool leftMotorState  = false; // false = STOP, true = RUN
bool rightMotorState = false;
int lastLeftStatus = -1;  
int lastRightStatus = -1;
int cycleCount = 0;

void setup()
{	
	Serial.begin(115200);
	pinMode(BTN_LEFT, INPUT_PULLUP);
	pinMode(BTN_RIGHT, INPUT_PULLUP);
	StartOS(OSDEFAULTAPPMODE);
    
}

//The TASK is activated by the alarm "periodicAl":
//* The alarm "periodicAl" is configured in the .oil file to activate task 
//"periodicTask" each 1000 pulses of counter SystemCounter.
//* The SystemCounter is the same as the systick used in Arduino, a tick each 1024us on a 16MHz arduino.
//* This task is periodic, with a period of 1024ms.
TASK(CAN_InitTask)
{   
    // SPI.begin() is already called inside CAN0.begin(), so we don't need to call it here
    if (CAN0.begin(CAN_125KBPS) == CAN_OK)
    {
        can_ready = true;
        Serial.println("CAN init OK");
        Serial.print("can_ready set to: ");
        Serial.println(can_ready ? "true" : "false");
    }
    else
    {
        can_ready = false;
        Serial.println("CAN init FAIL");
    }

    TerminateTask();
}

TASK(LCD_InitTask)
{
    Wire.begin();
    lcd.init();
    lcd.backlight();

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("CAN TX NODE");
    lcd.setCursor(0, 1);
    lcd.print("READY");

    Serial.println("LCD initialized");
    TerminateTask();
}

TASK(CAN_RxTask)
{
    if (!can_ready)
    {
        TerminateTask();
        return;
    }

    /* =======================
     * PERIODIC CAN TX
     * ======================= */

    byte txData[2];
    unsigned long txCanId = 0x100;

    int step = cycleCount % 4;

    if (step == 0) {        // 0: Left RUN
        txData[0] = 0x00; txData[1] = 0x01;
    } else if (step == 1) { // 1: Right RUN
        txData[0] = 0x01; txData[1] = 0x01;
    } else if (step == 2) { // 2: Left STOP
        txData[0] = 0x00; txData[1] = 0x00;
    } else {                // 3: Right STOP
        txData[0] = 0x01; txData[1] = 0x00;
    }
    CAN0.sendMsgBuf(txCanId, 0, 2, txData);
    Serial.print("    Raw Data: [0x");
    Serial.print(txData[0], HEX);
    Serial.print(", 0x");
    Serial.print(txData[1], HEX);
    Serial.println("]");
    cycleCount++;

    Serial.println("Periodic CAN motor command sent");

    /* =======================
     * CAN RX
     * ======================= */
    byte rxLen;
    byte rxData[2];

    if (CAN0.checkReceive() == CAN_MSGAVAIL)
    {
        CAN0.readMsgBuf(&rxLen, rxData);
        unsigned long rxCanId = CAN0.getCanId();

        if (rxCanId == 0x200 && rxLen >= 2)
        {
            if (rxData[0] == 0x00) // Left Motor
                lastLeftStatus = rxData[1];
            else if (rxData[0] == 0x01) // Right Motor
                lastRightStatus = rxData[1];

            lcd.setCursor(0, 0);
            lcd.print("L-MOT: ");
            if (lastLeftStatus == 0x01) lcd.print("RUN  ");
            else if (lastLeftStatus == 0x00) lcd.print("STOP ");
            else lcd.print("WAIT..."); 

            lcd.setCursor(0, 1);
            lcd.print("R-MOT: ");
            if (lastRightStatus == 0x01) lcd.print("RUN  ");
            else if (lastRightStatus == 0x00) lcd.print("STOP ");
            else lcd.print("WAIT...");

        }
    }

    TerminateTask();
}

