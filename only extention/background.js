// Listen for messages from popup/content script
chrome.runtime.onMessage.addListener((request, sender, sendResponse) => {
  // Check if sender.tab exists before accessing it
  if (request.action === 'captureFullScreen') {
    if (sender.tab && sender.tab.id) {
       captureAndAnalyze(sender.tab.id, null);
    } else {
       // If no tab in sender (e.g. from popup), query for active tab
        chrome.tabs.query({active: true, currentWindow: true}, function(tabs) {
          if (tabs && tabs[0]) {
             captureAndAnalyze(tabs[0].id, null);
          } else {
             console.error("No active tab found for captureFullScreen");
          }
        });
    }
  } else if (request.action === 'captureSnippet') {
     if (sender.tab && sender.tab.id) {
        captureAndAnalyze(sender.tab.id, request.rect);
     } else {
        console.error("No sender tab for captureSnippet. Snippet capture works from content script content.");
     }
  } else if (request.action === 'analyzeText') {
      // NEW: Direct Text Analysis
      if (sender.tab && sender.tab.id) {
          processDirectText(sender.tab.id, request.text);
      }
  }
});

// Process direct text (skip OCR)
async function processDirectText(tabId, text) {
    try {
        console.log('📝 Processing direct text analysis...', { tabId, textLength: text.length });
        
        await showNotification('🤖 Analyzing selected text with Gemini...');

        // Direct call to Gemini (Text Mode)
        const answer = await analyzeTextWithGemini(text); // Renamed function
        console.log('✅ Gemini Answer received:', answer);

        await showNotification(`✅ Answer: ${answer}`);

        // Display on page
        await chrome.scripting.executeScript({
            target: { tabId: tabId },
            func: displayAnswer,
            args: [answer]
        });

        // Notify content script to remove loader
        try {
            await chrome.tabs.sendMessage(tabId, { action: 'analysisComplete' });
        } catch (e) {
            console.log('Could not send complete message');
        }

    } catch (error) {
        console.error('❌ Error in processDirectText:', error);
        await showNotification(`❌ Error: ${error.message}`);
        try {
            await chrome.tabs.sendMessage(tabId, { action: 'analysisError' });
        } catch (e) {}
    }
}

async function captureAndAnalyze(tabId, rect) {
  try {
    console.log('🚀 Starting capture and analyze...', { tabId, rect });
    
    // Show notification
    await showNotification('📸 Capturing screenshot...');
    
    // Capture screenshot
    console.log('📸 Capturing visible tab...');
    const dataUrl = await chrome.tabs.captureVisibleTab(null, { format: 'png' });
    console.log('✅ Screenshot captured, size:', dataUrl.length, 'bytes');
    
    // If snippet, crop the image using OffscreenCanvas (faster, no content script needed)
    let finalImage = dataUrl;
    if (rect && rect.width > 0 && rect.height > 0) {
      console.log('✂️ Cropping with OffscreenCanvas (fast):', rect);
      finalImage = await cropImageWithOffscreenCanvas(dataUrl, rect);
      console.log('✅ Image cropped, new size:', finalImage.length, 'bytes');
    } else {
      console.log('📺 Using full screenshot (no cropping)');
    }
    
    // NO OCR Step - Sending directly to Gemini Vision
    await showNotification('🤖 Analyzing Image with Gemini Vision...');
    
    console.log('🤖 Sending image to Google Gemini 1.5 Flash for analysis...');
    const answer = await analyzeImageWithGemini(finalImage);
    console.log('✅ Gemini Answer received:', answer);
    
    // Show success notification
    await showNotification(`✅ Answer: ${answer}`);
    
    // Display answer on page
    console.log('📺 Displaying answer on page...');
    await chrome.scripting.executeScript({
      target: { tabId: tabId },
      func: displayAnswer,
      args: [answer]
    });
    
    // Notify content script to remove processing indicator
    try {
        await chrome.tabs.sendMessage(tabId, { action: 'analysisComplete' });
    } catch (e) {
        // Content script might not be listening or tab closed, ignore
         console.log('Could not send complete message to content script');
    }
    
    console.log('🎉 Complete! Answer displayed.');
    
  } catch (error) {
    console.error('❌❌❌ Error in captureAndAnalyze:', error);
    await showNotification(`❌ Error: ${error.message}`);
    
    // Notify content script to remove processing indicator on error
    try {
        if (tabId) {
             await chrome.tabs.sendMessage(tabId, { action: 'analysisError' });
        }
    } catch (e) {
         console.log('Could not send error message to content script');
    }
  }
}

