# Intelligent Multi-Cell Battery Monitoring System

An ESP32-based intelligent battery monitoring and safety system designed to monitor a simulated 4-cell lithium battery pack in real time using Wokwi and Blynk IoT.

## Project Overview

The system monitors four individual battery cells and provides:

- Individual cell voltage monitoring
- Pack voltage calculation
- Average cell voltage
- Cell voltage imbalance analysis
- Weakest and strongest cell identification
- Battery health classification
- Safety-state monitoring
- Fault detection and counting
- Relay protection
- Buzzer warning
- RGB/individual status LED indication
- LCD-based diagnostic HMI
- Blynk cloud telemetry
- Professional Blynk monitoring dashboard
- Fault-tolerant runtime behavior

The system is implemented using an ESP32 and is simulated using Wokwi.

---

# System Architecture

The project consists of four major layers:

1. Battery sensing and analytics
2. Safety and fault-management kernel
3. Embedded HMI and diagnostics
4. Cloud telemetry and monitoring dashboard

The architecture is designed to keep safety-critical embedded functions operating even when cloud connectivity is unavailable.

---

# Task 1 - Adaptive Multi-Cell Battery Intelligence Engine

The system monitors a simulated 4-cell lithium battery pack.

### Monitored parameters

- Cell 1 voltage
- Cell 2 voltage
- Cell 3 voltage
- Cell 4 voltage
- Pack voltage
- Average cell voltage
- Voltage imbalance
- Weakest cell
- Strongest cell
- Battery health

### Battery health states

The system classifies the battery into different health conditions:

- HEALTHY
- MINOR IMBALANCE
- CRITICAL IMBALANCE
- PACK FAILURE

The system continuously evaluates the individual cell voltages and determines the overall battery condition.

### Blynk Datastreams

| Virtual Pin | Parameter |
|---|---|
| V0 | Cell 1 Voltage |
| V1 | Cell 2 Voltage |
| V2 | Cell 3 Voltage |
| V3 | Cell 4 Voltage |
| V4 | Pack Voltage |
| V5 | Average Voltage |
| V6 | Imbalance |
| V7 | Battery Health |
| V8 | Fault Count |
| V9 | Safety State |
| V10 | Relay Status |
| V11 | Healthy LED |
| V12 | Warning LED |
| V13 | Fault LED |

---

# Task 2 - Event-Driven Safety Protection Kernel

The safety subsystem uses a non-blocking event-driven architecture.

The system does not depend on delay-based control for its main runtime logic.

Timing is handled using `millis()` so that sensing, safety checks, LCD updates, relay control and cloud communication can operate independently.

## Safety conditions

The system monitors for conditions such as:

- Weak cell voltage
- Cell overvoltage
- Critical voltage imbalance
- Sensor anomalies
- Invalid sensor readings
- Rapid voltage changes
- Battery pack failure

## Protection actions

Depending on the detected condition, the controller can:

- Activate the warning/fault LED
- Activate the buzzer
- Display warning information on the LCD
- Disconnect the battery using the relay
- Increment the fault counter
- Change the safety state
- Return to normal operation after safe recovery conditions are satisfied

## Anti-relay chatter

Relay control includes stable state handling so that small fluctuations around a threshold do not repeatedly switch the relay.

Recovery logic is used to prevent unstable transitions between normal and protection states.

---

# Task 3 - Intelligent Embedded HMI & Diagnostic Interface

A 20x4 I2C LCD is used as the embedded Human-Machine Interface.

The LCD provides multiple diagnostic screens containing information such as:

### Screen 1 - Cell Voltages

- Cell 1
- Cell 2
- Cell 3
- Cell 4

### Screen 2 - Pack Analytics

- Pack voltage
- Average voltage
- Imbalance
- Battery health

### Screen 3 - Protection Status

- Safety state
- Relay state
- Fault count

### Screen 4 - Diagnostics

- Weakest cell
- Strongest cell
- Fault information
- System status

The display updates periodically without using blocking delays.

During critical conditions, fault information receives higher priority than normal monitoring screens.

---

# Task 4 - Fault-Tolerant Embedded Runtime System

The runtime subsystem is designed to detect abnormal hardware and software conditions.

## Fault conditions

Examples include:

- Sensor disconnection
- Invalid ADC readings
- Out-of-range voltage
- Frozen ADC readings
- Unexpected relay state
- Persistent safety faults
- Communication-related problems

## Runtime operating modes

The system uses operational states including:

- NORMAL
- DEGRADED
- FAILSAFE
- SHUTDOWN

Healthy modules continue operating when possible while faulty conditions are isolated.

Fault events are tracked using the fault counter and system state.

Recovery mechanisms allow the system to return to a normal operating state when the detected condition is cleared and the system becomes stable.

---

# Task 5 - Intelligent Cloud Telemetry Architecture

Blynk IoT is used for cloud telemetry and remote monitoring.

The ESP32 sends important battery information to the Blynk platform.

## Telemetry

The cloud system receives:

- Cell voltages
- Pack voltage
- Average voltage
- Imbalance
- Battery health
- Fault count
- Safety state
- Relay state
- Healthy LED status
- Warning LED status
- Fault LED status

## Event-driven telemetry

Instead of continuously transmitting every value at a fixed high frequency, important telemetry updates are generated when:

- Battery state changes
- Safety state changes
- Faults occur
- Voltage thresholds are crossed
- Protection conditions occur
- Important operating values change

