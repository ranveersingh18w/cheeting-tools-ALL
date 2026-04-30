const { createClient } = require('@supabase/supabase-js');

class SupabaseManager {
    constructor() {
        const PROJECT_URL = process.env.SUPABASE_URL || "YOUR_SUPABASE_URL";
        const SERVICE_KEY = process.env.SUPABASE_KEY || "YOUR_SUPABASE_KEY";

        this.supabase = createClient(PROJECT_URL, SERVICE_KEY);
        this.enabled = true;
        console.log("☁️ Supabase Manager initialized");
    }

    async upsertDevice(deviceId, autoAnswer) {
        if (!this.enabled) return;
        try {
            const { error } = await this.supabase
                .from('devices')
                .upsert({
                    id: deviceId,
                    auto_answer: autoAnswer,
                    last_seen: new Date()
                }, { onConflict: 'id' });

            if (error) console.error("Supabase Device Error:", error.message);
        } catch (e) {
            console.error("Supabase Error:", e);
        }
    }

    async createRequest(reqData) {
        if (!this.enabled) return;
        try {
            const { error } = await this.supabase
                .from('requests')
                .insert({
                    id: reqData.id,
                    device_id: reqData.deviceId,
                    status: reqData.status,
                    image_data: reqData.image || reqData.shortImage, // Save image!
                    mime_type: reqData.mimeType,
                    answer: reqData.answer,
                    created_at: reqData.createdAt
                });

            if (error) console.error("Supabase Req Create Error:", error.message);
        } catch (e) {
            console.error("Supabase Error:", e);
        }
    }

    async updateRequest(reqId, updates) {
        if (!this.enabled) return;
        try {
            const { error } = await this.supabase
                .from('requests')
                .update({
                    status: updates.status,
                    answer: updates.answer,
                    updated_at: new Date()
                })
                .eq('id', reqId);

            if (error) console.error("Supabase Req Update Error:", error.message);
        } catch (e) {
            console.error("Supabase Error:", e);
        }
    }

    // NEW: Fetch all requests for Dashboard
    async getAllRequests(limit = 50) {
        if (!this.enabled) return [];
        try {
            // OPTIMIZATION: Do NOT fetch image_data (too heavy for list)
            const { data, error } = await this.supabase
                .from('requests')
                .select('id, device_id, status, answer, created_at, updated_at') // Exclude image_data
                .order('created_at', { ascending: false })
                .limit(limit);

            if (error) {
                console.error("Supabase GetRequests Error:", error.message);
                return [];
            }
            // Map back to server format
            return data.map(r => ({
                id: r.id,
                deviceId: r.device_id,
                status: r.status,
                answer: r.answer,
                createdAt: r.created_at,
                updatedAt: r.updated_at,
                image: null // Thumbnails disabled for performance
            }));
        } catch (e) {
            console.error("Supabase Error:", e);
            return [];
        }
    }

    async getRequestById(id) {
        if (!this.enabled) return null;
        try {
            const { data, error } = await this.supabase
                .from('requests')
                .select('*')
                .eq('id', id)
                .single();

            if (error) return null;

            return {
                id: data.id,
                deviceId: data.device_id,
                status: data.status,
                answer: data.answer,
                createdAt: data.created_at,
                image: data.image_data // Return full image here
            };
        } catch (e) {
            return null;
        }
    }

    // === API KEYS ===
    async getApiKeys() {
        if (!this.enabled) return [];
        try {
            const { data, error } = await this.supabase
                .from('api_keys')
                .select('*')
                .order('created_at', { ascending: true });

            if (error) {
                console.error("Supabase Keys Error:", error.message);
                return [];
            }
            return data;
        } catch (e) {
            console.error("Supabase Error:", e);
            return [];
        }
    }

    async addApiKey(key) {
        if (!this.enabled) return;
        try {
            const { error } = await this.supabase
                .from('api_keys')
                .insert({ key: key, tier_usage: {} }); // minimal schema
            if (error) console.error("Supabase Add Key Error:", error.message);
        } catch (e) {
            console.error("Supabase Error:", e);
        }
    }

    async deleteApiKey(keyId) {
        if (!this.enabled) return;
        try {
            const { error } = await this.supabase
                .from('api_keys')
                .delete()
                .eq('id', keyId);
            if (error) console.error("Supabase Delete Key Error:", error.message);
        } catch (e) {
            console.error("Supabase Error:", e);
        }
    }
}

module.exports = SupabaseManager;
