from supabase import create_client, Client
import sys

url = os.environ.get("SUPABASE_URL", "YOUR_SUPABASE_URL")
key = os.environ.get("SUPABASE_KEY", "YOUR_SUPABASE_KEY")
import os

try:
    print(f"Connecting to {url}...")
    supabase: Client = create_client(url, key)
    
    # Try a read (will fail 404 table not found, but 401 Unauthorized is what we check for)
    res = supabase.table("devices").select("*").execute()
    print("Response:", res)
    
except Exception as e:
    print(f"Error: {e}")
