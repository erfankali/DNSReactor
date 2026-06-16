# ⚡ DNS Reactor

A lightweight Windows DNS management tool built with pure C (WinAPI).

---

## 🧠 Overview

DNS Reactor is a simple and fast GUI utility for Windows that allows you to:

- ⚡ Switch between custom DNS profiles instantly
- ➕ Add new DNS entries
- 🗑️ Delete existing DNS profiles
- 🔄 Reset DNS settings back to system default

Designed for speed, minimalism, and offline use — with no external dependencies.

---

## ✨ Features

- Pure C (WinAPI) implementation
- Lightweight and fast execution
- Simple graphical interface
- Local DNS storage in text file
- Administrator-mode DNS control
- One-click DNS switching

---

## 📁 DNS File Format

The application uses a simple CSV-style format: Name,PrimaryDNS,SecondaryDNS


### Example: Cloudflare,1.1.1.1,1.0.0.1

---

## 📖 User Instructions

### 🚀 Getting Started

- 📦 Download the latest release or build the project from source
- 🛡️ Run the application as Administrator (required for DNS changes)
- 🪟 The main window will display your saved DNS profiles

---

### ⚡ Using the App

#### ➕ Add DNS
- Click on "Add DNS"
- Enter:
  - 🏷️ Name (e.g. Cloudflare)
  - 🌐 Primary DNS
  - 🌐 Secondary DNS
- 💾 Click Save

---

#### 🌐 Apply DNS
- 🖱️ Click on any DNS profile in the list
- ⚡ DNS will be applied instantly to your active network interface

---

#### 🔄 Reset DNS
- Click "Reset DNS"
- ♻️ Restores system default DNS settings

---

#### 🗑️ Delete DNS
- Click the Delete button next to a profile
- ❗ Confirm deletion when prompted

---

## ⚠️ Important Notes

- 🛡️ Must be run as Administrator
- 🌍 DNS changes affect system-wide network settings
- 💾 DNS profiles are stored locally in `dns_list.txt`
- ❌ No internet connection required

---

## 💡 Tips

- ⚡ Cloudflare & Quad9 recommended for speed and security
- 🚫 Anti-filter DNS useful depending on region
- 📁 Keep multiple profiles (gaming / browsing / security)

---

## 🛠️ Build Instructions (MinGW)

```bash
gcc src/main.c -o dns_reactor.exe -mwindows