This reduces unnecessary cloud traffic.

## WiFi failure handling

The embedded battery monitoring and safety functions are designed to continue operating even when WiFi or Blynk connectivity is unavailable.

Cloud communication is treated as a separate subsystem from the core safety logic.

When connectivity is restored, telemetry can resume.

---

# Task 6 - Executive Battery Intelligence Dashboard

A professional Blynk dashboard was created for battery monitoring and operator visibility.

## Dashboard components

The dashboard contains live monitoring widgets for:

- Cell 1 Voltage
- Cell 2 Voltage
- Cell 3 Voltage
- Cell 4 Voltage
- Pack Voltage
- Average Voltage
- Imbalance
- Battery Health
- Fault Count
- Safety State
- Relay Status

Additional dashboard indicators include:

- Healthy LED
- Warning LED
- Fault LED

## Historical monitoring

The dashboard also provides graphical monitoring of:

- Cell voltage trends
- Pack voltage
- Average voltage
- Imbalance

This allows the operator to observe battery behavior over time.

## Dashboard status interpretation

### Healthy

Battery cells are operating normally and the system is in a safe operating condition.

### Minor Imbalance

The battery remains operational but cell voltage differences require monitoring.

### Critical Imbalance

The cell voltage difference has reached a critical level and protection logic may be activated.

### Pack Failure

A severe battery or sensing condition has been detected and the system enters a protective operating state.

---

# Hardware / Simulation Components

The project is simulated using Wokwi.

Main components include:

- ESP32
- Four potentiometers for simulated cell voltage inputs
- 20x4 I2C LCD
- Relay module
- Buzzer
- Healthy LED
- Warning LED
- Fault LED
- Resistors
- Connecting wires

The potentiometers are used to simulate changing individual cell voltages.

---

# Software

## Platform

- ESP32
- Arduino framework
- Wokwi simulator
- Blynk IoT

## Main libraries

The project uses libraries required for:

- Blynk IoT communication
- WiFi connectivity
- I2C LCD
- ESP32 hardware control

The exact library versions are documented in the project files where applicable.

---

# Wokwi Simulation

The complete hardware simulation is implemented in Wokwi.

The simulation contains the ESP32, four cell-voltage inputs, LCD, relay, buzzer and status LEDs.

**Wokwi Project:**

Paste the Wokwi project URL here.

---

# Blynk Dashboard

The Blynk dashboard provides the cloud-based monitoring interface.

It displays real-time battery measurements, safety information, fault information, status indicators and historical trends.

**Blynk Dashboard:**

The dashboard is associated with the Blynk device/template used for this project.

Do not publish Blynk authentication tokens or WiFi credentials in this repository.

---

# How to Run the Project

## 1. Open the Wokwi project

Open the Wokwi project containing:

- `sketch.ino`
- `diagram.json`
- `libraries.txt`

## 2. Start the simulation

Start the Wokwi simulation using the Run button.

The ESP32 will initialize the sensors, LCD, LEDs, relay and other peripherals.

## 3. Simulate cell voltage changes

Adjust the four potentiometers to simulate different cell voltages.

Changing the potentiometers allows different battery conditions to be tested.

For example:

- Similar cell voltages -> Healthy condition
- Small voltage difference -> Minor Imbalance
- Large voltage difference -> Critical Imbalance
- Invalid/extreme condition -> Protection/Fault condition

## 4. Observe the LCD

The LCD automatically displays battery information and diagnostic information.

The display rotates between monitoring and diagnostic screens.

Critical conditions receive higher display priority.

## 5. Observe protection outputs

Depending on the simulated battery condition:

- LEDs change state
- Buzzer may activate
- Relay may change state
- Safety state changes
- Fault count may increase

## 6. Connect to Blynk

Configure the required Blynk credentials and WiFi information in the local project.

Do not commit private credentials to GitHub.

After connection, the Blynk dashboard displays the telemetry data.

---

# Testing Strategy

The system can be tested by changing the four simulated cell voltages.

## Test 1 - Balanced Battery

Set the four cells to similar voltages.

Expected result:

- Healthy status
- Normal safety state
- Relay remains enabled
- Healthy indicator active
- No fault count increase

## Test 2 - Minor Imbalance

Create a small difference between the cell voltages.

Expected result:

- Battery health changes to Minor Imbalance
- Imbalance value increases
- Warning indication may become active

## Test 3 - Critical Imbalance

Create a large difference between the cell voltages.

Expected result:

- Critical imbalance detected
- Warning/fault indication activated
- Safety state changes
- Protection logic may operate the relay

## Test 4 - Fault Condition

Simulate an invalid or extreme cell reading.

Expected result:

- Fault detected
- Fault counter updated
- Fault indication activated
- Protection state entered where required

## Test 5 - Recovery

Return the simulated cell voltages to safe and stable values.

Expected result:

- Fault condition clears after the recovery logic is satisfied
- Safety state returns toward NORMAL
- Relay returns to the permitted state
- Dashboard values update

---

# Repository Structure

The GitHub repository contains the project source code, Wokwi configuration and supporting documentation.

Recommended structure:

```text
intelligent-multi-cell-battery-monitoring-system/
│
├── README.md
├── sketch.ino
├── diagram.json
├── libraries.txt
│
├── docs/
│   ├── project-report.md
│   ├── task-analysis.md
│   └── testing.md
│
└── screenshots/
    ├── wokwi-simulation.png
    ├── blynk-dashboard.png
    └── testing-results.png