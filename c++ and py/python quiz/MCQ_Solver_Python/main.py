"""
MCQ Solver - Desktop Application
A standalone Windows application that captures screen regions and solves MCQs using Gemini AI
"""

import tkinter as tk
from tkinter import messagebox, ttk
import threading
import json
import os
import base64
import time
import sys
from io import BytesIO
from pynput import mouse, keyboard
from pynput.mouse import Button, Controller as MouseController
from PIL import Image, ImageGrab, ImageDraw, ImageFont
import mss
import requests
import socket

# Single instance lock
LOCK_FILE = "mcq_solver.lock"
LOCK_PORT = 19876  # Unique port for this app

# Global Variables
settings_file = "settings.json"
api_key = ""
triple_click_count = 0
triple_click_timer = None
last_click_time = 0
TRIPLE_CLICK_THRESHOLD = 0.5  # seconds
snippet_mode_active = False
scanning_enabled = True  # Toggle for triple-click detection
process_cancelled = False  # Flag to cancel ongoing process
mouse_controller = MouseController()
settings_window_instance = None  # Global reference to settings window

# Answer display settings (from UI)
answer_duration = 2  # seconds
answer_position = "middle-left"  # Position of answer overlay


class SettingsWindow:
    """GUI Window for managing API key settings"""
    
    def __init__(self):
        self.window = tk.Tk()
        self.window.title("MCQ Solver - Settings")
        self.window.geometry("550x500")
        self.window.resizable(False, False)
        
        # Center window
        self.center_window()
        
        # Create UI
        self.create_widgets()
        
        # Load existing settings
        self.load_settings()
        
        # Start keyboard listener for global hotkey
        self.start_keyboard_listener()
        
    def center_window(self):
        """Center the window on screen"""
        self.window.update_idletasks()
        width = self.window.winfo_width()
        height = self.window.winfo_height()
        x = (self.window.winfo_screenwidth() // 2) - (width // 2)
        y = (self.window.winfo_screenheight() // 2) - (height // 2)
        self.window.geometry(f'{width}x{height}+{x}+{y}')
        
    def create_widgets(self):
        """Create all UI elements"""
        # Title
        title_label = tk.Label(
            self.window, 
            text="MCQ Solver Settings", 
            font=("Arial", 16, "bold"),
            fg="#2c3e50"
        )
        title_label.pack(pady=15)
        
        # Scanning Status Indicator
        self.status_frame = tk.Frame(self.window, bg="#27ae60", bd=2, relief="solid")
        self.status_frame.pack(pady=10, padx=30, fill="x")
        
        self.scanning_label = tk.Label(
            self.status_frame,
            text="🟢 SCANNING ENABLED (F9 to toggle)",
            font=("Arial", 11, "bold"),
            fg="white",
            bg="#27ae60",
            pady=8
        )
        self.scanning_label.pack()
        
        # Instructions
        instructions = tk.Label(
            self.window,
            text="Press F9 to enable/disable | Triple-click to capture | ESC to cancel",
            font=("Arial", 9),
            fg="#7f8c8d"
        )
        instructions.pack(pady=5)
        
        # API Key Frame
        api_frame = tk.Frame(self.window)
        api_frame.pack(pady=15, padx=30, fill="x")
        
        api_label = tk.Label(api_frame, text="Gemini API Key:", font=("Arial", 10))
        api_label.pack(anchor="w", pady=3)
        
        self.api_entry = tk.Entry(api_frame, width=50, show="*", font=("Arial", 9))
        self.api_entry.pack(pady=3, fill="x")
        
        # Show/Hide API Key
        self.show_key_var = tk.BooleanVar()
        show_check = tk.Checkbutton(
            api_frame,
            text="Show API Key",
            variable=self.show_key_var,
            command=self.toggle_key_visibility,
            font=("Arial", 9)
        )
        show_check.pack(anchor="w", pady=3)
        
        # Answer Display Settings Frame
        display_frame = tk.LabelFrame(self.window, text="Answer Display Settings", font=("Arial", 10, "bold"), padx=10, pady=10)
        display_frame.pack(pady=15, padx=30, fill="x")
        
        # Duration Setting
        duration_frame = tk.Frame(display_frame)
        duration_frame.pack(fill="x", pady=5)
        
        tk.Label(duration_frame, text="Display Duration (seconds):", font=("Arial", 9)).pack(side="left")
        self.duration_var = tk.StringVar(value="2")
        duration_spin = tk.Spinbox(
            duration_frame,
            from_=1,
            to=10,
            textvariable=self.duration_var,
            width=5,
            font=("Arial", 9)
        )
        duration_spin.pack(side="left", padx=10)
        
        # Position Setting
        position_frame = tk.Frame(display_frame)
        position_frame.pack(fill="x", pady=5)
        
        tk.Label(position_frame, text="Answer Position:", font=("Arial", 9)).pack(side="left")
        self.position_var = tk.StringVar(value="middle-left")
        positions = ["middle-left", "middle-center", "middle-right", "top-left", "top-right", "bottom-left", "bottom-right"]
        position_dropdown = ttk.Combobox(
            position_frame,
            textvariable=self.position_var,
            values=positions,
            state="readonly",
            width=15,
            font=("Arial", 9)
        )
        position_dropdown.pack(side="left", padx=10)
        
        # Buttons Frame
        button_frame = tk.Frame(self.window)
        button_frame.pack(pady=15)
        
        save_btn = tk.Button(
            button_frame,
            text="Save Settings",
            command=self.save_settings,
            bg="#27ae60",
            fg="white",
            font=("Arial", 10, "bold"),
            padx=15,
            pady=8,
            cursor="hand2"
        )
        save_btn.pack(side="left", padx=8)
        
        minimize_btn = tk.Button(
            button_frame,
            text="Minimize to Tray",
            command=self.minimize_window,
            bg="#3498db",
            fg="white",
            font=("Arial", 10, "bold"),
            padx=15,
            pady=8,
            cursor="hand2"
        )
        minimize_btn.pack(side="left", padx=8)
        
        # Status Label
        self.status_label = tk.Label(
            self.window,
            text="Status: Ready to scan...",
            font=("Arial", 9),
            fg="#16a085"
        )
        self.status_label.pack(pady=8)
        
    def toggle_key_visibility(self):
        """Toggle API key visibility"""
        if self.show_key_var.get():
            self.api_entry.config(show="")
        else:
            self.api_entry.config(show="*")
            
    def load_settings(self):
        """Load settings from JSON file"""
        global api_key, answer_duration, answer_position
        try:
            if os.path.exists(settings_file):
                with open(settings_file, 'r') as f:
                    data = json.load(f)
                    api_key = data.get('gemini_api_key', '')
                    answer_duration = data.get('answer_duration', 2)
                    answer_position = data.get('answer_position', 'middle-left')
                    
                    self.api_entry.insert(0, api_key)
                    self.duration_var.set(str(answer_duration))
                    self.position_var.set(answer_position)
        except Exception as e:
            print(f"Error loading settings: {e}")
            
    def save_settings(self):
        """Save settings to JSON file"""
        global api_key, answer_duration, answer_position
        api_key = self.api_entry.get().strip()
        
        if not api_key:
            messagebox.showwarning("Warning", "Please enter a valid API key!")
            return
        
        try:
            answer_duration = int(self.duration_var.get())
            answer_position = self.position_var.get()
            
            with open(settings_file, 'w') as f:
                json.dump({
                    'gemini_api_key': api_key,
                    'answer_duration': answer_duration,
                    'answer_position': answer_position
                }, f)
            messagebox.showinfo("Success", "Settings saved successfully!")
            self.status_label.config(text="Status: Settings saved! Ready to scan.", fg="#16a085")
        except Exception as e:
            messagebox.showerror("Error", f"Failed to save settings: {e}")
            
    def minimize_window(self):
        """Minimize window to tray"""
        self.window.withdraw()
        self.status_label.config(text="Status: Running in background...", fg="#16a085")
        
    def start_keyboard_listener(self):
        """Start global keyboard listener for F9 toggle and ESC cancel"""
        def on_press(key):
            global scanning_enabled, process_cancelled, snippet_mode_active
            try:
                # F9 to toggle scanning
                if key == keyboard.Key.f9:
                    scanning_enabled = not scanning_enabled
                    self.update_scanning_status()
                    
                # ESC to cancel process (only during background processing, not during snippet selection)
                # The snippet overlay handles its own ESC
                elif key == keyboard.Key.esc:
                    # Only trigger if we're in snippet_mode but NOT in the selection phase
                    # We'll let process_captured_region handle ESC during processing
                    pass  # ESC handled by overlay during selection, by process checks during processing
                    
            except AttributeError:
                pass
        
        listener = keyboard.Listener(on_press=on_press)
        listener.daemon = True
        listener.start()
        print("✓ Keyboard listener started (F9=toggle, ESC=cancel)")
        
    def update_scanning_status(self):
        """Update the scanning status indicator"""
        global scanning_enabled
        
        # Show window briefly if it's hidden when F9 is pressed
        was_withdrawn = self.window.state() == 'withdrawn'
        if was_withdrawn:
            self.window.deiconify()
            self.window.lift()
            self.window.focus_force()
        
        if scanning_enabled:
            self.status_frame.config(bg="#27ae60")
            self.scanning_label.config(
                text="🟢 SCANNING ENABLED (F9 to toggle)",
                bg="#27ae60"
            )
            print("✓ Triple-click scanning ENABLED")
        else:
            self.status_frame.config(bg="#e74c3c")
            self.scanning_label.config(
                text="🔴 SCANNING DISABLED (F9 to toggle)",
                bg="#e74c3c"
            )
            print("⚠️ Triple-click scanning DISABLED")
        
        # Flash the window briefly to show status change
        self.window.attributes('-topmost', True)
        self.window.after(100, lambda: self.window.attributes('-topmost', False))

        
    def run(self):
        """Start the GUI"""
        self.window.mainloop()


class SnippetTool:
    """Full-screen transparent overlay for region selection"""
    
    def __init__(self):
        try:
            print("   Initializing snippet overlay...")
            self.root = tk.Tk()
            self.root.attributes('-fullscreen', True)
            self.root.attributes('-alpha', 0.3)
            self.root.attributes('-topmost', True)
            self.root.config(cursor="cross")
            
            self.canvas = tk.Canvas(
                self.root,
                bg='black',
                highlightthickness=0
            )
            self.canvas.pack(fill='both', expand=True)
            
            self.start_x = None
            self.start_y = None
            self.rect = None
            self.selected_region = None
            
            # Bind mouse events
            self.canvas.bind('<ButtonPress-1>', self.on_press)
            self.canvas.bind('<B1-Motion>', self.on_drag)
            self.canvas.bind('<ButtonRelease-1>', self.on_release)
            
            # ESC to cancel
            self.root.bind('<Escape>', lambda e: self.cancel())
            
            print("   ✓ Snippet overlay initialized")
            print("   Instructions: Click and drag to select region, ESC to cancel")
            
        except Exception as e:
            print(f"❌ Error initializing SnippetTool: {e}")
            import traceback
            traceback.print_exc()
        
    def on_press(self, event):
        """Handle mouse press"""
        try:
            self.start_x = event.x
            self.start_y = event.y
            print(f"   Mouse press at ({self.start_x}, {self.start_y})")
            self.rect = self.canvas.create_rectangle(
                self.start_x, self.start_y, self.start_x, self.start_y,
                outline='red', width=2
            )
        except Exception as e:
            print(f"❌ Error in on_press: {e}")
            import traceback
            traceback.print_exc()
        
    def on_drag(self, event):
        """Handle mouse drag"""
        try:
            if self.rect:
                self.canvas.coords(self.rect, self.start_x, self.start_y, event.x, event.y)
        except Exception as e:
            print(f"❌ Error in on_drag: {e}")
            import traceback
            traceback.print_exc()
            
    def on_release(self, event):
        """Handle mouse release and capture region"""
        try:
            if self.rect:
                end_x, end_y = event.x, event.y
                
                # Normalize coordinates
                x1 = min(self.start_x, end_x)
                y1 = min(self.start_y, end_y)
                x2 = max(self.start_x, end_x)
                y2 = max(self.start_y, end_y)
                
                # Store region
                self.selected_region = (x1, y1, x2, y2)
                print(f"✓ Selection complete: {self.selected_region}")
                
                # Close overlay IMMEDIATELY - withdraw first, then quit mainloop
                self.root.withdraw()
                self.root.after(10, self.root.quit)  # Reduced to 10ms for faster response
                
        except Exception as e:
            print(f"❌ Error in on_release: {e}")
            import traceback
            traceback.print_exc()
            self.cancel()
            
    def cancel(self):
        """Cancel selection"""
        try:
            print("   ⚠️ Selection cancelled by user (ESC pressed)")
            self.selected_region = None
            self.root.withdraw()
            self.root.after(10, self.root.quit)  # Reduced to 10ms for faster response
        except Exception as e:
            print(f"❌ Error in cancel: {e}")
            import traceback
            traceback.print_exc()
        
    def get_selection(self):
        """Run the snippet tool and return selected region"""
        try:
            print("✓ Overlay window created, waiting for selection...")
            self.root.mainloop()
            print(f"✓ Overlay mainloop exited")
            
            # Now destroy the window
            try:
                self.root.destroy()
                print(f"✓ Overlay window destroyed")
            except:
                pass
            
            # Small delay to ensure window is fully closed and mouse is responsive
            time.sleep(0.05)  # 50ms delay - enough to free up the mouse
                
            print(f"✓ Returning region: {self.selected_region}")
            return self.selected_region
            
        except Exception as e:
            print(f"❌ Error in get_selection: {e}")
            import traceback
            traceback.print_exc()
            return None


class AnswerOverlay:
    """Simple red text answer display"""
    
    def __init__(self, answer_text):
        global answer_duration, answer_position
        
        print(f"   Creating answer overlay with text: '{answer_text}'")
        print(f"   Duration: {answer_duration}s, Position: {answer_position}")
        
        self.root = tk.Tk()
        self.root.overrideredirect(True)  # Borderless
        self.root.attributes('-topmost', True)
        self.root.attributes('-alpha', 1.0)  # Fully opaque
        self.root.config(bg='black')  # Transparent background key
        self.root.wm_attributes('-transparentcolor', 'black')  # Make black transparent
        
        # Simple red text label - no background, no border
        answer_label = tk.Label(
            self.root,
            text=answer_text,  # Just the letter: A, B, C, or D
            font=("Arial", 14),  # Small font
            fg="red",  # Red color
            bg="black"  # Transparent
        )
        answer_label.pack()
        
        # Update geometry
        self.root.update_idletasks()
        
        # Position based on user setting
        screen_width = self.root.winfo_screenwidth()
        screen_height = self.root.winfo_screenheight()
        window_width = self.root.winfo_width()
        window_height = self.root.winfo_height()
        
        # Calculate position
        if answer_position == "middle-left":
            x = 20
            y = (screen_height - window_height) // 2
        elif answer_position == "middle-center":
            x = (screen_width - window_width) // 2
            y = (screen_height - window_height) // 2
        elif answer_position == "middle-right":
            x = screen_width - window_width - 20
            y = (screen_height - window_height) // 2
        elif answer_position == "top-left":
            x = 20
            y = 20
        elif answer_position == "top-right":
            x = screen_width - window_width - 20
            y = 20
        elif answer_position == "bottom-left":
            x = 20
            y = screen_height - window_height - 20
        elif answer_position == "bottom-right":
            x = screen_width - window_width - 20
            y = screen_height - window_height - 20
        else:  # default middle-left
            x = 20
            y = (screen_height - window_height) // 2
        
        self.root.geometry(f"+{x}+{y}")
        print(f"   Position: ({x}, {y})")
        
        # Auto-close after duration
        self.root.after(answer_duration * 1000, self.close)
        
    def close(self):
        """Close the overlay"""
        try:
            print("   Closing answer overlay...")
            self.root.destroy()
        except:
            pass
            
    def show(self):
        """Display the overlay"""
        print("   Starting overlay main loop...")
        self.root.mainloop()
        print("   Overlay closed.")


def capture_screen_region(region):
    """Capture specific screen region using mss"""
    try:
        print("   Initializing screen capture...")
        with mss.mss() as sct:
            monitor = {
                "top": region[1],
                "left": region[0],
                "width": region[2] - region[0],
                "height": region[3] - region[1]
            }
            print(f"   Monitor config: {monitor}")
            screenshot = sct.grab(monitor)
            img = Image.frombytes("RGB", screenshot.size, screenshot.bgra, "raw", "BGRX")
            print("   ✓ Screen capture successful")
            return img
    except Exception as e:
        print(f"   ❌ Error capturing screen: {e}")
        import traceback
        traceback.print_exc()
        return None


def image_to_base64(image):
    """Convert PIL Image to base64 string"""
    try:
        buffered = BytesIO()
        image.save(buffered, format="PNG")
        img_str = base64.b64encode(buffered.getvalue()).decode()
        return img_str
    except Exception as e:
        print(f"Error converting image to base64: {e}")
        return None


def extract_text_ocr(image):
    """Extract text from image using OCR.space API"""
    try:
        print("\n" + "="*60)
        print("STEP 1: OCR TEXT EXTRACTION")
        print("="*60)
        
        print("Converting image to base64...")
        base64_image = image_to_base64(image)
        if not base64_image:
            print("❌ Failed to convert image to base64")
            return None
        print("✓ Image converted to base64 successfully")
            
        # OCR.space API endpoint
        url = "https://api.ocr.space/parse/image"
        
        payload = {
            'apikey': 'K87899142388957',  # Free API key
            'base64Image': f'data:image/png;base64,{base64_image}',
            'language': 'eng',
            'isOverlayRequired': False,
            'detectOrientation': True,
            'scale': True,
            'OCREngine': 2
        }
        
        print("Sending request to OCR.space API...")
        response = requests.post(url, data=payload, timeout=30)
        result = response.json()
        
        print(f"OCR API Response Status: {response.status_code}")
        
        if result.get('IsErroredOnProcessing'):
            error_msg = result.get('ErrorMessage', 'Unknown error')
            print(f"❌ OCR Error: {error_msg}")
            return None
            
        parsed_text = result.get('ParsedResults', [{}])[0].get('ParsedText', '')
        
        print("\n✓ OCR EXTRACTION SUCCESSFUL!")
        print("-" * 60)
        print("EXTRACTED TEXT:")
        print("-" * 60)
        print(parsed_text)
        print("-" * 60)
        print(f"Text length: {len(parsed_text)} characters")
        print("="*60 + "\n")
        
        return parsed_text.strip()
        
    except Exception as e:
        print(f"❌ OCR Error: {e}")
        import traceback
        traceback.print_exc()
        return None


def solve_mcq_with_gemini(question_text):
    """Send question to Gemini and get answer"""
    global api_key
    
    print("\n" + "="*60)
    print("STEP 2: GEMINI AI ANALYSIS")
    print("="*60)
    
    if not api_key:
        print("❌ API key not set!")
        print("Please open settings and enter your Gemini API key")
        return "ERROR: No API Key"
    
    print(f"✓ API Key found (length: {len(api_key)})")
        
    try:
        # Use gemini-2.5-flash (same as Chrome extension)
        model_name = "gemini-2.5-flash"
        url = f"https://generativelanguage.googleapis.com/v1beta/models/{model_name}:generateContent?key={api_key}"
        
        print(f"Using model: {model_name}")
        print("Sending request to Gemini API...")
        
        headers = {
            'Content-Type': 'application/json'
        }
        
        # Use the EXACT same prompt as Chrome extension
        prompt = f"""Analyze this multiple choice question step-by-step and provide ONLY the answer letter (A, B, C, or D).

Think through each option carefully, then respond with just one letter.

Question:
{question_text}

Answer (single letter only):"""
        
        payload = {
            "contents": [{
                "parts": [{
                    "text": prompt
                }]
            }]
            # No generationConfig to match extension behavior
        }
        
        print(f"Question length: {len(question_text)} characters")
        
        response = requests.post(url, json=payload, headers=headers, timeout=30)
        
        print(f"Gemini API Response Status: {response.status_code}")
        
        if response.status_code != 200:
            print(f"❌ API Error: {response.status_code}")
            print(f"Response: {response.text}")
            return "ERROR"
        
        result = response.json()
        
        # Extract answer
        answer = result.get('candidates', [{}])[0].get('content', {}).get('parts', [{}])[0].get('text', 'N/A')
        
        print("\n✓ GEMINI RESPONSE RECEIVED!")
        print("-" * 60)
        print(f"Raw Answer: {answer}")
        print("-" * 60)
        
        answer = answer.strip().upper()
        
        # Extract only A, B, C, or D
        final_answer = None
        for char in answer:
            if char in ['A', 'B', 'C', 'D']:
                final_answer = char
                break
        
        if not final_answer:
            final_answer = answer[:10]
        
        print(f"Final Extracted Answer: {final_answer}")
        print("="*60 + "\n")
                
        return final_answer
        
    except Exception as e:
        print(f"❌ Gemini API Error: {e}")
        import traceback
        traceback.print_exc()
        return "ERROR"


def process_snippet():
    """Main workflow: Snippet -> OCR -> Gemini -> Display"""
    global snippet_mode_active, process_cancelled
    
    try:
        print("\n" + "#"*60)
        print("### MCQ SOLVER - PROCESSING STARTED ###")
        print("#"*60)
        print("Starting snippet mode...")
        
        # Disable ESC cancellation during selection
        process_cancelled = False
        
        # Show snippet selection tool (in main thread - fast, no lag)
        print("\n[1/5] Waiting for screen region selection...")
        snippet = SnippetTool()
        region = snippet.get_selection()
        
        if not region:
            print("❌ Selection cancelled by user")
            snippet_mode_active = False
            process_cancelled = False  # Reset flag
            return
            
        print(f"✓ Region selected: {region}")
        print(f"   Top-Left: ({region[0]}, {region[1]})")
        print(f"   Bottom-Right: ({region[2]}, {region[3]})")
        print(f"   Size: {region[2]-region[0]}x{region[3]-region[1]} pixels")
        
        # NOW move heavy processing to background thread
        print("\n⚡ Mouse is now FREE! Processing in background...")
        threading.Thread(target=process_captured_region, args=(region,), daemon=True).start()
        
    except Exception as e:
        print(f"\n❌ CRITICAL ERROR in process_snippet: {e}")
        import traceback
        traceback.print_exc()
        snippet_mode_active = False
        process_cancelled = False


def process_captured_region(region):
    """Process the captured region in background thread (heavy processing)"""
    global snippet_mode_active, process_cancelled
    
    # Start a temporary keyboard listener for ESC during processing
    def on_esc_press(key):
        global process_cancelled
        try:
            if key == keyboard.Key.esc and not process_cancelled:
                process_cancelled = True
                print("\n⚠️ ESC pressed - Cancelling current process...")
        except AttributeError:
            pass
    
    esc_listener = keyboard.Listener(on_press=on_esc_press)
    esc_listener.start()
    
    try:
        # Reset cancellation flag
        process_cancelled = False
        
        # Capture the region
        print("\n[2/5] Capturing screen region...")
        if process_cancelled:
            print("⚠️ Process cancelled by user (ESC)")
            snippet_mode_active = False
            return
            
        image = capture_screen_region(region)
        
        if not image:
            print("❌ Failed to capture image")
            snippet_mode_active = False
            return
            
        print(f"✓ Image captured successfully")
        print(f"   Image size: {image.size[0]}x{image.size[1]} pixels")
        print(f"   Image mode: {image.mode}")
        
        # Extract text
        print("\n[3/5] Extracting text using OCR...")
        if process_cancelled:
            print("⚠️ Process cancelled by user (ESC)")
            snippet_mode_active = False
            return
        text = extract_text_ocr(image)
        if not text:
            print("❌ No text extracted from image")
            print("   Possible reasons:")
            print("   - Image is too small or blurry")
            print("   - No text in the selected region")
            print("   - OCR API error")
            snippet_mode_active = False
            return
            
        # Solve with Gemini
        print("\n[4/5] Analyzing question with Gemini AI...")
        if process_cancelled:
            print("⚠️ Process cancelled by user (ESC)")
            snippet_mode_active = False
            return
            
        answer = solve_mcq_with_gemini(text)
        
        if answer.startswith("ERROR"):
            print(f"❌ Failed to get answer: {answer}")
            snippet_mode_active = False
            return
        
        if process_cancelled:
            print("⚠️ Process cancelled by user (ESC)")
            snippet_mode_active = False
            return
        
        # Get mouse position
        mouse_pos = mouse_controller.position
        print(f"\n[5/5] Displaying answer overlay at position: {mouse_pos}")
        
        # Display in terminal with style
        print("\n" + "🎯"*30)
        print("###  FINAL ANSWER  ###".center(60))
        print("🎯"*30)
        print(f"\n{'ANSWER: ' + answer}".center(60))
        print("\n" + "🎯"*30)
        print("#"*60 + "\n")
        
        # Show answer overlay on screen (simple red text)
        print("Creating floating answer window...")
        overlay = AnswerOverlay(answer)
        print(f"✓ Answer displayed on screen!")
        print(f"   (Window will auto-close after {answer_duration} seconds)")
        
        # Run overlay in main thread to ensure it shows
        overlay.show()
        
    except Exception as e:
        print(f"\n❌ CRITICAL ERROR in process_captured_region: {e}")
        import traceback
        traceback.print_exc()
    finally:
        snippet_mode_active = False
        process_cancelled = False
        esc_listener.stop()  # Stop the ESC listener
        print("\nSnippet mode ended. Ready for next triple-click.\n")


def on_click(x, y, button, pressed):
    """Handle mouse clicks for triple-click detection"""
    global triple_click_count, triple_click_timer, last_click_time, snippet_mode_active, scanning_enabled
    
    # Only process clicks if scanning is enabled
    if not scanning_enabled:
        return
    
    if button == Button.left and pressed:
        current_time = time.time()
        
        # Reset if too much time passed
        if current_time - last_click_time > TRIPLE_CLICK_THRESHOLD:
            triple_click_count = 0
            
        triple_click_count += 1
        last_click_time = current_time
        
        # Triple click detected!
        if triple_click_count >= 3 and not snippet_mode_active:
            print("\n" + "🎉"*30)
            print("TRIPLE CLICK DETECTED!")
            print("🎉"*30)
            triple_click_count = 0
            snippet_mode_active = True
            
            # Process in same thread to ensure overlay shows
            process_snippet()
            
        # Reset timer
        if triple_click_timer:
            triple_click_timer.cancel()
            
        triple_click_timer = threading.Timer(
            TRIPLE_CLICK_THRESHOLD + 0.1,
            lambda: reset_click_count()
        )
        triple_click_timer.start()


def reset_click_count():
    """Reset triple click counter"""
    global triple_click_count
    triple_click_count = 0


def start_global_listener():
    """Start global mouse listener in background thread"""
    print("✓ Global mouse listener active")
    print("✓ Ready! Triple-click anywhere to capture MCQ\n")
    print("="*60)
    
    listener = mouse.Listener(on_click=on_click)
    listener.start()


def check_single_instance():
    """Check if another instance is already running"""
    try:
        # Try to bind to a unique port - if successful, we're the first instance
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.bind(('127.0.0.1', LOCK_PORT))
        return sock  # Keep socket open to maintain lock
    except OSError:
        # Port already in use - another instance is running
        return None


def restore_existing_window():
    """Restore the existing application window if it's minimized/hidden"""
    try:
        # Try to bring existing window to front by creating a temporary connection
        # This will signal the existing instance to show its window
        client_sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        client_sock.connect(('127.0.0.1', LOCK_PORT))
        client_sock.send(b'SHOW')
        client_sock.close()
        return True
    except Exception as e:
        print(f"Could not restore window: {e}")
        return False


def listen_for_restore_signal(sock, window):
    """Listen for signals from other instances to restore window"""
    def listener():
        sock.listen(1)
        while True:
            try:
                conn, addr = sock.accept()
                data = conn.recv(1024)
                if data == b'SHOW':
                    # Restore window on main thread
                    window.after(0, lambda: restore_window_to_front(window))
                conn.close()
            except:
                break
    
    thread = threading.Thread(target=listener, daemon=True)
    thread.start()


def restore_window_to_front(window):
    """Restore window from minimized/hidden state"""
    try:
        window.deiconify()
        window.lift()
        window.focus_force()
        window.attributes('-topmost', True)
        window.after(100, lambda: window.attributes('-topmost', False))
    except Exception as e:
        print(f"Error restoring window: {e}")


def main():
    """Main application entry point"""
    global settings_window_instance
    
    print("\n" + "="*60)
    print("MCQ SOLVER - DESKTOP APPLICATION v1.0")
    print("="*60)
    print("Starting application...\n")
    
    # Check for existing instance
    lock_socket = check_single_instance()
    if lock_socket is None:
        print("Another instance is already running!")
        print("Bringing existing window to front...")
        if restore_existing_window():
            print("Existing window restored successfully.")
            return
        else:
            print("Could not restore existing window. Exiting.")
            return
    
    print("Features:")
    print("  ✓ Global Triple-Click Detection")
    print("  ✓ Screen Region Capture")
    print("  ✓ OCR Text Extraction")
    print("  ✓ Gemini AI Analysis")
    print("  ✓ Floating Answer Display")
    print("\nHow to use:")
    print("  1. Triple-click anywhere to activate")
    print("  2. Click and drag to select MCQ region")
    print("  3. Wait for answer to appear!")
    print("="*60 + "\n")
    
    # Start global mouse listener in background
    listener_thread = threading.Thread(target=start_global_listener, daemon=True)
    listener_thread.start()
    
    # Show settings window
    settings_window_instance = SettingsWindow()
    
    # Start listening for restore signals from other instances
    listen_for_restore_signal(lock_socket, settings_window_instance.window)
    
    settings_window_instance.run()


if __name__ == "__main__":
    main()
