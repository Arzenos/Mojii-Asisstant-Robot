# 🤖 MOJII: The Living Desktop Assistant

**MOJII** (*Monster Otomatis Jaga Informasi & Interaksi* / Automated Monster for Information & Interaction) is an ESP32-based desktop assistant designed to be a "living" productivity companion. Unlike standard electronic devices, Mojii has moods, a lifecycle, and interacts through animated eye expressions and physical movements.

![Mojii Project](https://via.placeholder.com/800x400?text=Mojii+Robot+Photo+Here)

## 📖 Background Story
This project started from a desire to build a unique desktop accessory on a budget. Inspired by *Dasai Mochi* and *Retro-Futurism* aesthetics, Mojii was built from scratch using affordable electronic components and a handmade casing.

The main challenge was the limitation of tools (no 3D printer), which was overcome by using a **3D Pen** and a **Cardboard Inner Frame** structure. Additionally, the planned "Touch" interaction was innovatively replaced with a **"Knock Detection"** system based on a Gyroscope after the touch sensor failed during assembly. The result is a tough, unique, and character-filled robot.

## 🛠️ Bill of Materials (BOM)
This project is built using the following components:

**Electronics:**
* **Brain:** ESP32 DevKit V1 (Micro USB).
* **Face:** 1.28" GC9A01 Round LCD Display (SPI).
* **Senses:** MPU6050 Gyroscope & Accelerometer (Orientation & Knock Detection).
* **Voice:** Passive Buzzer 5V (Motherboard Speaker).
* **Power:** Micro USB Data Cable + 5V 1A Charger.

**Casing & Structure:**
* 3D Pen Filament (PLA)
* Recycled Cardboard (Inner Frame reinforcement).
* Paper Clips (Optional for Hinge/Stand mechanism).

## ✨ Current Features
Mojii runs on a **Gravity-Based Operating System**. The operating mode changes automatically depending on which side the robot is placed:

### 1. 🐶 Pet Mode (Normal/Upright Position)
An interactive digital pet mode.
* **Daily Mood System:** Mojii wakes up every morning (07:00) with a randomized mood (*Bad, Normal, Good*) that affects how often it begs for attention.
* **Lifecycle:**
    * **Sleep:** Automatically sleeps from 23:00 to 07:00.
    * **Hungry:** Demands food at 09:00, 13:00, and 19:00.
    * **Begging:** Randomly asks for attention (dynamic interval based on mood).
* **Interaction:** Knock on the casing (*Knock! Knock!*) to surprise it or feed it.

### 2. 🕒 Clock Mode (Tilted Left)
Transforms into an aesthetic desk clock.
* Displays **Large Digital Clock** (WIB/GMT+7) synchronized via NTP Server.
* Displays **Real-time Temperature & Weather** (via OpenWeatherMap API).

### 3. 🍅 Pomodoro Mode (Tilted Right)
A focus companion for work or study.
* Automatic Timer Options: 25, 50, 120, or 180 minutes.
* **Shake to Reset:** Shake the robot to change duration or restart the timer.
* **Smart Break:** Automatically enters break mode (Happy Face) when the focus session ends.

### 4. 🎲 Game Mode (Upside Down)
A recreational mode that alternates games every time you re-enter the mode:
* **Dice Roll:** Shake the robot to roll a virtual die (Animation 1-6).
* **Magic 8-Ball:** Ask a question, shake the robot, and get a mystical answer (Yes, No, Maybe, etc.).
* *Note: Flip the robot upright and upside down again to switch between Dice and 8-Ball.*

## 🔮 Future Roadmap
Features planned for the next update (Monday):

* [ ] **Telegram Bot Integration:** Remote control Mojii via chat (Send text to screen, remote commands).
* [ ] **Smart Reminder:** Schedule/task notifications sent from Telegram.
* [ ] **Away Mode:** Command to turn off the screen display (Black Screen) when leaving to save power and prevent burn-in.
* [ ] **Memory Optimization:** Migration to "Huge APP" partition scheme to accommodate larger IoT libraries.

---
*Made with ❤️, Coffee, and a bit of hot solder.*
