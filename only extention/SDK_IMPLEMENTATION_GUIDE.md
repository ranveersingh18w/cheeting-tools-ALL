# Google Generative AI SDK Implementation Guide

## Overview
This extension now uses the **@google/generative-ai** SDK for direct integration with Google's Gemini models, eliminating OCR intermediaries.

## Installation

### NPM Package (for Node.js backend if needed in future)
```bash
npm install @google/generative-ai
```

### Browser/Extension (Current Implementation)
The extension uses the CDN version for browser compatibility:
```javascript
const { GoogleGenerativeAI } = await import("https://esm.run/@google/generative-ai");
```

## API Key Setup

### Getting Your API Key
1. Visit: https://aistudio.google.com/apikey
2. Click "Create API Key"
3. Copy the generated key
4. Paste into extension settings

### Setting Environment Variable (For Node.js usage)
```bash
export GEMINI_API_KEY="YOUR_API_KEY"
```

## Code Implementation

### Image Analysis Example

```javascript
import { GoogleGenerativeAI } from "@google/generative-ai";

async function analyzeImage(imageBase64, prompt) {
  const genAI = new GoogleGenerativeAI(GEMINI_API_KEY);
  const model = genAI.getGenerativeModel({ model: "gemini-2.0-flash" });
  
  // Prepare image part in inlineData format
  const imagePart = {
    inlineData: {
      data: imageBase64,
      mimeType: "image/png" // or image/jpeg, image/webp
    }
  };
  
  // Send request (content can be text + image)
  const result = await model.generateContent([
    prompt,           // Text prompt
    imagePart        // Image data
  ]);
  
  const response = await result.response;
  return response.text();
}
```

### Text Analysis Example

```javascript
async function analyzeText(text, prompt) {
  const genAI = new GoogleGenerativeAI(GEMINI_API_KEY);
  const model = genAI.getGenerativeModel({ model: "gemini-2.0-flash" });
  
  const fullPrompt = `${prompt}\n\n${text}`;
  
  const result = await model.generateContent(fullPrompt);
  const response = await result.response;
  return response.text();
}
```

### Multi-turn Conversation Example

```javascript
async function startConversation() {
  const genAI = new GoogleGenerativeAI(GEMINI_API_KEY);
  const model = genAI.getGenerativeModel({ model: "gemini-2.0-flash" });
  
  const chat = model.startChat({
    history: [
      {
        role: "user",
        parts: [{ text: "Hello, I have a question" }]
      },
      {
        role: "model",
        parts: [{ text: "Sure! What would you like to know?" }]
      }
    ],
    generationConfig: {
      maxOutputTokens: 1024,
    },
  });
  
  const response = await chat.sendMessage("Tell me more about this topic");
  console.log(response.response.text());
}
```

## Available Models

### Current (Updated)
- `gemini-2.0-flash` - Latest, most capable, recommended
- `gemini-1.5-flash` - Stable, widely available
- `gemini-1.5-pro` - More capable but slower

### Search for Latest Models
```javascript
// Visit: https://ai.google.dev/models/gemini
// Use the model ID (e.g., "gemini-2.0-flash")
```

## Content Handling

### Inline Data Format (Used in Extension)
```javascript
{
  inlineData: {
    data: base64String,
    mimeType: "image/png" // Required
  }
}
```

### File URI Format (For future use)
```javascript
{
  fileData: {
    mimeType: "application/pdf",
    fileUri: "gs://generative-ai-usw.us-west2.cdn.alphafold.org/file123"
  }
}
```

## Error Handling

```javascript
try {
  const result = await model.generateContent(content);
  const response = await result.response;
  
  // Check if blocking reason exists
  if (response.candidates[0].finishReason !== "STOP") {
    console.warn("Response blocked:", response.candidates[0].finishReason);
  }
  
  console.log(response.text());
} catch (error) {
  if (error.message.includes("API_KEY_INVALID")) {
    console.error("Invalid API key");
  } else if (error.message.includes("RESOURCE_EXHAUSTED")) {
    console.error("Rate limit exceeded");
  } else {
    console.error("Error:", error.message);
  }
}
```

## Generation Configuration

```javascript
const generationConfig = {
  temperature: 1,           // 0-2, higher = more creative
  topP: 0.95,              // Diversity via nucleus sampling
  topK: 64,                // Top-k sampling
  maxOutputTokens: 1024,   // Response length limit
  responseMimeType: "text/plain" // or "application/json"
};

const model = genAI.getGenerativeModel({
  model: "gemini-2.0-flash",
  generationConfig
});
```

