import http.server
import socketserver
import webbrowser
import os
import sys

# CONFIGURATION
PORT = 8000
FILE_NAME = "sender.html"

# 1. Check if sender.html exists here
if not os.path.exists(FILE_NAME):
    print(f"ERROR: '{FILE_NAME}' not found in this folder!")
    print(f"Current folder: {os.getcwd()}")
    print("Please move this script to the same folder as sender.html")
    input("Press Enter to exit...")
    sys.exit()

# 2. Setup the Handler
Handler = http.server.SimpleHTTPRequestHandler

# 3. Try to find an open port
while True:
    try:
        # Binding to "" allows access from localhost and ngrok
        with socketserver.TCPServer(("", PORT), Handler) as httpd:
            url = f"http://localhost:{PORT}/{FILE_NAME}"
            print(f"Server started at {url}")
            print("Server is running... (Do not close this window)")
            
            # 4. Open Browser Automatically (for PC)
            try:
                webbrowser.open(url)
            except:
                pass
            
            httpd.serve_forever()
    except OSError:
        print(f"Port {PORT} is busy. Trying {PORT+1}...")
        PORT += 1