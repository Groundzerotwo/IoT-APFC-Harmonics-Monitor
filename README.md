IoT-Based Automatic Power Factor Correction (APFC) & Harmonics Monitor

A 415 V, 50 Hz three-phase Automatic Power Factor Correction (APFC) and Power Quality Monitoring system modeled in MATLAB/Simulink (Simscape Electrical) with two-way cloud control via Blynk Cloud and historical telemetry logging via ThingSpeak.

Author: Peter Atandi

Overview

Three-phase distribution systems often face lagging power factor from inductive motor loads and current distortion from nonlinear rectifier loads. This project simulates a 415 V (phase-to-phase), 50 Hz three-phase feeder in Simscape Electrical with binary-weighted capacitor switching, harmonic and power factor monitoring, remote manual override from Blynk, and cloud logging to ThingSpeak.

Key Features

Three-phase 415 V, 50 Hz power system model with inductive and nonlinear harmonic loads in Simscape Electrical.

Binary-weighted capacitor bank switching across 2 kVAr, 4 kVAr, and 8 kVAr stages (Stages 0-7, 0-14 kVAr total).

Monitoring for Power Factor (PF), Active Power (P), Reactive Power (Q), Voltage THD (THD_V), Current THD (THD_I), and active capacitor stage (0-7).

Two-way Blynk Cloud control supporting automatic mode and remote manual stage selection.

Rate-limited ThingSpeak logging enforcing a 16-second minimum write interval.

Fallback handling via last_good_pf (starting at 0.85) so invalid or transient power factor readings do not force a low floor value.

Repository Contents

APFC_Harmonics.m — MATLAB function for two-way Blynk V0-V5 sync and ThingSpeak telemetry.

APFC_Harmonics_Monitor.slx — Simulink / Simscape Electrical model for the 415 V, 50 Hz APFC and harmonics system.

README.md — Project overview, pin/field mapping, and setup notes.

Cloud Mapping

Blynk Virtual Pins

V0 (Cloud to Simulink): Override mode (0 = automatic, 1 = manual override).

V1 (Cloud to Simulink): Manual capacitor stage (0 to 7).

V2 (Simulink to Cloud): Live Power Factor (PF).

V3 (Simulink to Cloud): Live Active Power (P).

V4 (Simulink to Cloud): Live Reactive Power (Q).

V5 (Simulink to Cloud): Live Current THD (THD_I).

ThingSpeak Fields

Field 1: Power Factor (PF)

Field 2: Active Power (P)

Field 3: Reactive Power (Q)

Field 4: Voltage THD (THD_V)

Field 5: Current THD (THD_I)

Field 6: Active Capacitor Stage (0 to 7)

Capacitor Stages (2, 4, 8 kVAr)

Stage 0: 0 kVAr (0 0 0)

Stage 1: 2 kVAr (0 0 1)

Stage 2: 4 kVAr (0 1 0)

Stage 3: 6 kVAr (0 1 1)

Stage 4: 8 kVAr (1 0 0)

Stage 5: 10 kVAr (1 0 1)

Stage 6: 12 kVAr (1 1 0)

Stage 7: 14 kVAr (1 1 1)

Setup & Usage

Open MATLAB with Simulink and Simscape Electrical installed.

Set your environment variables before running live cloud calls (or keep credentials out of public commits):
setenv('BLYNK_AUTH_TOKEN', 'your_blynk_auth_token');
setenv('THINGSPEAK_CHANNEL_ID', 'your_channel_id');
setenv('THINGSPEAK_WRITE_KEY', 'your_thingspeak_write_key');
setenv('THINGSPEAK_READ_KEY', 'your_thingspeak_read_key');

Open APFC_Harmonics_Monitor.slx with APFC_Harmonics.m in the same folder and run the simulation.

Note on Clock vs. Constant Block: The Clock block has been replaced with a Constant block. If you are reviewing or running this model yourself, replace the Clock block with a Constant block as well so telemetry behaves consistently.

##Simulink model

<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/ed47138e-4705-48cd-ad98-7c3091dff596" />

##Blynk Dashboard 

Override off--Manual stage 0

