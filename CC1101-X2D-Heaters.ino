#include "cc1101.h"

#include "X2D_Heater_Messages.h"

#include <string.h>

CC1101 cc1101;

// Handle Serial commands
#define MAX_COMMAND_LENGTH 32
char inputString[MAX_COMMAND_LENGTH] = "";
byte inputStringLength = 0;
boolean stringComplete = false;

#define LEDOUTPUT 7

byte counter;

// Heater RF commands table
typedef struct {
  const char *command;
  byte *message;
  byte length;
} HeaterCommand;

HeaterCommand heaterCommands[] = {
  // Area 1
  { "Sun1", SunArea1, sizeof(SunArea1) },
  { "Moon1", MoonArea1, sizeof(MoonArea1) },
  { "Asso1", AssoArea1, sizeof(AssoArea1) },
  { "Off1", OffArea1, sizeof(OffArea1) },
  { "On1", OnArea1, sizeof(OnArea1) },
  { "Hg1", HgArea1, sizeof(HgArea1) },

  // Area 2
  { "Sun2", SunArea2, sizeof(SunArea2) },
  { "Moon2", MoonArea2, sizeof(MoonArea2) },
  { "Asso2", AssoArea2, sizeof(AssoArea2) },
  { "Off2", OffArea2, sizeof(OffArea2) },
  { "On2", OnArea2, sizeof(OnArea2) },
  { "Hg2", HgArea2, sizeof(HgArea2) },

  // Area 3
  { "Sun3", SunArea3, sizeof(SunArea3) },
  { "Moon3", MoonArea3, sizeof(MoonArea3) },
  { "Asso3", AssoArea3, sizeof(AssoArea3) },
  { "Off3", OffArea3, sizeof(OffArea3) },
  { "On3", OnArea3, sizeof(OnArea3) },
  { "Hg3", HgArea3, sizeof(HgArea3) },
};

#define COMMAND_COUNT (sizeof(heaterCommands) / sizeof(heaterCommands[0]))

void blinker();
void setupPaTable();
void send_data(byte *array, byte nb);
boolean handleCommand(const char *command);
void mySerialEvent();

void blinker(){
  digitalWrite(LEDOUTPUT, HIGH);
  delay(100);
  digitalWrite(LEDOUTPUT, LOW);
  delay(100);
}

void setup()
{
  Serial.begin(9600);
  Serial.println("Starting CC1101...");


  pinMode(LEDOUTPUT, OUTPUT);
  digitalWrite(LEDOUTPUT, LOW);

  // blink once to signal the setup
  blinker();

  // reset the counter
  counter = 0;
  Serial.println("Initialize and set registers.");


  cc1101.init();

  Serial.println("Setting PA_TABLE.");
  setupPaTable();

  // cc1101.setSyncWord(syncWord, false);
  cc1101.setCarrierFreq(CFREQ_868);
  cc1101.disableAddressCheck();
  //cc1101.setTxPowerAmp(PA_LowPower);

  delay(750);

  Serial.print("CC1101_PARTNUM ");
  Serial.println(cc1101.readReg(CC1101_PARTNUM, CC1101_STATUS_REGISTER));
  Serial.print("CC1101_VERSION ");
  Serial.println(cc1101.readReg(CC1101_VERSION, CC1101_STATUS_REGISTER));
  Serial.print("CC1101_MARCSTATE ");
  Serial.println(cc1101.readReg(CC1101_MARCSTATE, CC1101_STATUS_REGISTER) & 0x1f);

  Serial.println("device initialized");
}

void send_data(byte *array, byte nb) {
  CCPACKET data;
  byte blinkCount = counter++;

  data.length = nb;
  for (byte i = 0; i < data.length; i++) {
    data.data[i] = array[i];
  }

  if(cc1101.sendData(data)){
    Serial.print(blinkCount,HEX);
    Serial.println(" sent ok :)");
    //blinker();
  }else{
    Serial.println("sent failed :(");
  }

}

boolean handleCommand(const char *command) {
  for (byte i = 0; i < COMMAND_COUNT; i++) {
    if (strcmp(command, heaterCommands[i].command) == 0) {
      send_data(heaterCommands[i].message, heaterCommands[i].length);
      return true;
    }
  }
  return false;
}

void loop()
{
  // print the string when a newline arrives:
  if (stringComplete) {
      if (!handleCommand(inputString)) {
        Serial.print("Unknown command: ");
      }
      Serial.println(inputString);

      // clear the string:
      inputString[0] = '\0';
      inputStringLength = 0;
      stringComplete = false;
  }
  mySerialEvent();

}

/*
  SerialEvent doesn't work with rfBee, so we create our function we will call manually
 */
void mySerialEvent() {
  while (Serial.available()) {
    // get the new byte:
    char inChar = (char)Serial.read();
    // add it to the inputString:

    // if the incoming character is a newline, set a flag
    // so the main loop can do something about it:
    if (inChar == '\n') {
      stringComplete = true;
    } else if (inChar != '\r') {
      // only accept characters if the buffer is not full
      if (inputStringLength < (byte)(MAX_COMMAND_LENGTH - 1)) {
        inputString[inputStringLength] = inChar;
        inputStringLength++;
        inputString[inputStringLength] = '\0';
      }
    }
  }
}

void setupPaTable()
{
  byte PA_TABLE[]= {0x00,0xC0,0x00,0x00,0x00,0x00,0x00,0x00};
  cc1101.writeBurstReg(CC1101_PATABLE,PA_TABLE,8);
}
