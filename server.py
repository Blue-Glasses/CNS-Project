import os
import subprocess
from flask import Flask, request, jsonify, send_file

app = Flask(__name__)

@app.route('/')
def index():
    return send_file('index.html')

@app.route('/transfer', methods=['POST'])
def transfer_file():
    if 'file' not in request.files:
        return jsonify({"error": "No file uploaded"}), 400
    
    file = request.files['file']

    target_ip = request.form.get('target_ip', '127.0.0.1').strip()
    if not target_ip:
        target_ip = '127.0.0.1'

    if file.filename == '':
        return jsonify({"error": "No file selected"}), 400

    target_path = os.path.join(os.getcwd(), file.filename)
    file.save(target_path)

    try:

        result = subprocess.run(
            ['./projcli', file.filename, target_ip], 
            capture_output=True, 
            text=True,
            check=True
        )
        
        os.remove(target_path)

        return jsonify({"status": "success", "logs": result.stdout})

    except subprocess.CalledProcessError as e:
        return jsonify({"status": "error", "logs": e.stderr or e.stdout}), 500

if __name__ == '__main__':
    print("PQC Web Bridge running at http://0.0.0.0:8080")
    app.run(host='0.0.0.0', port=8080, debug=True)