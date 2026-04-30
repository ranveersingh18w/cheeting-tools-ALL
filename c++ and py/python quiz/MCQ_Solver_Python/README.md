# MCQ Solver - Python Desktop Application

A standalone Windows desktop application that captures screen regions and solves Multiple Choice Questions using Google Gemini AI.

## Features

✅ **Global Triple-Click Detection** - Trigger snippet mode from anywhere on your screen  
✅ **Screen Region Capture** - Click and drag to select any portion of your screen  
✅ **OCR Text Extraction** - Automatically extracts text from captured images  
✅ **AI-Powered MCQ Solving** - Uses Google Gemini 2.5 Flash to analyze and solve questions  
✅ **Floating Answer Display** - Shows the answer in a beautiful overlay near your cursor  
✅ **Settings GUI** - Easy API key management with secure storage  
✅ **F9 Toggle** - Enable/disable scanning on the fly  
✅ **ESC Cancellation** - Cancel any operation at any stage  
✅ **Single Instance** - Only one app instance runs; reopening shows existing window  

## Installation

### Option 1: Run from Source

1. **Install Python 3.8+** from [python.org](https://www.python.org/downloads/)

2. **Install dependencies:**
```bash
pip install -r requirements.txt
```

3. **Run the application:**
```bash
python main.py
```

### Option 2: Use Pre-built EXE

1. **Download** the latest `MCQ_Solver.exe` from the dist folder
2. **Double-click** to run - no installation needed!
3. **Note:** Only one instance can run at a time. If you try to open it again, the existing window will appear.

### Option 3: Build Standalone EXE

See [BUILD_GUIDE.md](BUILD_GUIDE.md) for detailed build instructions.

## Usage

1. **Launch the application** - A settings window will appear
2. **Enter your Gemini API Key** - Get one free from [Google AI Studio](https://aistudio.google.com/app/apikey)
3. **Click "Save Settings"**
4. **Triple-click anywhere on screen** - A transparent overlay appears
6. **Click and drag** to select the MCQ region
7. **Wait 2-3 seconds** - The answer appears in a floating green box!

## How It Works

```
Triple Click → Screen Capture → OCR (Text Extraction) → Gemini AI Analysis → Answer Display
```

1. **pynput** listens for triple-clicks globally
2. **tkinter** creates a transparent fullscreen overlay
3. **mss** captures the selected screen region super fast
4. **OCR.space API** extracts text from the image
5. **Google Gemini API** analyzes the question and returns A/B/C/D
6. **tkinter overlay** displays the answer for 4 seconds

## Project Structure

```
MCQ_Solver_Python/
│
├── main.py              # Main application code
├── requirements.txt     # Python dependencies
├── settings.json        # API key storage (auto-generated)
└── README.md           # This file
```

## Building the EXE - Detailed Steps

### Method 1: Simple One-File EXE
```bash
pyinstaller --onefile --windowed --name "MCQ_Solver" main.py
```

### Method 2: Advanced Build with Icon
```bash
pyinstaller --onefile --windowed --name "MCQ_Solver" --icon=icon.ico --add-data "settings.json;." main.py
```

### Method 3: Using Spec File (Recommended)
```bash
# First, generate a spec file
pyinstaller --onefile --windowed main.py

# Edit MCQ_Solver.spec and rebuild
pyinstaller MCQ_Solver.spec
```

**Your executable will be in:** `dist/MCQ_Solver.exe`

## Configuration

The app stores settings in `settings.json`:
```json
{
  "gemini_api_key": "YOUR_API_KEY_HERE"
}
```

## API Keys

### Gemini API Key (Required)
- Get it free: https://aistudio.google.com/app/apikey
- Free tier: 60 requests per minute
- No credit card needed

### OCR.space API (Pre-configured)
- Already included in the code
- Free tier: 25,000 requests/month
- You can replace with your own key if needed

## Troubleshooting

**Issue:** Triple-click not working  
**Solution:** Run the app as Administrator

**Issue:** "No API Key" error  
**Solution:** Open settings, enter your Gemini API key, and save

**Issue:** OCR not extracting text  
**Solution:** Make sure the text is clear and readable in the screenshot

**Issue:** Gemini returns wrong answer  
**Solution:** The question might be unclear or cut off. Try capturing more context

## System Requirements

- Windows 10/11
- Python 3.8 or higher
- 4GB RAM minimum
- Internet connection (for API calls)

## Dependencies

- **tkinter** - GUI (comes with Python)
- **Pillow** - Image processing
- **mss** - Fast screenshot capture
- **pynput** - Global input listening
- **requests** - HTTP API calls
- **PyInstaller** - EXE builder

## Advanced Customization

### Change Answer Display Duration
In `main.py`, line 245:
```python
self.root.after(4000, self.close)  # Change 4000 to milliseconds you want
```

### Change Triple-Click Threshold
In `main.py`, line 22:
```python
TRIPLE_CLICK_THRESHOLD = 0.5  # Change to 0.3 for faster, 0.7 for slower
```

### Use Different Gemini Model
In `main.py`, line 341:
```python
url = f"https://generativelanguage.googleapis.com/v1beta/models/gemini-2.0-flash-exp:generateContent?key={api_key}"
# Change model name here
```

## License

This project is free to use and modify for personal and educational purposes.

## Support

For issues or questions, open an issue on GitHub or contact the developer.

---

**Made with ❤️ for students everywhere!**
