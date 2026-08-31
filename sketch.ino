/*
  =========================================================
  Project  : IntelliBMS
  Title    : Intelligent Multi-Cell Battery Monitoring System
  Platform : ESP32
  Simulator: Wokwi

  TASKS
  =========================================================
  Task 2 : Battery Safety Protection
  Task 3 : Battery Status / HMI
  Task 4 : Fault-Tolerant Runtime
  Task 5 : Cloud Telemetry using Blynk

  BLYNK TELEMETRY
  =========================================================
  V0  -> Cell 1 Voltage
  V1  -> Cell 2 Voltage
  V2  -> Cell 3 Voltage
  V3  -> Cell 4 Voltage
  V4  -> Pack Voltage
  V5  -> Average Voltage
  V6  -> Imbalance
  V7  -> Battery Health
  V8  -> Fault Count
  V9  -> Safety State
  V10 -> Relay Status
  V11 -> Healthy LED
  V12 -> Warning LED
  V13 -> Fault LED
  =========================================================
*/


// =========================================================
// BLYNK CONFIGURATION
// =========================================================

#define BLYNK_TEMPLATE_ID "TMPL3zvDQMQNw"
#define BLYNK_TEMPLATE_NAME "Intelligent Multi Cell Battery Monitoring System"
#define BLYNK_AUTH_TOKEN "VGSJhxo18hrNnONJimklw-sVqjKVxYqO"


// =========================================================
// LIBRARIES
// =========================================================

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


// =========================================================
// WIFI CONFIGURATION FOR WOKWI
// =========================================================

char ssid[] = "Wokwi-GUEST";
char pass[] = "";


// =========================================================
// LCD
// =========================================================

LiquidCrystal_I2C lcd(0x27, 20, 2);


// =========================================================
// BATTERY CELL ADC PINS
// =========================================================

#define CELL1 34
#define CELL2 35
#define CELL3 32
#define CELL4 33

const int cellPins[4] = {
  CELL1,
  CELL2,
  CELL3,
  CELL4
};


// =========================================================
// OUTPUT PINS
// =========================================================

#define RELAY_PIN 25
#define BUZZER_PIN 26

#define GREEN_LED 14
#define YELLOW_LED 27
#define RED_LED 13


// =========================================================
// BATTERY LIMITS
// =========================================================

#define MIN_CELL_VOLTAGE 1.50
#define MAX_CELL_VOLTAGE 3.10


// =========================================================
// IMBALANCE LIMITS
// =========================================================

#define HEALTHY_IMBALANCE 5.0
#define MINOR_IMBALANCE 10.0
#define CRITICAL_IMBALANCE 20.0


// =========================================================
// SENSOR / RAPID CHANGE LIMITS
// =========================================================

#define SENSOR_ERROR_LIMIT 0.05
#define RAPID_CHANGE_LIMIT 0.50


// =========================================================
// TIMING
// =========================================================

unsigned long previousMillis = 0;
const unsigned long sampleInterval = 1000;

unsigned long lcdPreviousMillis = 0;
const unsigned long lcdInterval = 3000;

const unsigned long RECOVERY_TIME = 5000;

unsigned long recoveryStartTime = 0;


// =========================================================
// BATTERY VARIABLES
// =========================================================

float cellVoltage[4] = {
  0, 0, 0, 0
};

float previousCellVoltage[4] = {
  0, 0, 0, 0
};


// =========================================================
// BATTERY STATISTICS
// =========================================================

float packVoltage = 0.0;
float averageVoltage = 0.0;

float highestVoltage = 0.0;
float lowestVoltage = 0.0;

float imbalance = 0.0;

int strongestCell = 1;
int weakestCell = 1;


// =========================================================
// BATTERY HEALTH
// =========================================================

String batteryHealth = "UNKNOWN";


// =========================================================
// FAULT ARRAYS
// =========================================================

bool underVoltageFault[4] = {
  false, false, false, false
};

bool overVoltageFault[4] = {
  false, false, false, false
};


