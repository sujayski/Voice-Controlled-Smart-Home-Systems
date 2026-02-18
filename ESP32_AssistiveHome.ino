#include "BluetoothSerial.h"
BluetoothSerial SerialBT;

// -------- PINS --------
#define FAN_RELAY     26
#define LIGHT_LED     4
#define BUZZER        12
#define EMERGENCY_LED 5

// -------- STATES --------
bool fanState = false;
bool lightState = false;
bool systemLocked = false;

unsigned long fanOnTime = 0;
unsigned long autoOffTime = 0;

String lastCommand = "";

// -------- BUZZER --------
void beep(int t) {
  digitalWrite(BUZZER, HIGH);
  delay(t);
  digitalWrite(BUZZER, LOW);
}

// -------- SETUP --------
void setup() {
  pinMode(FAN_RELAY, OUTPUT);
  pinMode(LIGHT_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(EMERGENCY_LED, OUTPUT);

  digitalWrite(FAN_RELAY, HIGH);
  digitalWrite(LIGHT_LED, LOW);
  digitalWrite(EMERGENCY_LED, LOW);

  SerialBT.begin("ESP32_AssistiveHome");
  SerialBT.println("System ready");
}

// -------- LOOP --------
void loop() {

  /* ---- AUTO OFF TIMER ---- */
  if (fanState && autoOffTime > 0 && millis() - fanOnTime >= autoOffTime) {
    fanState = false;
    autoOffTime = 0;
    digitalWrite(FAN_RELAY, HIGH);
    SerialBT.println("Fan turned off automatically");
    beep(300);
  }

  /* ---- BLUETOOTH ---- */
  if (SerialBT.available()) {
    String cmd = SerialBT.readStringUntil('\n');
    cmd.toLowerCase();

    if (cmd != "repeat") lastCommand = cmd;

    /* ---- LOCK MODE ---- */
    if (systemLocked && cmd != "unlock system" && cmd != "help") {
      SerialBT.println("System is locked");
      return;
    }

    /* ---- FAN WITH TIME ---- */
    if (cmd.indexOf("fan on for") >= 0) {
      int value = 0;

      if (cmd.indexOf("second") >= 0) {
        sscanf(cmd.c_str(), "fan on for %d", &value);
        autoOffTime = value * 1000UL;
      }
      else if (cmd.indexOf("minute") >= 0) {
        sscanf(cmd.c_str(), "fan on for %d", &value);
        autoOffTime = value * 60000UL;
      }

      if (value > 0) {
        fanState = true;
        fanOnTime = millis();
        digitalWrite(FAN_RELAY, LOW);
        SerialBT.println("Fan turned on with timer");
        beep(150);
      }
    }

    /* ---- FAN OFF ---- */
    else if (cmd == "turn off the fan") {
      fanState = false;
      autoOffTime = 0;
      digitalWrite(FAN_RELAY, HIGH);
      SerialBT.println("Fan turned off");
      beep(300);
    }

    /* ---- EXTEND / REDUCE TIME ---- */
    else if (cmd == "extend time" && fanState) {
      autoOffTime += 60000;
      SerialBT.println("Fan time extended");
    }
    else if (cmd == "reduce time" && fanState && autoOffTime > 60000) {
      autoOffTime -= 60000;
      SerialBT.println("Fan time reduced");
    }

    /* ---- LIGHT ---- */
    else if (cmd == "light on") {
      lightState = true;
      digitalWrite(LIGHT_LED, HIGH);
      SerialBT.println("Light turned on");
      beep(150);
    }
    else if (cmd == "light off") {
      lightState = false;
      digitalWrite(LIGHT_LED, LOW);
      SerialBT.println("Light turned off");
      beep(300);
    }

    /* ---- STATUS ---- */
    else if (cmd == "fan status") {
      SerialBT.println(fanState ? "Fan is ON" : "Fan is OFF");
    }
    else if (cmd == "light status") {
      SerialBT.println(lightState ? "Light is ON" : "Light is OFF");
    }

    /* ---- SCENES ---- */
    else if (cmd == "sleep mode") {
      fanState = true;
      fanOnTime = millis();
      autoOffTime = 600000;
      digitalWrite(FAN_RELAY, HIGH);
      digitalWrite(LIGHT_LED, LOW);
      SerialBT.println("Sleep mode activated");
    }
    else if (cmd == "wake up mode") {
      fanState = false;
      autoOffTime = 0;
      digitalWrite(FAN_RELAY, LOW);
      digitalWrite(LIGHT_LED, HIGH);
      SerialBT.println("Wake up mode activated");
    }

    /* ---- LOCK SYSTEM ---- */
    else if (cmd == "lock system") {
      systemLocked = true;
      SerialBT.println("System locked");
    }
    else if (cmd == "unlock system") {
      systemLocked = false;
      SerialBT.println("System unlocked");
    }

    /* ---- EMERGENCY ---- */
    else if (cmd == "help") {
      SerialBT.println("EMERGENCY! User needs help");
      digitalWrite(EMERGENCY_LED, HIGH);

      while (true) {
        digitalWrite(BUZZER, HIGH);
        delay(300);
        digitalWrite(BUZZER, LOW);
        delay(300);

        if (SerialBT.available()) {
          String stopCmd = SerialBT.readStringUntil('\n');
          stopCmd.toLowerCase();
          if (stopCmd == "reset") break;
        }
      }

      digitalWrite(EMERGENCY_LED, LOW);
      SerialBT.println("Emergency reset");
    }

    /* ---- REPEAT ---- */
    else if (cmd == "repeat" && lastCommand != "") {
      SerialBT.println("Repeating last command");
      cmd = lastCommand;
    }
  }
}
