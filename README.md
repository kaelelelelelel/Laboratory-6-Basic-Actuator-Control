# Laboratory Activity 6: Basic Actuator Control

## Objective
Build an H-bridge motor driver circuit controlled by an **ESP32-WROOM-32 (ESP-32D)** microcontroller and verify **button-controlled run/coast behavior** on a 6V brushed DC motor.

---

## Hardware & Datasheet Specifications

### 1. Actuator (Brushed DC Motor)
* **Model:** 130-Size Miniature Brushed DC Motor (Mabuchi `FA-130RA` / `RE-130RA` 6V equivalent)
* **Rated / Operating Voltage:** `6.0 V` DC (operating range `1.5 V – 6.0 V`)
* **Stall Current:** `~0.80 A – 1.30 A` at `6.0 V` (standard 6V 130-size variant rated at `800 mA` stall; high-torque variants reach `~1.3 A`)
* **No-Load Speed:** `~11,500 RPM` at `6.0 V`
* **Datasheet / Reference Links:**
  * [Mabuchi FA-130RA Series Product Specifications](https://product.mabuchi-motor.com/result.html?t=1531210096)
  * [130-Size 6V Brushed DC Motor Reference Specs (Pololu / Tamiya FA-130)](https://www.pololu.com/product/77)

### 2. Motor Driver Breakout Module
* **Breakout Model:** **L298N Dual Full-Bridge Motor Driver Module** (built around the STMicroelectronics `L298N` Multiwatt15 IC)
* **Motor Supply Voltage (`+12V` / `VS`):** Up to `46 V` operating (`50 V` absolute maximum; typically `5 V – 35 V` on standard breakout modules when using the onboard `5V` regulator)
* **Logic Supply Voltage (`VSS`):** `5 V` (`4.5 V – 7 V` range; supplied internally via the onboard `78M05` regulator with the `5V-EN` jumper installed)
* **Output Current Limits (Per Channel):** `2.0 A` continuous DC operation (`2.5 A` repetitive peak, `3.0 A` non-repetitive peak; `4.0 A` total DC across both bridges)
* **Internal Voltage Drop (`VCEsat`):** `~1.8 V` typical (`3.2 V` max) at `1 A` across the bipolar H-bridge
* **Datasheet Links:**
  * [STMicroelectronics L298 Dual Full-Bridge Driver Datasheet (PDF)](https://www.st.com/resource/en/datasheet/l298.pdf)
  * [Texas Instruments DRV8833 Dual H-Bridge Motor Driver Datasheet (PDF)](https://www.ti.com/lit/gpn/DRV8833) *(Lecture reference driver)*

---

## Driver Substitution Note: Why the L298N Was Used Instead of the DRV8833

The lecture example specifies a **Texas Instruments DRV8833** dual H-bridge breakout, whereas this build uses an **L298N Dual H-Bridge Motor Driver Module** due to local hardware availability and broader voltage/current headroom (`2.0 A` continuous per channel up to `46 V`, compared to the DRV8833's `1.5 A` RMS / `10.8 V` maximum). Both ICs implement a dual full H-bridge topology capable of bi-directional drive and high-impedance coasting, allowing the exact same control logic to be mapped directly from the lecture's `DRV8833` pinout to the `L298N`:

| Lecture Pin (`DRV8833`) | L298N Equivalent | Functional Mapping |
| :--- | :--- | :--- |
| **`AIN1`** | **`IN1`** (`GPIO 26`) | Bridge A Logic Input 1 (`HIGH` during run, `LOW` during coast) |
| **`AIN2`** | **`IN2`** (`GPIO 27`) | Bridge A Logic Input 2 (held `LOW` for unidirectional run/coast) |
| **`nSLEEP`** | **`ENA`** (`GPIO 25`) | Channel A Enable (`ENA` jumper cap removed; `HIGH` enables Bridge A) |
| **`VM`** | **`+12V` (`VS`)** | Motor supply input (`6.0 V` from two `2xAA` battery holders in series) |
| **`GND`** | **`GND`** | Common ground shared between the 6V battery pack, L298N, and ESP32 |
| **`AOUT1` / `AOUT2`** | **`OUT1` / `OUT2`** | Bridge A motor output terminals connected to the 6V 130 DC motor |

*(Note: Because the L298N uses a bipolar junction transistor [BJT] output stage rather than low-resistance MOSFETs, it drops roughly `1.4 V – 1.8 V` internally; the `5V-EN` jumper is kept installed while the ESP32 remains powered via USB.)*

---

## Pin Assignment & Wiring Diagram

| Connection | From | To | Notes |
| :--- | :--- | :--- | :--- |
| **Motor Power (`VM`)** | 6V Series Pack (`+`) | L298N `+12V` (`VS`) | Two `2xAA` (`1.5 V`) holders wired in series (`6.0 V` total) |
| **Common Ground** | 6V Series Pack (`-`) & ESP32 `GND` | L298N `GND` (via breadboard `-` rail) | Ties battery negative, driver ground, and MCU ground together |
| **Motor Outputs** | 6V 130 DC Motor tabs | L298N `OUT1` & `OUT2` | Driven by Bridge A |
| **Logic Input 1 (`AIN1`)** | ESP32 `GPIO 26` | L298N `IN1` | Driven `HIGH` when button is pressed |
| **Logic Input 2 (`AIN2`)** | ESP32 `GPIO 27` | L298N `IN2` | Held `LOW` |
| **Enable (`nSLEEP`)** | ESP32 `GPIO 25` | L298N `ENA` (front pin) | `ENA` jumper cap removed so ESP32 controls enable state |
| **Control Button** | Tactile Push Button | ESP32 `GPIO 18` & Breadboard `GND` | Configured with `INPUT_PULLUP` (active-low press) |

```text
   [2xAA (3V)]---(Series Splice)---[2xAA (3V)]  =  6.0 V Battery Pack
    (-) Black                        (+) Red
        |                               |
        v                               v
  [Breadboard GND Rail]          [L298N +12V (VS)]
    |               |
    |               +-----------> [L298N GND]
    |
    +---[Push Button]-----------> [ESP32 GPIO 18]
    |
    +---------------------------> [ESP32 GND]
                                  [ESP32 GPIO 25] ---> [L298N ENA] (Cap Removed)
                                  [ESP32 GPIO 26] ---> [L298N IN1]
                                  [ESP32 GPIO 27] ---> [L298N IN2]

  [L298N OUT1] & [L298N OUT2] ---> [6V 130 Brushed DC Motor]
```

---

## Observed Behavior (Button-Controlled Run / Coast)

* **Initial / Idle State (Button Released):** On power-up, the L298N power indicator LED illuminates and the Serial Monitor prints `[LAB6] Ready. Hold button on GPIO 18 to RUN, release to COAST.` With `IN1 = LOW` and `IN2 = LOW`, both halves of Bridge A are turned off, leaving the motor outputs floating and the rotor stationary.
* **Run State (Button Held Down):** Pressing and holding the tactile push button pulls `GPIO 18` `LOW`, setting `IN1 = HIGH` and `IN2 = LOW` (`ENA = HIGH`). The Serial Monitor prints `State: RUN (IN1=HIGH, IN2=LOW)`, and the 6V 130 DC motor spins continuously at full speed.
* **Coast State (Button Released):** Releasing the button returns `GPIO 18` `HIGH`, setting `IN1 = LOW` and `IN2 = LOW`. The Serial Monitor prints `State: COAST (IN1=LOW, IN2=LOW)`, cutting drive current so the motor freewheels smoothly to a stop via bearing and brush friction rather than abruptly braking.

---

## Questions & Pin Role Explanations

### 1. Roles of `AIN1`, `AIN2`, `nSLEEP`, `VM`, and Common Ground
* **`AIN1` and `AIN2` (`IN1` and `IN2` on L298N):** Logic-level control inputs from the microcontroller that set the switching state of the four transistors in H-bridge Channel A. Setting `AIN1 = HIGH` and `AIN2 = LOW` drives current through the motor in the forward direction; `AIN1 = LOW` and `AIN2 = HIGH` reverses polarity for reverse rotation; and setting both `LOW` (`LOW`/`LOW`) opens all switches so the motor coasts freely.
* **`nSLEEP` (`ENA` on L298N):** Master enable/sleep control for the driver stage. On the DRV8833, pulling `nSLEEP` `HIGH` wakes the internal charge pump and H-bridge logic from low-power sleep mode (and pulling it `LOW` disables the outputs). On the L298N, pulling `ENA` `HIGH` performs the equivalent enable function for Channel A, while applying a PWM signal to `ENA` modulates average motor voltage and speed.
* **`VM` (`+12V` / `VS` on L298N):** The high-current motor power supply rail feeding the H-bridge output transistors. Isolating `VM` (`6.0 V` from the series AA battery pack) from the microcontroller's `3.3 V` logic supply allows the driver to deliver high startup and stall currents to the motor without browning out or damaging the ESP32.
* **Common Ground (`GND`):** The shared `0 V` electrical reference node connecting the battery pack negative terminal, the L298N ground, and the ESP32 ground. Because logic signals (`IN1`, `IN2`, `ENA`) are measured as voltage differences relative to `GND`, omitting common ground leaves the driver inputs floating without a return path, preventing reliable switching.