## Streaming Responses

```javascript
async function streamContent(prompt) {
  const genAI = new GoogleGenerativeAI(GEMINI_API_KEY);
  const model = genAI.getGenerativeModel({ model: "gemini-2.0-flash" });
  
  const result = await model.generateContentStream(prompt);
  
  for await (const chunk of result.stream) {
    console.log(chunk.text());
  }
}
```

## API Limits

### Free Tier
- ✅ 1,500 requests/day
- ✅ 60 requests/minute
- ✅ Per-minute quota reset
- ✅ No credit card required

### Example Quota Management
```javascript
async function callWithRetry(contentFn, maxRetries = 3) {
  for (let attempt = 1; attempt <= maxRetries; attempt++) {
    try {
      return await contentFn();
    } catch (error) {
      if (error.message.includes("RESOURCE_EXHAUSTED")) {
        const delay = Math.min(1000 * Math.pow(2, attempt - 1), 60000);
        console.log(`Rate limited. Retrying in ${delay}ms...`);
        await new Promise(resolve => setTimeout(resolve, delay));
      } else {
        throw error;
      }
    }
  }
}
```

## Security Best Practices

✅ **DO:**
- Store API key in environment variables
- Use HTTPS for all API calls
- Validate user input before sending to API
- Use appropriate models for the task
- Implement rate limiting on frontend

❌ **DON'T:**
- Commit API keys to version control
- Expose API keys in client-side code (use backend proxy if needed)
- Send sensitive data to public APIs
- Use production keys in development
- Ignore API response warnings/restrictions

## Current Extension Implementation

### Where It's Used

1. **background.js - `analyzeImageWithGemini()`**
   - Called when screenshot is captured
   - Uses gemini-2.0-flash for vision analysis
   - Returns extracted MCQ answer (A, B, C, or D)

2. **background.js - `analyzeTextWithGemini()`**
   - Called when user selects text directly
   - Uses gemini-2.0-flash for text analysis
   - Returns answer for text-based questions

### Key Features in Extension

✅ **API Key Management**
- Stored in Chrome's local storage
- Securely handled per-request
- User-configurable via popup

✅ **Error Recovery**
- Graceful fallback on API errors
- User notifications on failures
- Detailed console logging for debugging

✅ **Performance**
- Single API call per analysis
- ~3-4 seconds typical response time
- Optimized image preprocessing

## Troubleshooting

### "Invalid API Key"
```javascript
// Verify key format
const key = "AIzaSyD..."; // Correct format
// Should start with "AIzaSy"
```

### "Resource Exhausted"
```javascript
// Rate limit hit - implement exponential backoff
const delay = Math.min(1000 * Math.pow(2, retryCount), 60000);
await new Promise(r => setTimeout(r, delay));
```

### "Invalid Request"
```javascript
// Check content format
// Images must be valid base64
// Text must be properly formatted
// MIME types must match content
```

## Testing

### Local Testing (Node.js)
```javascript
import { GoogleGenerativeAI } from "@google/generative-ai";

async function test() {
  const genAI = new GoogleGenerativeAI(process.env.GEMINI_API_KEY);
  const model = genAI.getGenerativeModel({ model: "gemini-2.0-flash" });
  const result = await model.generateContent("Hello!");
  console.log(result.response.text());
}

test();
```

### Browser Testing
Open browser console in extension's popup or content script:
```javascript
const { GoogleGenerativeAI } = await import("https://esm.run/@google/generative-ai");
// Then use the SDK as shown above
```

## Resources

- **Official Docs**: https://ai.google.dev/
- **JavaScript SDK Docs**: https://ai.google.dev/tutorials/javascript_quickstart
- **API Reference**: https://ai.google.dev/api/rest/Generative_Language_API_v1beta/rest
- **Free API Key**: https://aistudio.google.com/apikey
- **Model Info**: https://ai.google.dev/models/gemini

## Migration from OCR.space

### What Was Removed
- OCR.space API calls
- Text extraction layer
- Separate image-to-text pipeline

### What Stayed
- Screenshot capture
- Image cropping
- User interface
- Storage and settings

### What Improved
- Direct vision analysis
- Faster processing (1 API call vs 2)
- Better accuracy (model understands context)
- No OCR errors to handle

---

**Questions?** Visit: https://ai.google.dev/docs
