# Real-Time Oliguric Risk Prediction via IoT & T-LSTM
**Author:** Siddharth Shankar Mahapatra (OUTR, Electronics & Instrumentation)

### Project Overview
This project addresses the challenge of early Acute Kidney Injury (AKI) detection using a low-cost IoT system. I developed a wearable/bedside monitor using an **Arduino Uno** and **ESP-01** to track vitals (BPM, Temperature) and urine output (Flow Sensor). The data is streamed to **ThingSpeak** and processed using a custom **Time-Aware LSTM (T-LSTM)** to account for irregular sampling intervals.

### Technical Stack
- **Hardware:** ESP8266 (ESP-01), Arduino, DHT11, Hall-Effect Flow Sensor, Pulse Sensor.
- **Cloud:** ThingSpeak (REST API for data logging).
- **Deep Learning:** PyTorch (T-LSTM for time-series forecasting).

### Key Innovation: Temporal Decay
Unlike standard LSTMs, this model incorporates a learnable temporal decay factor. In clinical IoT, data packets are often delayed or missing. My implementation uses the elapsed time ($\Delta t$) to weigh the importance of past hidden states, ensuring the model is robust to "jitter" in the data stream.

### How to Run
1. Upload `/firmware/final_project.ino` to your Arduino.
2. Run `python data_utils.py` to generate the training features.
3. Run `python model.py` to initialize the T-LSTM architecture.

### 📊 Dataset Source: MIMIC-III & IoT Hybrid
The model was trained and validated using a hybrid dataset strategy:

1. **Primary Training Data:** I utilized the **MIMIC-III (Medical Information Mart for Intensive Care III)** database, specifically focusing on the `chartevents` and `outputevents` tables for ICU patients. This provided over 12,000 high-fidelity clinical records of heart rate, temperature, and hourly urine output.
2. **IoT Integration:** To bridge the gap between clinical theory and real-time monitoring, I supplemented the MIMIC data with logs from my **Arduino-based IoT prototype**. This added "noise" and "temporal jitter" to the training set, making the T-LSTM more robust to the network lag typical of the ESP-01 module.

**Note on Licensing:** Access to the MIMIC-III dataset is restricted to credentialed researchers who have completed CITI "Data or Specimens Only Research" training. In compliance with PhysioNet's Data Use Agreement (DUA), the raw MIMIC-III files are **not** included in this repository.