# Cheeting Tools ALL 🚀

A comprehensive, multi-tiered ecosystem designed for MCQ solving and automation using Gemini AI. This repository consolidates native desktop tools, browser extensions, and a managed backend system into a single workspace.

## 🏗 Project Architecture

This ecosystem is divided into three main tiers, each offering different methods for question capture and interaction:

### 1. 🖥️ Native Desktop Tier (`c++ and py`)
Designed for non-browser applications (PDFs, desktop apps, etc.) using OCR.
*   **C++ MCQ-Native:** A high-performance Windows application that uses Win32 APIs for screen capture and OCR. It communicates directly with Google's AI APIs using raw HTTP requests.
*   **Python MCQ-Solver:** A utility that uses triple-click detection to trigger capture and processing.
*   **Features:** Screen sniping, background OCR processing, and overlay results.

### 2. 🌐 Standalone Browser Tier (`only extention`)
A lightweight Chrome extension that works independently of a backend.
*   **Mechanism:** Uses the Gemini SDK directly within the extension.
*   **Features:** Direct image capture of browser tabs, direct communication with Gemini Vision API, and inline answer display.

### 3. ☁️ Managed Enterprise Tier (`with server`)
The most robust version, featuring a centralized backend for automation and persistence.
*   **mcq-server (Node.js/Express):** A Vercel-ready backend that centralizes API key management.
    *   **MultiKeyManager:** Implements sophisticated tiered key pooling and failover logic to bypass rate limits.
    *   **Supabase Integration:** Syncs device logs, request history, and images to a Supabase database.
*   **Managed Extension (extention 2):** Connects to the server.
    *   **"The Hand" (Auto-Click):** Sophisticated content scripts (`content.js`) that can automatically detect, click, and confirm answers on specific web platforms based on AI results.

---

## 🛠 Setup & Installation

### Backend (Managed Tier)
1. Navigate to `with server/mcq-server`.
2. Install dependencies: `npm install`.
3. Set up environment variables in a `.env` file:
   ```env
   SUPABASE_URL=your_url
   SUPABASE_KEY=your_key
   GEMINI_KEYS=key1,key2,key3
   ```
4. Run locally: `npm start` or deploy to Vercel.

### Extensions
1. Open Chrome and go to `chrome://extensions/`.
2. Enable "Developer mode".
3. Click "Load unpacked" and select either `only extention` or `with server/extention 2`.

---

## 🔒 Security Note
**All hardcoded secrets have been removed.** 
*   Supabase and Gemini keys must be provided via environment variables.
*   Native tools require a `settings.json` or equivalent configuration to store keys locally (ignored by Git).

## 📄 License
Internal/Private use. Please handle AI API keys responsibly to avoid unexpected costs or account suspension.
