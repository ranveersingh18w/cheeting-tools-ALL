const fs = require('fs');
const path = require('path');
const FormData = require('form-data');
const axios = require('axios'); // You might need to install axios if not present, or use fetch

// PATH TO IMAGE
const IMAGE_PATH = String.raw`c:\Users\Administrator\Desktop\testing\{53BD1000-444F-4923-96F2-C27856849C55}.png`;
const API_URL = 'https://mcq-server-sigma.vercel.app/api/upload-image';

async function testMode(autoClick) {
    console.log(`\n🧪 Testing with autoClickEnabled = ${autoClick} ...`);
    try {
        if (!fs.existsSync(IMAGE_PATH)) {
            console.error(`❌ File not found: ${IMAGE_PATH}`);
            return;
        }

        const form = new FormData();
        // IMPORTANT: Append text fields BEFORE the file so multer populates req.body
        form.append('deviceId', 'test_runner_pc');
        form.append('autoClickEnabled', autoClick.toString());
        form.append('image', fs.createReadStream(IMAGE_PATH));

        console.log(`📤 Uploading to ${API_URL}...`);

        // Using axios for multipart handling
        const response = await axios.post(API_URL, form, {
            headers: {
                ...form.getHeaders()
            },
            validateStatus: () => true // Accept all status codes to see errors
        });

        console.log(`📥 Status: ${response.status}`);
        const data = response.data;

        if (data.status === 'pending') {
            const reqId = data.requestId;
            console.log(`⏳ Request Pending (${reqId}). Polling...`);
            await poll(reqId);
        } else {
            console.log(`✅ Result:`, JSON.stringify(data, null, 2));
        }

    } catch (e) {
        console.error("❌ Error:", e.message);
        if (e.response) console.error("Response:", e.response.data);
    }
}

async function poll(reqId) {
    const pollUrl = `https://mcq-server-sigma.vercel.app/api/status/${reqId}`;
    for (let i = 0; i < 20; i++) {
        await new Promise(r => setTimeout(r, 2000));
        const res = await axios.get(pollUrl);
        process.stdout.write('.');
        if (res.data.status === 'completed') {
            console.log(`\n🎯 Completed! Answer: "${res.data.answer}"`);
            console.log(`   (Expected for AutoClick=${res.config ? '?' : '?'} -> ${res.data.answer.length > 2 ? 'FULL TEXT' : 'LETTER'})`);
            return;
        }
        if (res.data.status === 'error') {
            console.log(`\n❌ Failed:`, res.data);
            return;
        }
    }
    console.log("\n⏰ Timeout");
}

(async () => {
    // Install axios if needed (simple check)
    try { require('axios'); } catch {
        console.log("Installing axios...");
        require('child_process').execSync('npm install axios', { stdio: 'inherit' });
    }

    console.log("🚀 STARTING SERVER TESTS");

    // 1. Test Manual Mode (Expect A/B/C/D)
    await testMode(false);

    console.log("-".repeat(50));

    // 2. Test AutoClick Mode (Expect Full Text)
    // await testMode(true);
})();