// =========================================================
// FAULT INFORMATION
// =========================================================

int faultCount = 0;

bool sensorAnomaly = false;
bool rapidVoltageFault = false;


// =========================================================
// LCD SCREEN
// =========================================================

int currentScreen = 1;


// =========================================================
// SAFETY STATE MACHINE
// =========================================================

enum SafetyState
{
  SAFETY_NORMAL,
  SAFETY_FAULT,
  SAFETY_RECOVERY
};

SafetyState safetyState = SAFETY_NORMAL;


// =========================================================
// FUNCTION: READ VOLTAGE
// =========================================================

float readVoltage(int pin)
{
  int adcValue = analogRead(pin);

  float voltage =
    (adcValue * 3.3) / 4095.0;

  return voltage;
}


// =========================================================
// FUNCTION: READ ALL CELLS
// =========================================================

void readBatteryCells()
{
  for (int i = 0; i < 4; i++)
  {
    cellVoltage[i] =
      readVoltage(cellPins[i]);
  }
}


// =========================================================
// FUNCTION: CALCULATE STATISTICS
// =========================================================

void calculateBatteryStatistics()
{
  packVoltage = 0.0;

  for (int i = 0; i < 4; i++)
  {
    packVoltage += cellVoltage[i];
  }

  averageVoltage =
    packVoltage / 4.0;


  highestVoltage = cellVoltage[0];
  lowestVoltage = cellVoltage[0];

  strongestCell = 1;
  weakestCell = 1;


  for (int i = 1; i < 4; i++)
  {
    if (cellVoltage[i] > highestVoltage)
    {
      highestVoltage = cellVoltage[i];
      strongestCell = i + 1;
    }

    if (cellVoltage[i] < lowestVoltage)
    {
      lowestVoltage = cellVoltage[i];
      weakestCell = i + 1;
    }
  }
}


// =========================================================
// FUNCTION: EVALUATE BATTERY HEALTH
// =========================================================

void evaluateBatteryHealth()
{
  batteryHealth = "HEALTHY";

  faultCount = 0;

  sensorAnomaly = false;


  for (int i = 0; i < 4; i++)
  {
    underVoltageFault[i] = false;
    overVoltageFault[i] = false;
  }


  for (int i = 0; i < 4; i++)
  {
    // Sensor anomaly
    if (cellVoltage[i] <= SENSOR_ERROR_LIMIT)
    {
      sensorAnomaly = true;
    }


    // Under-voltage
    if (cellVoltage[i] < MIN_CELL_VOLTAGE)
    {
      underVoltageFault[i] = true;
      faultCount++;
    }


    // Over-voltage
    if (cellVoltage[i] > MAX_CELL_VOLTAGE)
    {
      overVoltageFault[i] = true;
      faultCount++;
    }
  }


  // Calculate imbalance
  if (averageVoltage > 0.0)
  {
    imbalance =
      ((highestVoltage - lowestVoltage)
       / averageVoltage) * 100.0;
  }
  else
  {
    imbalance = 0.0;
  }


  bool underFound = false;
  bool overFound = false;


  for (int i = 0; i < 4; i++)
  {
    if (underVoltageFault[i])
      underFound = true;

    if (overVoltageFault[i])
      overFound = true;
  }


  // Health priority
  if (underFound && overFound)
  {
    batteryHealth = "MULTIPLE FAULTS";
  }
  else if (underFound)
  {
    batteryHealth = "WEAK CELL";
  }
  else if (overFound)
  {
    batteryHealth = "OVER VOLTAGE";
  }
  else
  {
    if (imbalance < HEALTHY_IMBALANCE)
    {
      batteryHealth = "HEALTHY";
    }
    else if (imbalance < MINOR_IMBALANCE)
    {
      batteryHealth = "MINOR IMBALANCE";
    }
    else if (imbalance < CRITICAL_IMBALANCE)
    {
      batteryHealth = "CRITICAL IMBALANCE";
    }
    else
    {
      batteryHealth = "PACK FAILURE";
    }
  }
}