// Analyze based ONLY on IMAGE using Direct Fetch API (No SDK - Service Worker compatible)
async function analyzeImageWithGemini(base64Image) {
  try {
    console.log('🤖 Starting Gemini Image Analysis with Direct Fetch API...');
    
    // 1. Get API Key from Chrome Storage
    const storageData = await chrome.storage.local.get(['geminiApiKey']);
    const GEMINI_API_KEY = storageData.geminiApiKey;
    if (!GEMINI_API_KEY) {
      throw new Error('Gemini API Key not configured. Please add your API key in the extension popup.');
    }
    console.log('✅ API Key retrieved from storage');
    
    // 2. Prepare Data (Clean Base64)
    const cleanBase64 = base64Image.replace(/^data:image\/(png|jpeg|jpg|webp);base64,/, "");
    console.log('✅ Base64 cleaned, length:', cleanBase64.length);
    
    // 3. Prepare Prompt - Expert MCQ Solver with Step-by-Step Analysis
    const userPrompt = `You are an expert exam solver. Carefully analyze this MCQ question image.

Look for:
1. The question text
2. All 4 answer options (A, B, C, D)
3. Visual indicators: GREEN/checkmark ✅ = CORRECT, RED/X ❌ = WRONG

Analysis:
- Position 1 = A
- Position 2 = B  
- Position 3 = C
- Position 4 = D

State which option has GREEN background or checkmark ✅

End with: FINAL ANSWER: [A/B/C/D]`;
    
    
    
    
    // 4. Optimized Payload for Speed - Remove unsupported parameters
    const payload = {
      contents: [{
        parts: [
          { text: userPrompt },
          {
            inline_data: {
              mime_type: "image/png",
              data: cleanBase64
            }
          }
        ]
      }],
      generationConfig: {
        temperature: 0.1,
        maxOutputTokens: 1500
      }
    };
    console.log('✅ Payload prepared for High-Speed mode');
    
    // 5. Use the specific 2026 Flash endpoint
    const url = `https://generativelanguage.googleapis.com/v1beta/models/gemini-3-flash-preview:generateContent?key=${GEMINI_API_KEY}`;
    console.log('📤 Sending request to Gemini API...');
    
    const response = await fetch(url, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload)
    });

    // Handle HTTP errors properly
    if (!response.ok) {
      const errorText = await response.text();
      console.error(`❌ HTTP Error ${response.status}:`, errorText);
      throw new Error(`Gemini API Error ${response.status}: ${errorText}`);
    }
    
    const data = await response.json();
    console.log('✅ Full Gemini response received:', data);
    
    // 6. Check finishReason to detect truncation
    const candidate = data.candidates?.[0];
    const finishReason = candidate?.finishReason;
    console.log('🔍 finishReason:', finishReason);
    if (finishReason === 'MAX_TOKENS') {
      console.warn('⚠️⚠️⚠️ Response truncated due to MAX_TOKENS - may need higher maxOutputTokens');
    }
    
    // 7. Safe Extraction - accounts for 3.0 response structure
    console.log('📋 Candidate:', candidate);
    
    const content = candidate?.content;
    console.log('📋 Content:', content);
    
    const parts = content?.parts;
    console.log('📋 Parts:', parts);
    
    const textResponse = parts?.[0]?.text?.trim();
    console.log('📋 Text Response:', textResponse);

    if (textResponse) {
      console.log('🎯 Full Gemini Response:', textResponse);
      console.log('═══════════════════════════════════════════════');
      console.log('📝 GEMINI ANALYSIS OUTPUT:');
      console.log('═══════════════════════════════════════════════');
      console.log(textResponse);
      console.log('═══════════════════════════════════════════════');
      
      let answer = textResponse.toUpperCase();
      
      // Look for "FINAL ANSWER:" pattern first
      const finalAnswerMatch = answer.match(/FINAL\s+ANSWER\s*:\s*([A-D])/);
      if (finalAnswerMatch) {
        const finalAnswer = finalAnswerMatch[1];
        console.log('✅ Extracted FINAL ANSWER:', finalAnswer);
        return finalAnswer;
      }
      
      // Try to find pattern like "Answer is D" or "Answer: D"
      const answerIsMatch = answer.match(/ANSWER\s+(?:IS|:)\s*([A-D])/);
      if (answerIsMatch) {
        const finalAnswer = answerIsMatch[1];
        console.log('✅ Extracted from ANSWER IS pattern:', finalAnswer);
        return finalAnswer;
      }
      
      // Extract single letter (A, B, C, or D) - look for standalone letters
      const letterMatches = answer.match(/\b([A-D])\b/g);
      if (letterMatches && letterMatches.length > 0) {
        // Get the LAST standalone letter (most likely to be the answer)
        const finalAnswer = letterMatches[letterMatches.length - 1];
        console.log('✅ Extracted answer (last letter):', finalAnswer);
        return finalAnswer;
      }
      
      // Fallback: get last occurrence of any A-D letter (not just standalone)
      const lastLetter = answer.match(/[A-D]/g);
      if (lastLetter && lastLetter.length > 0) {
        const finalAnswer = lastLetter[lastLetter.length - 1];
        console.log('✅ Fallback answer (last occurrence):', finalAnswer);
        return finalAnswer;
      }
      
      console.warn('⚠️ Could not extract letter, returning raw:', answer);
      return answer.substring(0, 1);
    } else {
      console.error('❌ Unexpected API response structure:', data);
      console.error('Full response dump:', JSON.stringify(data, null, 2));
      throw new Error('Could not parse answer from Gemini response');
    }
    
  } catch (error) {
    console.error('❌ Gemini Image Analysis Error:', error);
    console.error('Error details:', error.message, error.stack);
    throw new Error(`Gemini API Error: ${error.message}`);
  }
}