<img width="1906" height="913" alt="image" src="https://github.com/user-attachments/assets/2ceb67d8-69f8-4a7b-81bf-84f77b97adeb" />

Override mode off-- manual stage 2

<img width="1903" height="910" alt="image" src="https://github.com/user-attachments/assets/5b759a3a-bede-4ab2-889e-6a3a501b7313" />

Override Mode off--manual stage 6

<img width="1907" height="902" alt="image" src="https://github.com/user-attachments/assets/842e1743-0524-498a-b8b8-40af32b9fc1e" />

Override ON -- Manual stage 2

<img width="1907" height="908" alt="image" src="https://github.com/user-attachments/assets/08a46bb9-b6c6-4854-a91a-5910507e6f1c" />

Override Mode ON -- Manual Stage 6

<img width="1906" height="912" alt="image" src="https://github.com/user-attachments/assets/156da722-d0cf-473b-abd5-230f01ccb4bd" />

Override Mode ON -- Manual stage 4

<img width="1902" height="910" alt="image" src="https://github.com/user-attachments/assets/39e25cf0-6e10-4493-aa34-b841aaea0de3" />

Override Mode ON -- Manual stage 4 app dashboard

<img width="1337" height="762" alt="image" src="https://github.com/user-attachments/assets/42f6cd5f-d104-4db9-9993-af482abbeadf" />

###Using Constant block in place of a clock

Override Mode On -- Manual Stage 4 (Blynk)

<img width="1897" height="910" alt="image" src="https://github.com/user-attachments/assets/a44e604c-531f-4bcf-a985-f94d77426e98" />

Thingspeak power Factor

<img width="1282" height="412" alt="image" src="https://github.com/user-attachments/assets/9efc452a-0b46-45e5-8241-05d54b0fd328" />

Thingspeak Active Power

<img width="1282" height="423" alt="image" src="https://github.com/user-attachments/assets/ae9270b8-b52b-47b2-8cb7-9beaf9b8fb47" />

Thingspeak reactive power Q

<img width="1287" height="423" alt="image" src="https://github.com/user-attachments/assets/9bb04706-b1e5-4a5d-afd9-352e6266e6a4" />

THD_V %

<img width="612" height="417" alt="image" src="https://github.com/user-attachments/assets/5f9b19bc-937f-412e-8dab-f60a57aa1e22" />

THD_I %

<img width="586" height="828" alt="image" src="https://github.com/user-attachments/assets/847fafc9-6c13-40fa-8bdd-482950dc418d" />

Thingspeak Stages (Active Capacitor stages 0-7)

<img width="592" height="831" alt="image" src="https://github.com/user-attachments/assets/cb8650f4-9a12-4858-bfc1-795124f89007" />


## Standalone C++ Signal & APFC Control Engine (`cpp_simulation/`)

To bridge the MATLAB/Simulink power-system model toward embedded firmware (such as an ESP32 controller), this repository includes a portable, standard C++17 simulation and control engine (`cpp_simulation/`).

### Modules
- **`signal_model.hpp` / `.cpp`:** Discrete 50 Hz AC waveform generator with configurable lagging phase angle and odd-order harmonic injection (3rd, 5th, 7th).
- **`power_metrics.hpp` / `.cpp`:** Computes $V_{\text{rms}}$, $I_{\text{rms}}$, active power ($P$), apparent power ($S$), signed reactive power ($Q$), power factor ($\text{PF}$), and single-bin DFT harmonic distortion ($\text{THD}_V$, $\text{THD}_I$).
- **`apfc_controller.hpp` / `.cpp`:** Multi-stage capacitor-bank switching state machine (`1 kVAR + 2 kVAR + 2 kVAR`) featuring target PF dead-band control, relay minimum dwell timing (`10 s`), and a high-$\text{THD}_I$ harmonic lockout guard (`> 30%`).
- **`main.cpp`:** Runs an 80-second dynamic test sequence (heavy inductive load, sudden load drop/over-compensation recovery, and severe harmonic distortion lockout) and exports telemetry to `apfc_simulation.csv`.

### Build & Run
```bash
cd cpp_simulation
g++ -std=c++17 main.cpp signal_model.cpp power_metrics.cpp apfc_controller.cpp -o apfc_sim
./apfc_sim