// =========================================================
// FUNCTION: DETECT RAPID VOLTAGE CHANGE
// =========================================================

void detectRapidVoltageChange()
{
  rapidVoltageFault = false;


  for (int i = 0; i < 4; i++)
  {
    if (previousCellVoltage[i] > 0.0)
    {
      float voltageChange =
        abs(
          cellVoltage[i]
          - previousCellVoltage[i]
        );


      if (voltageChange >= RAPID_CHANGE_LIMIT)
      {
        rapidVoltageFault = true;
      }
    }


    previousCellVoltage[i] =
      cellVoltage[i];
  }
}


// =========================================================
// FUNCTION: SAFETY KERNEL
// =========================================================

void updateSafetyKernel()
{
  bool anyFault = false;


  if (faultCount > 0)
  {
    anyFault = true;
  }


  if (sensorAnomaly)
  {
    anyFault = true;
  }


  if (rapidVoltageFault)
  {
    anyFault = true;
  }


  switch (safetyState)
  {

    // =====================================================
    // NORMAL
    // =====================================================

    case SAFETY_NORMAL:

      if (anyFault)
      {
        safetyState =
          SAFETY_FAULT;

        digitalWrite(
          RELAY_PIN,
          LOW
        );

        tone(
          BUZZER_PIN,
          2000
        );

        recoveryStartTime = 0;
      }
      else
      {
        digitalWrite(
          RELAY_PIN,
          HIGH
        );

        noTone(
          BUZZER_PIN
        );
      }

      break;


    // =====================================================
    // FAULT
    // =====================================================

    case SAFETY_FAULT:

      digitalWrite(
        RELAY_PIN,
        LOW
      );

      tone(
        BUZZER_PIN,
        2000
      );


      if (!anyFault)
      {
        recoveryStartTime =
          millis();

        safetyState =
          SAFETY_RECOVERY;
      }
      else
      {
        recoveryStartTime = 0;
      }

      break;


    // =====================================================
    // RECOVERY
    // =====================================================

    case SAFETY_RECOVERY:

      digitalWrite(
        RELAY_PIN,
        LOW
      );

      tone(
        BUZZER_PIN,
        2000
      );


      if (anyFault)
      {
        recoveryStartTime = 0;

        safetyState =
          SAFETY_FAULT;
      }

      else if (
        millis() - recoveryStartTime
        >= RECOVERY_TIME
      )
      {
        safetyState =
          SAFETY_NORMAL;

        digitalWrite(
          RELAY_PIN,
          HIGH
        );

        noTone(
          BUZZER_PIN
        );

        recoveryStartTime = 0;
      }

      break;
  }
}


// =========================================================
// FUNCTION: GET SAFETY STATE TEXT
// =========================================================

String getSafetyStateText()
{
  switch (safetyState)
  {
    case SAFETY_NORMAL:
      return "NORMAL";

    case SAFETY_FAULT:
      return "FAULT";

    case SAFETY_RECOVERY:
      return "RECOVERY";
  }

  return "UNKNOWN";
}


// =========================================================
// FUNCTION: UPDATE PHYSICAL LEDs
// =========================================================

void updateLEDStatus()
{
  digitalWrite(
    GREEN_LED,
    LOW
  );

  digitalWrite(
    YELLOW_LED,
    LOW
  );

  digitalWrite(
    RED_LED,
    LOW
  );


  if (safetyState == SAFETY_FAULT)
  {
    digitalWrite(
      RED_LED,
      HIGH
    );
  }

  else if (
    safetyState == SAFETY_RECOVERY
  )
  {
    digitalWrite(
      YELLOW_LED,
      HIGH
    );
  }

  else
  {
    digitalWrite(
      GREEN_LED,
      HIGH
    );
  }
}


// =========================================================
// FUNCTION: UPDATE BLYNK DASHBOARD LEDs
// =========================================================

