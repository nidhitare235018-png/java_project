# 🏥 Advanced Hospital Billing System & Records
**A full C-language HTTP server with a polished web UI**

---

## 📁 Project Structure

```
hospital_billing/
├── src/
│   └── server.c          ← Main C server (all logic here)
├── web/
│   └── index.html        ← Web UI (served by C server)
├── data/                 ← Auto-created: persistent .dat files saved here
│   ├── patients.dat
│   ├── bills.dat
│   └── counters.dat
├── .vscode/
│   ├── tasks.json        ← Build/run tasks
│   ├── launch.json       ← Debug config
│   └── c_cpp_properties.json
├── build.sh              ← Linux/macOS build script
├── build_windows.bat     ← Windows build script
└── README.md
```

---

## 🚀 How to Run in VS Code

### Step 1 — Install Prerequisites

#### Windows
1. Install **MinGW-w64** (provides `gcc`):
   - Download from: https://www.mingw-w64.org/ OR use https://www.msys2.org/
   - Add `C:\mingw64\bin` to your Windows PATH environment variable
   - Verify: open CMD and type `gcc --version`

2. Install **VS Code**: https://code.visualstudio.com/

3. Install VS Code extensions:
   - **C/C++** by Microsoft (ms-vscode.cpptools)
   - **C/C++ Extension Pack** (optional but recommended)

#### Linux (Ubuntu/Debian)
```bash
sudo apt update && sudo apt install gcc build-essential
```

#### macOS
```bash
xcode-select --install
```

---

### Step 2 — Open Project in VS Code

1. Launch VS Code
2. Go to **File → Open Folder**
3. Select the `hospital_billing` folder
4. You should see the full project in the Explorer sidebar

---

### Step 3 — Build the Server

#### Method A: Using VS Code Tasks (Recommended)
1. Press `Ctrl+Shift+B` (Windows/Linux) or `Cmd+Shift+B` (Mac)
2. Select **"Build Hospital Server (Windows)"** or **"Build Hospital Server (Linux/Mac)"**
3. Watch the Terminal panel — you should see no errors

#### Method B: Using the Terminal in VS Code
1. Press `` Ctrl+` `` to open the integrated terminal
2. Make sure you're in the project folder

**Windows:**
```cmd
mkdir data
gcc src/server.c -o hospital_server.exe -lws2_32 -Wall -O2
```

**Linux/macOS:**
```bash
mkdir -p data
gcc src/server.c -o hospital_server -Wall -O2
chmod +x hospital_server
```

---

### Step 4 — Run the Server

**Windows:**
```cmd
hospital_server.exe
```

**Linux/macOS:**
```bash
./hospital_server
```

You should see:
```
================================================
  ADVANCED HOSPITAL BILLING SYSTEM AND RECORDS
================================================
[LOAD] 0 patients loaded.
[LOAD] 0 bills loaded.
[SERVER] Running at http://localhost:8080
[SERVER] Access from LAN: http://<your-ip>:8080
[SERVER] Press Ctrl+C to stop
```

---

### Step 5 — Open the Web UI

Open your browser and go to:
```
http://localhost:8080
```

To access from **another device on your network** (phone, tablet, another PC):
1. Find your computer's local IP:
   - Windows: `ipconfig` → look for IPv4 Address (e.g., 192.168.1.5)
   - Linux/Mac: `ifconfig` or `ip addr`
2. On the other device, open: `http://192.168.1.5:8080`

---

## 💾 Data Persistence

All data is **automatically saved** to binary files in the `data/` folder:
- `data/patients.dat` — All patient records
- `data/bills.dat` — All billing records  
- `data/counters.dat` — ID counters (so IDs never reset)

Every time you add/edit/delete a patient or bill, the files are saved immediately.
When you restart the server, all your data is loaded back automatically.

**Do NOT delete the `data/` folder** if you want to keep your records!

---

## 🌐 Features

| Feature | Description |
|---------|-------------|
| 📊 Dashboard | Live stats: patients, revenue, pending balance |
| 🧑‍⚕️ Patient Records | Add, edit, delete patients with full medical details |
| 🧾 Billing | Create bills with itemized charges (consultation, room, medicine, etc.) |
| 📄 Invoice Generator | Generate and print professional invoices |
| 💾 Auto-save | Every entry saved to disk instantly |
| 🌐 LAN Access | Anyone on your local network can open the UI |
| 🔍 Search | Filter patients and bills by name or ID |

---

## 🛠️ Troubleshooting

| Problem | Solution |
|---------|----------|
| `gcc: command not found` | Install MinGW (Windows) or `sudo apt install gcc` (Linux) |
| `Bind failed on port 8080` | Port is in use. Kill existing server or change PORT in server.c |
| `Cannot open data/patients.dat` | Run `mkdir data` in the project folder first |
| Page not loading | Make sure server is running and browser shows `http://localhost:8080` (not https) |
| Windows Defender alert | Click "Allow access" — this is a local server, not a threat |

---

## 🔧 Changing the Port

Open `src/server.c`, find line:
```c
#define PORT 8080
```
Change `8080` to any available port (e.g., `9000`), then rebuild.

---

## 📚 Technical Details

- **Language:** Pure C (C99 standard)
- **Networking:** Raw BSD sockets (Winsock on Windows)
- **Storage:** Binary file I/O with `fread`/`fwrite`
- **Protocol:** HTTP/1.1 (GET, POST, PUT, DELETE)
- **Frontend:** Vanilla HTML/CSS/JS (no framework needed)
- **Dependencies:** None (only standard C library + OS sockets)