// Crop image using OffscreenCanvas - FAST (no content script needed)
async function cropImageWithOffscreenCanvas(dataUrl, rect) {
  try {
    console.log('✂️ cropImageWithOffscreenCanvas called with rect:', rect);
    
    // Convert base64 data URL to Blob
    const response = await fetch(dataUrl);
    const blob = await response.blob();
    console.log('✅ Converted to blob, size:', blob.size, 'bytes');
    
    // Create ImageBitmap (faster than Image element)
    const imageBitmap = await createImageBitmap(blob);
    console.log('✅ ImageBitmap created, size:', imageBitmap.width, 'x', imageBitmap.height);
    
    // Calculate crop coordinates
    const cropX = Math.max(0, Math.floor(rect.x));
    const cropY = Math.max(0, Math.floor(rect.y));
    const cropWidth = Math.min(Math.floor(rect.width), imageBitmap.width - cropX);
    const cropHeight = Math.min(Math.floor(rect.height), imageBitmap.height - cropY);
    
    console.log('📐 Crop coordinates:', {cropX, cropY, cropWidth, cropHeight});
    
    // Validate
    if (cropWidth <= 0 || cropHeight <= 0) {
      console.error('❌ Invalid crop dimensions');
      return dataUrl; // Return original
    }
    
    // Create OffscreenCanvas
    const canvas = new OffscreenCanvas(cropWidth, cropHeight);
    const ctx = canvas.getContext('2d');
    
    // Draw cropped portion
    ctx.drawImage(
      imageBitmap,
      cropX, cropY, cropWidth, cropHeight,  // Source
      0, 0, cropWidth, cropHeight            // Destination
    );
    
    console.log('✅ Image drawn to OffscreenCanvas');
    
    // Convert to blob then base64
    const croppedBlob = await canvas.convertToBlob({ type: 'image/png' });
    console.log('✅ Converted to blob, size:', croppedBlob.size, 'bytes');
    
    // Convert blob to base64 data URL
    return new Promise((resolve, reject) => {
      const reader = new FileReader();
      reader.onloadend = () => {
        console.log('✅ Cropped image ready');
        resolve(reader.result);
      };
      reader.onerror = reject;
      reader.readAsDataURL(croppedBlob);
    });
    
  } catch (error) {
    console.error('❌ OffscreenCanvas crop error:', error);
    return dataUrl; // Return original on error
  }
}

// Show notification
async function showNotification(message) {
  try {
    await chrome.notifications.create({
      type: 'basic',
      iconUrl: chrome.runtime.getURL('icons/icon128.png'),
      title: 'MCQ AI Detector',
      message: message,
      priority: 2
    });
  } catch (error) {
    console.error('Notification error:', error);
  }
}

// Function to display answer on page - OPTIMIZED
function displayAnswer(answer) {
  // Remove existing answer if present
  const existing = document.getElementById('mcq-ai-answer');
  if (existing) {
    existing.remove();
  }
  
  // Create answer display - TOP LEFT CORNER
  const answerDiv = document.createElement('div');
  answerDiv.id = 'mcq-ai-answer';
  answerDiv.innerHTML = answer;
  answerDiv.style.cssText = `
    position: fixed;
    top: 20px;
    left: 20px;
    background: linear-gradient(135deg, #00ff00 0%, #00cc00 100%);
    color: #1a1a1a;
    padding: 25px 35px;
    border-radius: 15px;
    font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
    font-size: 70px;
    font-weight: bold;
    z-index: 999999;
    box-shadow: 0 10px 30px rgba(0,255,0,0.5);
    cursor: pointer;
    text-align: center;
    min-width: 100px;
    border: 3px solid #00ff00;
    letter-spacing: 2px;
    text-shadow: 2px 2px 4px rgba(0,0,0,0.2);
  `;
  
  document.body.appendChild(answerDiv);
  
  // Remove on click
  answerDiv.addEventListener('click', () => {
    answerDiv.remove();
  });
  
  // Auto remove after 2 seconds
  setTimeout(() => {
    if (document.body.contains(answerDiv)) {
      answerDiv.remove();
    }
  }, 2000);
}