void updateBlynkLEDs()
{
  if (!Blynk.connected())
    return;

  // Turn all dashboard LEDs OFF
  Blynk.virtualWrite(V11, 0);
  Blynk.virtualWrite(V12, 0);
  Blynk.virtualWrite(V13, 0);

  // GREEN = system operating normally
  if (safetyState == SAFETY_NORMAL)
  {
    Blynk.virtualWrite(V11, 1);
  }

  // YELLOW = recovery / imbalance warning
  else if (safetyState == SAFETY_RECOVERY)
  {
    Blynk.virtualWrite(V12, 1);
  }

  // RED = actual safety fault
  else if (safetyState == SAFETY_FAULT)
  {
    Blynk.virtualWrite(V13, 1);
  }
}


// =========================================================
// FUNCTION: SEND BLYNK TELEMETRY
// =========================================================

void sendBlynkTelemetry()
{
  if (!Blynk.connected())
  {
    return;
  }


  // Cell voltages
  Blynk.virtualWrite(
    V0,
    cellVoltage[0]
  );

  Blynk.virtualWrite(
    V1,
    cellVoltage[1]
  );

  Blynk.virtualWrite(
    V2,
    cellVoltage[2]
  );

  Blynk.virtualWrite(
    V3,
    cellVoltage[3]
  );


  // Pack voltage
  Blynk.virtualWrite(
    V4,
    packVoltage
  );


  // Average voltage
  Blynk.virtualWrite(
    V5,
    averageVoltage
  );


  // Imbalance
  Blynk.virtualWrite(
    V6,
    imbalance
  );


  // Battery health
  Blynk.virtualWrite(
    V7,
    batteryHealth
  );


  // Fault count
  Blynk.virtualWrite(
    V8,
    faultCount
  );


  // Safety state
  Blynk.virtualWrite(
    V9,
    getSafetyStateText()
  );


  // Relay status
  int relayStatus = 0;

  if (
    safetyState ==
    SAFETY_NORMAL
  )
  {
    relayStatus = 1;
  }


  Blynk.virtualWrite(
    V10,
    relayStatus
  );
}


// =========================================================
// FUNCTION: SERIAL DIAGNOSTICS
// =========================================================

void displaySerialData()
{
  Serial.println();
  Serial.println(
    "========== IntelliBMS =========="
  );


  // Cells
  for (int i = 0; i < 4; i++)
  {
    Serial.print("Cell ");
    Serial.print(i + 1);
    Serial.print(" : ");
    Serial.print(
      cellVoltage[i],
      2
    );
    Serial.println(" V");
  }


  Serial.println(
    "------------------------------"
  );


  // Pack
  Serial.print(
    "Pack Voltage     : "
  );

  Serial.print(
    packVoltage,
    2
  );

  Serial.println(" V");


  Serial.print(
    "Average Voltage  : "
  );

  Serial.print(
    averageVoltage,
    2
  );

  Serial.println(" V");


  Serial.print(
    "Strongest Cell   : Cell "
  );

  Serial.print(
    strongestCell
  );

  Serial.print(" (");

  Serial.print(
    highestVoltage,
    2
  );

  Serial.println(" V)");


  Serial.print(
    "Weakest Cell     : Cell "
  );

  Serial.print(
    weakestCell
  );

  Serial.print(" (");

  Serial.print(
    lowestVoltage,
    2
  );

  Serial.println(" V)");


  Serial.println(
    "------------------------------"
  );


  // Health
  Serial.print(
    "Battery Health   : "
  );

  Serial.println(
    batteryHealth
  );


  Serial.print(
    "Total Faults     : "
  );

  Serial.println(
    faultCount
  );


  // Fault details
  if (
    faultCount == 0 &&
    !sensorAnomaly &&
    !rapidVoltageFault
  )
  {
    Serial.println(
      "Faults           : NONE"
    );
  }

  else
  {
    Serial.println(
      "Fault Details:"
    );


    for (int i = 0; i < 4; i++)
    {
      if (underVoltageFault[i])
      {
        Serial.print(
          "Cell "
        );

        Serial.print(
          i + 1
        );

        Serial.print(
          " : UNDER VOLTAGE ("
        );

        Serial.print(
          cellVoltage[i],
          2
        );

        Serial.println(" V)");
      }
    }


    for (int i = 0; i < 4; i++)
    {
      if (overVoltageFault[i])
      {
        Serial.print(
          "Cell "
        );

        Serial.print(
          i + 1
        );

        Serial.print(
          " : OVER VOLTAGE ("
        );

        Serial.print(
          cellVoltage[i],
          2
        );

        Serial.println(" V)");
      }
    }


    if (sensorAnomaly)
    {
      Serial.println(
        "Sensor Anomaly  : DETECTED"
      );
    }


    if (rapidVoltageFault)
    {
      Serial.println(
        "Rapid Change    : DETECTED"
      );
    }
  }


  // Imbalance
  Serial.print(
    "Imbalance        : "
  );

  Serial.print(
    imbalance,
    2
  );

  Serial.println(" %");


  // Safety
  Serial.print(
    "Safety State     : "
  );

  Serial.println(
    getSafetyStateText()
  );


  // Relay
  Serial.print(
    "Relay            : "
  );

  if (
    safetyState ==
    SAFETY_NORMAL
  )
  {
    Serial.println("ON");
  }
  else
  {
    Serial.println("OFF");
  }


  // Blynk
  Serial.print(
    "Blynk            : "
  );

  if (Blynk.connected())
  {
    Serial.println(
      "CONNECTED"
    );
  }
  else
  {
    Serial.println(
      "DISCONNECTED"
    );
  }


  Serial.println(
    "================================"
  );
}


