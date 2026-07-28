<h1 align="center">🚀 ESP32 Wi-Fi Sniffer & Frame Explorer</h1>

<p align="center">
  <img src="https://socialify.git.ci/GitCheckoutMaster/WiFi-Sniffer-ESP32/image?font=Jost&amp;language=1&amp;name=1&amp;owner=1&amp;pattern=Circuit+Board&amp;theme=Light" alt="Project Snapshot" />
</p>

---

## 🔍 What Is This?

This project turns an **ESP32 DevKit V1** into a Wi-Fi sniffer / frame analyzer — but don’t worry, it's totally **harmless** (for now ). Written in **Embedded C**, it leverages the ESP32’s promiscuous mode to capture raw 802.11 frames, classify them, and display useful info via serial. Think of it as a little embedded Wi-Fi detective: it watches beacons, stations, control frames, and more — all in real time.

---

## 🚀 Features

### **✓ Wi‑Fi Packet Sniffing (Promiscuous Mode)**
- Captures raw **802.11 frames** using the ESP32 wifi promiscuous API
- Processes packets in real time

### **✓ Frame Type Classification**
- Identifies:
  - **Management frames** (Beacon, Probe Req/Resp, Auth, Assoc)
  - **Control frames** (RTS, CTS, ACK, Block ACK)
  - **Data frames** (QoS, Null Data, etc.)

### **✓ AP & Station Detection**
- Extracts:
  - SSID
  - BSSID / MAC address
  - Channel
  - RSSI
- Filters stations vs access points

### **✓ Fake Beacon Generation (Educational Only) (Upcoming...)**
- Sends spoofed beacon frames to understand how devices detect APs
- Fully customizable SSID, MAC, and channel

### **✓ Deauthentication Flood (Educational Only) (Upcoming...)**
- Generates deauth frames for controlled lab testing
- Helps understand classic WPA/WPA2 vulnerabilities

> ⚠ **Important:** All active packet generation features are intended **only for isolated testing environments**.

### **✓ Real‑Time Output Display**
- Prints structured packet data to laptop via serial
- Coming soon: support for **OLED / TFT external displays**

### **✓ Channel Hopping**
- Scans through all 2.4GHz channels
- Customizable dwell time per channel

---

## 📸 Preview

Here are some screenshots of the project in action:

<p align="center">
  <img src="https://i.ibb.co/bMFXRLvD/Whats-App-Image-2025-11-17-at-11-52-41-PM.jpg" width="300" alt="Sniffer Screenshot 1" />
  <img src="https://i.ibb.co/8gR9YvSG/Whats-App-Image-2025-11-17-at-11-52-41-PM-1.jpg" width="300" alt="Sniffer Screenshot 2" />
</p>

---

## 🛠 Technologies & Tools
- **ESP32 Development Board**
- **Embedded C** using ESP-IDF
- Wireshark (optional for comparing packet structures)

---

## 📁 Project Structure

Here's how the code repository is organized:

```
.
├── .gitignore
├── CMakeLists.txt
└── main
    ├── CMakeLists.txt
    ├── common.h
    ├── machine_in_the_middle.c
    │
    ├── attacks
    │   ├── fake_beacon
    │   │   ├── fake_beacon.c
    │   │   └── fake_beacon.h
    │   │
    │   └── deauth
    │       ├── deauth.c
    │       └── deauth.h
    │
    ├── wifi_init
    │   ├── wifi_init.c
    │   └── wifi_init.h
    │
    └── wifi_sniffer
        ├── wifi_sniffer.c
        └── wifi_sniffer.h

```

---

## 🏅 Project Badges
- Embedded C Developer
- 802.11 Frame Analyst
- Packet Crafting

---

## Installation

Personally, I have spent more time setting up this project (it is my first time using esp-idf) then time spent on solving the **hardest** bug I faced in this project.
So, I will not share that pain with you, what I recommend instead is you first, 
- Download ESP-IDF in your system
- Open VS code and create a project using ```idf.py create-project <Project name>```
- Do the menuconfig thing (A literal headache)
- Instead of doing the menuconfig thing, you can do it automatically by just running ```idf.py set-target <Your controller name>``` (run this after running export.sh)
- Then specify your current terminal the path for your idf.py file by ```source /path/to/your/esp-idf/folder/export.sh```
- Copy down my code
- Then, build your project by ```idf.py build```
- Lastly, to run it you have to flash the code to your microcontroller, and to do that first you have to know your location of your microcontroller in your system (hopefully it is linux).
- It is usually located in /dev/ttyUSB0, you might have something different (figure out yourself). After knowing ***your own*** system finally to flash your project run this: ```idf.py -p /dev/ttyUSB0 flash```
- To check the output, you can run ```idf.py monitor```

  