// Create a dedicated text analysis function using Direct Fetch API (Service Worker compatible)
async function analyzeTextWithGemini(text) {
  try {
    console.log('🤖 Starting Gemini Text Analysis using Direct Fetch API (No Image)...');
    
    // 1. Get API Key from Chrome Storage
    const storageData = await chrome.storage.local.get(['geminiApiKey']);
    const GEMINI_API_KEY = storageData.geminiApiKey;
    
    if (!GEMINI_API_KEY) {
      throw new Error('Gemini API Key not configured. Please add your API key in the extension popup.');
    }
    
    console.log('✅ API Key retrieved from storage');
    
    // 2. Prepare Prompt - Expert MCQ Solver for text
    const userPrompt = `Analyze this MCQ question and identify the CORRECT answer.

${text}

Think step-by-step about which option is correct.
End your response with: FINAL ANSWER: [A/B/C/D]`;
    
    // 3. Prepare API request payload with speed optimization
    const payload = {
      contents: [{
        parts: [
          { text: userPrompt }
        ]
      }],
      generationConfig: {
        temperature: 0.1,
        maxOutputTokens: 1500
      }
    };
    console.log('✅ Payload prepared for High-Speed mode');
    
    // 4. Make Direct Fetch API call to Gemini
    const url = `https://generativelanguage.googleapis.com/v1beta/models/gemini-3-flash-preview:generateContent?key=${GEMINI_API_KEY}`;
    console.log('📤 Sending text request to Gemini API...');
    
    const response = await fetch(url, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload)
    });

    // Handle HTTP errors properly
    if (!response.ok) {
      const errorText = await response.text();
      console.error(`❌ HTTP Error ${response.status}:`, errorText);
      throw new Error(`Gemini API Error ${response.status}: ${errorText}`);
    }
    
    const data = await response.json();
    console.log('✅ Full Gemini response received:', data);
    
    // 5. Check finishReason to detect truncation
    const candidate = data.candidates?.[0];
    const finishReason = candidate?.finishReason;
    console.log('🔍 finishReason:', finishReason);
    if (finishReason === 'MAX_TOKENS') {
      console.warn('⚠️⚠️⚠️ Response truncated due to MAX_TOKENS - may need higher maxOutputTokens');
    }
    
    // 6. Safe Extraction - accounts for 3.0 response structure
    console.log('📋 Candidate:', candidate);
    
    const content = candidate?.content;
    console.log('📋 Content:', content);
    
    const parts = content?.parts;
    console.log('📋 Parts:', parts);
    
    const textResponse = parts?.[0]?.text?.trim();
    console.log('📋 Text Response:', textResponse);

    if (textResponse) {
      console.log('🎯 Answer Found:', textResponse);
      let answer = textResponse.toUpperCase();
      
      // Look for "FINAL ANSWER:" pattern first
      const finalAnswerMatch = answer.match(/FINAL\s+ANSWER\s*:\s*([A-D])/);
      if (finalAnswerMatch) {
        const finalAnswer = finalAnswerMatch[1];
        console.log('✅ Extracted FINAL ANSWER:', finalAnswer);
        return finalAnswer;
      }
      
      // Try to find pattern like "Answer is D" or "Answer: D"
      const answerIsMatch = answer.match(/ANSWER\s+(?:IS|:)\s*([A-D])/);
      if (answerIsMatch) {
        const finalAnswer = answerIsMatch[1];
        console.log('✅ Extracted from ANSWER IS pattern:', finalAnswer);
        return finalAnswer;
      }
      
      // Extract single letter (A, B, C, or D) - look for standalone letters
      const letterMatches = answer.match(/\b([A-D])\b/g);
      if (letterMatches && letterMatches.length > 0) {
        // Get the LAST standalone letter (most likely to be the answer)
        const finalAnswer = letterMatches[letterMatches.length - 1];
        console.log('✅ Extracted answer (last letter):', finalAnswer);
        return finalAnswer;
      }
      
      // Fallback: get last occurrence of any A-D letter (not just standalone)
      const lastLetter = answer.match(/[A-D]/g);
      if (lastLetter && lastLetter.length > 0) {
        const finalAnswer = lastLetter[lastLetter.length - 1];
        console.log('✅ Fallback answer (last occurrence):', finalAnswer);
        return finalAnswer;
      }
      
      console.warn('⚠️ Could not extract letter, returning raw:', answer);
      return answer;
    } else {
      console.error('❌ Unexpected API response structure:', data);
      console.error('Full response dump:', JSON.stringify(data, null, 2));
      throw new Error('Could not parse answer from Gemini response');
    }
    
  } catch (error) {
    console.error('❌ Gemini Text Analysis Error:', error);
    console.error('Error details:', error.message, error.stack);
    throw new Error(`Gemini API Error: ${error.message}`);
  }
}