// =========================================================
// LCD SCREEN 1
// =========================================================

void displayLCDScreen1()
{
  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print("C1:");
  lcd.print(
    cellVoltage[0],
    2
  );

  lcd.print(" C2:");
  lcd.print(
    cellVoltage[1],
    2
  );


  lcd.setCursor(0, 1);

  lcd.print("C3:");
  lcd.print(
    cellVoltage[2],
    2
  );

  lcd.print(" C4:");
  lcd.print(
    cellVoltage[3],
    2
  );
}


// =========================================================
// LCD SCREEN 2
// =========================================================

void displayLCDScreen2()
{
  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print("Pack:");
  lcd.print(
    packVoltage,
    2
  );

  lcd.print(" Avg:");
  lcd.print(
    averageVoltage,
    2
  );


  lcd.setCursor(0, 1);

  lcd.print("Hi:C");
  lcd.print(
    strongestCell
  );

  lcd.print(" Lo:C");
  lcd.print(
    weakestCell
  );

  lcd.print(" ");

  lcd.print(
    imbalance,
    1
  );

  lcd.print("%");
}


// =========================================================
// LCD SCREEN 3
// =========================================================

void displayLCDScreen3()
{
  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print(
    "Health:"
  );

  lcd.print(
    batteryHealth
  );


  lcd.setCursor(0, 1);

  lcd.print(
    "State:"
  );

  lcd.print(
    getSafetyStateText()
  );
}


// =========================================================
// LCD SCREEN 4
// =========================================================

void displayLCDScreen4()
{
  lcd.clear();


  int firstFault = -1;


  for (int i = 0; i < 4; i++)
  {
    if (
      underVoltageFault[i] ||
      overVoltageFault[i]
    )
    {
      firstFault = i;
      break;
    }
  }


  lcd.setCursor(0, 0);


  if (
    faultCount == 0 &&
    !sensorAnomaly &&
    !rapidVoltageFault
  )
  {
    lcd.print(
      "NO FAULTS"
    );
  }

  else
  {
    lcd.print(
      "Faults:"
    );

    lcd.print(
      faultCount
    );


    if (sensorAnomaly)
    {
      lcd.print(" S");
    }

    else if (rapidVoltageFault)
    {
      lcd.print(" R");
    }
  }


  lcd.setCursor(0, 1);


  if (firstFault >= 0)
  {
    lcd.print("C");

    lcd.print(
      firstFault + 1
    );


    if (
      underVoltageFault[firstFault]
    )
    {
      lcd.print(
        ":UNDER"
      );
    }

    else if (
      overVoltageFault[firstFault]
    )
    {
      lcd.print(
        ":OVER"
      );
    }
  }

  else if (sensorAnomaly)
  {
    lcd.print(
      "SENSOR ANOMALY"
    );
  }

  else if (rapidVoltageFault)
  {
    lcd.print(
      "RAPID CHANGE"
    );
  }

  else
  {
    lcd.print(
      "SYSTEM OK"
    );
  }
}


