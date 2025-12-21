# Optical Air-Gap File Transfer System

**Status:** 🚧 In Progress | **Current Phase:** Milestone 1 (Receiver Logic)

A learning-focused communication system built from first principles, transferring data from a screen to a webcam without WiFi, Bluetooth, or USB.

## 🏗 Architecture
* **Data Plane:** Visual transmission (Screen → Webcam)
* **Control Plane:** Audio transmission (Speaker → Mic)
* **Protocol:** Stop-and-wait ARQ with CRC

## 🛠 Environment
* **Language:** C++ (OpenCV 4.12.0)
* **Compiler:** MSVC (Visual Studio Build Tools 2022)
* **Platform:** Windows 10/11

## 🎓 Methodology
This project follows a strict "first principles" learning approach:
* **No Copy-Paste:** All core logic is implemented manually to ensure deep understanding.
* **Assignment-Style Development:** Progress is structured into "Labs" with specific learning objectives.
* **Skeleton Code:** I utilize skeleton structures for boilerplate (like OpenCV setup) but implement the critical algorithms (symbol detection, clock recovery, CRC) myself.

---

## 📅 Project Milestones

### Phase 0: Setup & Infrastructure
- [x] **Lab 0: Environment Setup** (CMake, MSVC, OpenCV linked)
- [x] **Lab 0.5: Version Control** (Git init, .gitignore, GitHub repo)

### Phase 1: Physical Layer (The "Wire")
- [X] **Lab 1: The Optical Bit**
    - [X] Implement brightness thresholding logic
    - [XS] Calibrate "Black" vs "White" levels
- [X] **Lab 2: Optical Clocking** (Fixed bit periods & mid-symbol sampling)
- [X] **Lab 3: Spatial Multiplexing** (Grid-based transmission)

### Phase 2: Data Link Layer (Reliability)
- [ ] **Lab 4: Framing** (Preamble + Header + Payload)
- [ ] **Lab 5: Error Detection** (CRC Implementation)
- [ ] **Lab 6: Audio Control Channel** (ACK/NACK tones)

### Phase 3: Application Layer
- [ ] **Lab 7: The File Transfer** (Chunking & Reassembly)
