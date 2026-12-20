# Relay Download Manager

![Language](https://img.shields.io/badge/Language-C++-00599C?style=for-the-badge&logo=cplusplus)
![Platform](https://img.shields.io/badge/Platform-Ubuntu-E95420?style=for-the-badge&logo=ubuntu)
![Framework](https://img.shields.io/badge/Framework-Qt5-41CD52?style=for-the-badge&logo=qt)
![OS](https://img.shields.io/badge/OS-Linux-black?style=for-the-badge&logo=linux)
![Version](https://img.shields.io/badge/Version-2.1-green?style=for-the-badge)

## 📌 Project Overview

Relay Download Manager is a multithreaded and multiprocess desktop application developed as an Operating Systems semester project.

The application provides an efficient and reliable way to download files from the internet using parallel downloading, process management, scheduling algorithms, bandwidth management, file integrity verification and crash recovery.

The project demonstrates the practical implementation of fundamental Operating System concepts in a real-world desktop application.

---

## 👥 Team Members

| Name | Registration Number | Responsibility |
|------|---------------------|----------------|
| Tayyab Mehmood | 242761 | Download Engine and Segmentation |
| Zaib Saadat | 242770 | Queue Scheduling and Bandwidth Management |
| Zara Khalid | 242764 | File Integrity Verification and Merging |

**Course:** Operating Systems

**Project:** Relay Download Manager

**Development Platform:** Ubuntu Linux

---

## 🎯 Project Objectives

- Implement concurrent file downloading using multiple processes and threads.
- Demonstrate inter-process communication through pipes and FIFOs.
- Implement process synchronization using mutexes and semaphores.
- Compare different scheduling and cache replacement algorithms.
- Provide file integrity verification using SHA-256.
- Implement automatic recovery of interrupted downloads.
- Develop an interactive graphical user interface.
- Implement and test custom system calls in xv6.

---

## 🚀 Key Features

### 1. Multi-File Downloading

- Download multiple files using direct URLs.
- Accept multiple links in a single submission.
- Display individual download progress.
- Manage up to 32 queue entries.

### 2. Parallel and Segmented Downloading

- Divide files into smaller segments.
- Support up to 8 segments per file.
- Allow up to 4 simultaneous download workers per file.
- Download up to 3 files concurrently in Parallel mode.
- Support single-stream downloading when segmentation is unavailable.

### 3. Download Scheduling

The application supports three downloading modes.

| Scheduling Mode | Description |
|-----------------|-------------|
| FCFS | Downloads eligible files according to their arrival order. |
| Round Robin | Allocates download time to eligible files in rotating turns. |
| Parallel | Allows multiple files to download simultaneously. |

### 4. Download Controls

- Pause downloads.
- Resume downloads.
- Cancel active downloads.
- Clear completed download history.
- Open downloaded files.
- Access temporary segment folders.

### 5. Bandwidth Management

- Set custom download speed limits.
- Share available bandwidth between active downloads.
- Monitor real-time download speeds.
- Support unlimited downloading.

### 6. File Integrity Verification

- Generate SHA-256 fingerprints.
- Verify downloaded segments before merging.
- Detect changes in downloaded segments.
- Automatically retry corrupted segments.
- Support optional expected SHA-256 verification.
- Merge verified segments in their original order.

### 7. Crash Recovery

- Automatically save download checkpoints.
- Configure checkpoint intervals.
- Recover interrupted download sessions.
- Validate previously downloaded segments.
- Reuse valid completed segments.
- Reduce unnecessary re-downloading.

### 8. Cache Management

The application implements two metadata cache replacement algorithms.

| Algorithm | Description |
|-----------|-------------|
| FIFO | Removes the oldest cached entry first. |
| LRU | Removes the least recently used cached entry first. |

Cache performance can be evaluated using cache hits, cache misses and different cache capacities.

---

## 🏗️ System Architecture

The application consists of three integrated components.

```mermaid
flowchart TD
    A[User Interface] --> B[Download Queue]
    B --> C[Scheduling and Bandwidth Management]
    C --> D[Download Engine]
    D --> E[File Segmentation]
    E --> F[Parallel Download Workers]
    F --> G[Segment Verification]
    G --> H{Integrity Check}
    H -->|Failed| I[Retry Corrupted Segment]
    I --> F
    H -->|Passed| J[Merge Segments]
    J --> K[Final File Verification]
    K --> L[Save Completed File]

    B --> M[Checkpoint Manager]
    F --> M
    M --> N[Crash Recovery]
    N --> B
```

---

## 📚 Operating System Concepts Implemented

| Module | OS Concept | Implementation |
|--------|------------|----------------|
| M1 | Process Management | Process creation using fork() and exec() |
| M2 | Inter-Process Communication | Anonymous pipes and named FIFOs |
| M3 | Signal Handling | SIGINT, SIGTERM, SIGCHLD and SIGUSR1 |
| M4 | Multithreading | POSIX threads and concurrent execution |
| M5 | Synchronization | Mutexes, semaphores and condition variables |
| M6 | Algorithms | Scheduling, segmentation and cache replacement |
| M7 | Graphical User Interface | Interactive monitoring and download controls |

---

## 📂 Project Directory Structure

The main source code is organized according to individual team responsibilities.

```text
B5/
│
├── Tayyab/
│   ├── Module1/          Process Creation
│   ├── Module2/          Inter-Process Communication
│   ├── Module3/          Worker Signal Handling
│   ├── Module4/          Worker Thread Pool
│   ├── Module5/          Worker Synchronization
│   ├── Module6/          File Segmentation
│   └── Module7/          Segments Panel
│
├── Zaib/
│   ├── Module1/          Process Monitoring
│   ├── Module2/          Queue Communication
│   ├── Module3/          Queue Signal Handling
│   ├── Module4/          Bandwidth Refill Threads
│   ├── Module5/          Bandwidth Synchronization
│   ├── Module6/          Scheduling Algorithms
│   └── Module7/          Queue Panel
│
├── Zara/
│   ├── Module1/          Verification Process
│   ├── Module2/          Retry Communication
│   ├── Module3/          Safe Merge Handling
│   ├── Module4/          Verification Threads
│   ├── Module5/          Merge Synchronization
│   ├── Module6/          Cache Replacement
│   └── Module7/          Integrity Panel
│
├── app/                  Main Application and GUI
├── extra-feature/        Checkpoint and Crash Recovery
├── xv6/                  Modified xv6 Operating System
├── patches/              Kernel Modification Patches
├── tests/                Automated Testing Scripts
├── graphs/               Performance Graphs and CSV Data
├── report/               Project Documentation
├── packaging/            Ubuntu Application Packaging
├── Makefile              Build Configuration
├── setup-ubuntu.sh       Dependency Installation
├── run.sh                Application Launcher
└── README.md
```

---

## 👨‍💻 Individual Module Contributions

### Tayyab Mehmood — Download Engine

Responsible for managing the actual downloading process.

- Process creation and worker management.
- File segmentation and byte-range allocation.
- Communication between download workers and the controller.
- Detection and recovery of failed workers.
- Thread pool management.
- Worker synchronization using mutexes and semaphores.
- Real-time segment monitoring.

### Zaib Saadat — Scheduling and Bandwidth Management

Responsible for managing download requests and resource allocation.

- Download queue management.
- Process monitoring.
- FCFS and Round Robin scheduling.
- Parallel download management.
- Bandwidth allocation and speed control.
- Pause, resume and cancellation operations.
- Real-time queue monitoring.

### Zara Khalid — Verification and Merging

Responsible for maintaining file integrity and producing completed files.

- SHA-256 checksum generation.
- Segment integrity verification.
- Corruption detection and retry management.
- Ordered file merging.
- Thread synchronization during verification.
- FIFO and LRU cache replacement algorithms.
- Integrity monitoring panel.

### Shared Feature — Crash Recovery

The integrated application includes a checkpoint-based crash recovery mechanism that saves download progress and restores valid completed segments after unexpected interruptions.

---

## 🖥️ Graphical User Interface

The application provides three main monitoring panels.

### Queue Panel

Displays:

- File name
- Download status
- Download progress
- Download speed
- Waiting time

### Segments Panel

Displays:

- Segment number
- Byte range
- Process ID (PID)
- Downloaded bytes
- Segment progress
- Worker status

### Integrity Panel

Displays:

- Segment verification status
- Retry count
- SHA-256 fingerprints
- Cache hits and misses
- Merging progress

---

## ⚙️ Application Settings

| Setting | Purpose |
|---------|---------|
| Download Mode | Selects the scheduling algorithm |
| Parts | Determines the number of file segments |
| Speed Limit | Controls overall bandwidth consumption |
| Save Checkpoints | Enables automatic recovery information |
| Checkpoint Interval | Determines how frequently progress is saved |
| Metadata Cache | Selects FIFO or LRU replacement |
| Cache Size | Determines the metadata cache capacity |
| Expected Digest | Allows optional SHA-256 verification |

---

## 🛠️ Technologies Used

| Technology | Purpose |
|------------|---------|
| C++ | Core application development |
| Qt5 | Graphical user interface |
| Linux | Operating system environment |
| POSIX Threads | Multithreading |
| POSIX Semaphores | Resource synchronization |
| Mutexes | Shared resource protection |
| Pipes and FIFOs | Inter-process communication |
| libcurl | HTTP and HTTPS downloading |
| SHA-256 | File integrity verification |
| Python | Automated testing and experiments |
| Matplotlib | Performance visualization |
| xv6 | Operating system kernel development |
| QEMU | xv6 emulation |
| Git and GitHub | Version control and collaboration |

---

## 📥 Installation and Execution

### Method 1 — Ubuntu Desktop Application

If using the packaged Ubuntu release:

1. Download and extract the release ZIP.
2. Open the included `.deb` file.
3. Click Install.
4. Enter your Ubuntu password if requested.
5. Open Show Applications.
6. Search for Relay Download Manager.
7. Launch the application.

Once installed, the application can be launched directly from the Ubuntu application menu.

### Method 2 — Build from Source

#### Step 1 — Clone the repository

```bash
git clone https://github.com/Zaib-Saadat/OS-Download-Manager.git
```

#### Step 2 — Navigate to the project

```bash
cd OS-Download-Manager
```

If the source files are inside a subdirectory, navigate to the folder containing the Makefile and run.sh before continuing.

#### Step 3 — Install dependencies

```bash
bash setup-ubuntu.sh
```

#### Step 4 — Build the application

```bash
make
```

#### Step 5 — Run the application

```bash
bash run.sh
```

---

## 🧪 Testing the Application

### Offline Demonstration

The application includes a local testing environment that allows downloading sample files without an internet connection.

From the source directory:

```bash
bash run.sh --demo
```

For the installed application:

```bash
relay-download-manager --demo
```

### Sample Download Links

The following links work while the offline demonstration server is running.

| File | Testing Purpose |
|------|-----------------|
| http://127.0.0.1:8765/Relay-Report.pdf | PDF downloading |
| http://127.0.0.1:8765/Experiment.csv | Multiple file downloading |
| http://127.0.0.1:8765/Performance.png | Image downloading |
| http://127.0.0.1:8765/demo.bin | Segmentation and crash recovery |
| http://127.0.0.1:8765/single.bin | Single-stream downloading |
| http://127.0.0.1:8765/broken.bin | Failure handling and retries |
| http://127.0.0.1:8765/missing.txt | Invalid URL handling |

### Automated Testing

Run the following command from the source directory:

```bash
make test
```

The automated tests cover:

- Worker failure and recovery
- Pause and resume functionality
- Download cancellation
- Round Robin dispatch
- Crash recovery
- File corruption detection
- Automatic retries
- File merging
- Incorrect checksum rejection
- Signal handling
- Multiple file downloading
- Temporary segment cleanup
- Download history management

---

## 📊 Performance Analysis

The project includes experimental comparisons to evaluate the efficiency of different algorithms.

| Experiment | Independent Variable | Performance Metric |
|------------|----------------------|--------------------|
| File Segmentation | Number of segments | Download completion time |
| Scheduling | Number of download jobs | Average waiting time and throughput |
| Cache Management | Cache capacity | Number of cache misses |
| Crash Recovery | Checkpoint interval | Recovery time and repeated data |

Run the performance experiments using:

```bash
python3 tests/experiments.py
```

Generated graphs and CSV files are stored in the `graphs/` directory.

### Experiment 1 — File Segmentation

Compares download completion times using 1, 2, 4 and 8 segments.

### Experiment 2 — Scheduling Algorithms

Compares FCFS and Round Robin scheduling based on waiting time and throughput.

### Experiment 3 — Cache Replacement

Compares FIFO and LRU algorithms using different cache capacities.

### Experiment 4 — Crash Recovery

Evaluates the effect of different checkpoint intervals on recovery performance.

Performance results may vary depending on the hardware, operating system, workload and network conditions.

---

## 🧩 xv6 Kernel Implementation

The project includes three custom xv6 system calls to demonstrate kernel-level Operating System concepts.

| Team Member | System Call | Purpose |
|-------------|-------------|---------|
| Tayyab Mehmood | accountseg(bytes, status) | Records segment completion and failure statistics |
| Zaib Saadat | setdlweight(pid, weight) | Configures process scheduling weights |
| Zara Khalid | recordverify(result) | Records verification success and failure statistics |

### Install xv6 Dependencies

```bash
bash setup-ubuntu.sh --xv6
```

### Verify Kernel Patches

```bash
bash tests/patches.sh
```

### Build and Launch xv6

```bash
bash tests/patches.sh --boot
```

### Run Individual System Call Tests

Enter the following commands inside the xv6 shell.

**Tayyab's Test**

```bash
segtest
```

**Zaib's Test**

```bash
weighttest
```

**Zara's Test**

```bash
verifytest
```

To exit QEMU, press `Ctrl + A`, release the keys and then press `X`.

The xv6 implementation is a separate kernel-level demonstration associated with the desktop application's Operating System concepts.

---

## 💾 Crash Recovery Mechanism

The checkpoint-based recovery mechanism follows these steps:

1. Periodically save download information.
2. Record completed segments and their fingerprints.
3. Preserve available temporary segment files.
4. Detect saved download sessions during application startup.
5. Validate previously completed segments.
6. Reuse valid segments.
7. Download missing or corrupted segments.
8. Merge and verify the completed file.

This mechanism reduces unnecessary network usage and helps preserve download progress after unexpected interruptions.

---

## 📁 Download Storage

By default, downloaded files and temporary segments are stored in the following directories.

```text
Downloads/
└── Relay/
    ├── Files/
    ├── Segments/
    └── .runtime-v2/
```

| Directory | Purpose |
|-----------|---------|
| Files | Stores successfully completed downloads |
| Segments | Stores temporary downloadable pieces |
| .runtime-v2 | Stores application state and recovery information |

Temporary segments are removed after successful verification and completion.

---

## 📄 Supported File Types

The application supports downloading files through accessible direct HTTP and HTTPS links.

| Category | Examples |
|----------|----------|
| Documents | PDF, DOCX, TXT, PPTX |
| Images | JPG, PNG, WEBP, GIF |
| Videos | MP4, MKV, AVI |
| Audio | MP3, WAV, OGG |
| Archives | ZIP, RAR, 7Z |
| Software | DEB, EXE, APK |
| Data Files | CSV, JSON, BIN |

Opening downloaded files requires a compatible application installed on the operating system.

---

## ⚠️ Current Limitations

- Requires accessible direct HTTP or HTTPS download links.
- Segmented downloading depends on server support for byte-range requests.
- Streaming websites such as YouTube require additional extraction functionality.
- Supports a maximum of 32 queue entries.
- Supports up to 8 segments per file.
- Supports up to 4 simultaneous workers per file.
- Recovery depends on available checkpoints and valid saved segments.
- Complete source-file authenticity verification requires a trusted expected SHA-256 digest.

---

## 🔮 Future Improvements

- Browser integration.
- Drag-and-drop download links.
- Priority-based scheduling.
- Scheduled downloading.
- Download categories and automatic file organization.
- Configurable simultaneous download limits.
- Cloud storage integration.
- Cross-platform desktop support.
- Advanced download performance analytics.

---

## 🎓 Learning Outcomes

Through this project, the team demonstrates the practical application of:

- Process creation and management.
- Concurrent programming.
- Inter-process communication.
- Thread synchronization.
- Resource allocation.
- CPU and download scheduling.
- Cache replacement algorithms.
- Signal handling.
- File system management.
- Fault tolerance and crash recovery.
- Operating system kernel modification.
- Graphical user interface development.

---

## 🔗 Repository

**GitHub Repository:**  
https://github.com/Zaib-Saadat/OS-Download-Manager

### Contributors

- [Tayyab Mehmood](https://github.com/Tayyab-mehmood)
- [Zaib Saadat](https://github.com/Zaib-Saadat)
- [Zara Khalid](https://github.com/Zara123-dev)

---

<p align="center">
  <strong>Relay Download Manager</strong><br>
  Operating Systems Semester Project<br>
  Developed by Tayyab Mehmood, Zaib Saadat and Zara Khalid
</p>