// =========================================================
// LCD UPDATE
// =========================================================

void updateLCD()
{
  unsigned long currentMillis =
    millis();


  if (
    currentMillis -
    lcdPreviousMillis
    >= lcdInterval
  )
  {
    lcdPreviousMillis =
      currentMillis;


    currentScreen++;


    if (currentScreen > 4)
    {
      currentScreen = 1;
    }


    switch (currentScreen)
    {
      case 1:
        displayLCDScreen1();
        break;

      case 2:
        displayLCDScreen2();
        break;

      case 3:
        displayLCDScreen3();
        break;

      case 4:
        displayLCDScreen4();
        break;
    }
  }
}


// =========================================================
// SETUP
// =========================================================

void setup()
{
  // Serial
  Serial.begin(115200);


  // GPIO
  pinMode(
    RELAY_PIN,
    OUTPUT
  );

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );

  pinMode(
    GREEN_LED,
    OUTPUT
  );

  pinMode(
    YELLOW_LED,
    OUTPUT
  );

  pinMode(
    RED_LED,
    OUTPUT
  );


  // Start safe
  digitalWrite(
    RELAY_PIN,
    LOW
  );

  digitalWrite(
    GREEN_LED,
    LOW
  );

  digitalWrite(
    YELLOW_LED,
    LOW
  );

  digitalWrite(
    RED_LED,
    LOW
  );

  noTone(
    BUZZER_PIN
  );


  // LCD
  Wire.begin(
    21,
    22
  );

  lcd.init();
  lcd.backlight();

  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print(
    "IntelliBMS"
  );

  lcd.setCursor(0, 1);

  lcd.print(
    "Connecting..."
  );


  // Blynk
  Serial.println();
  Serial.println(
    "Connecting to Blynk..."
  );


  Blynk.begin(
    BLYNK_AUTH_TOKEN,
    ssid,
    pass
  );


  Serial.println();
  Serial.println(
    "================================"
  );

  Serial.println(
    "       IntelliBMS Started"
  );

  Serial.println(
    "     Safety Kernel Active"
  );

  Serial.println(
    "     Cloud Telemetry Active"
  );

  Serial.println(
    "================================"
  );


  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print(
    "IntelliBMS"
  );

  lcd.setCursor(0, 1);

  lcd.print(
    "Cloud Connected"
  );
}


// =========================================================
// MAIN LOOP
// =========================================================

void loop()
{
  // Blynk must run continuously
  Blynk.run();


  unsigned long currentMillis =
    millis();


  // =======================================================
  // BATTERY SAMPLING
  // =======================================================

  if (
    currentMillis -
    previousMillis
    >= sampleInterval
  )
  {
    previousMillis =
      currentMillis;


    // Read cells
    readBatteryCells();


    // Calculate statistics
    calculateBatteryStatistics();


    // Evaluate health and faults
    evaluateBatteryHealth();


    // Detect rapid voltage changes
    detectRapidVoltageChange();


    // Safety controller
    updateSafetyKernel();


    // Physical LEDs
    updateLEDStatus();


    // Blynk dashboard LEDs
    updateBlynkLEDs();


    // Blynk telemetry
    sendBlynkTelemetry();


    // Serial diagnostics
    displaySerialData();
  }


  // LCD
  updateLCD();
}