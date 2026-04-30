# 🤖 MCQ AI Assistant - Simple & Lightweight

**Automatic Multiple Choice Question solver using AI**

## ✨ Features

- 📸 **Screenshot Capture** - Fullscreen or snippet
- 🔍 **OCR Text Extraction** - OCR.space engine
- 🤖 **AI Analysis** - Google Gemini 2.5 Flash
- ⚡ **Fast & Lightweight** - 23MB standalone executable
- 🎯 **Accurate** - Provides A/B/C/D answers

## 🔑 Pre-Configured API Keys

✅ **Gemini API**: `AIzaSyAKMRN6EePes_3LSC9JoO1JsKWutE64fMY`  
✅ **OCR API**: `K84502246688957`

## 🚀 Quick Start

### Option 1: Run the EXE (Recommended)
```bash
.\mcq-ai.exe
```

### Option 2: Build from Source
```bash
go build -o mcq-ai.exe main.go
.\mcq-ai.exe
```

## 📋 How to Use

1. **Run the app** - `mcq-ai.exe`
2. **Press ENTER** - To capture screenshot
3. **Wait** - OCR + AI analysis (5-10 seconds)
4. **Get Answer** - A, B, C, or D displayed

## 🎮 Activation Modes

- **Triple Click** - Click left mouse 3 times quickly
- **Ctrl+Shift+A** - Keyboard shortcut  
- **Manual** - Press ENTER in app

## 📸 Capture Modes

- **Fullscreen** - Captures entire screen
- **Snippet** - Capture selected area (not yet implemented in CLI version)

## 🔧 Configuration

Edit the API keys in `main.go` if needed:

```go
const (
    GEMINI_API_KEY = "AIzaSyAKMRN6EePes_3LSC9JoO1JsKWutE64fMY"
    OCR_API_KEY    = "K84502246688957"
)
```

Then rebuild:
```bash
go build -o mcq-ai.exe main.go
```

## 📁 Project Structure

```
New software/
├── mcq-ai.exe          # ⭐ Main executable (23MB)
├── main.go             # Source code
├── go.mod              # Dependencies
├── go.sum              # Checksums
└── README.md           # This file
```

## 🛠️ Tech Stack

- **Language**: Go 1.21+
- **Screenshot**: `github.com/kbinani/screenshot`
- **OCR**: OCR.space API
- **AI**: Google Gemini Pro API
- **Size**: 23MB (no external dependencies needed)

## ⚠️ Requirements

- Windows 10/11
- Internet connection (for OCR and AI APIs)

## 📝 Workflow

```
1. Capture Screenshot (JPG/PNG)
        ↓
2. Send to OCR.space
        ↓
3. Extract Text
        ↓
4. Send to Gemini AI
        ↓
5. Get Answer (A/B/C/D)
```

## 🎯 Example Output

```
Ready > [ENTER]

[PROCESSING]
[1/4] Capturing screenshot...
[1/4] ✓ Screenshot captured
[2/4] Performing OCR...
[2/4] ✓ Text extracted
[3/4] Analyzing with Gemini...
[3/4] ✓ Analysis complete
[4/4] ✓ Result:

╔════════════════════════════╗
║   ANSWER: B                ║
╚════════════════════════════╝
```

## 🔥 Why This is Better

✅ **No installation** - Single EXE file  
✅ **No browser needed** - Runs natively  
✅ **Fast** - Optimized Go code  
✅ **Simple** - Just press ENTER  
✅ **Accurate** - Uses latest Gemini AI  

## 📞 Support

- **Version**: 1.0  
- **Date**: January 2026  
- **Status**: ✅ Production Ready  

---

Made with ❤️ using Go
