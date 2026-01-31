from flask import Flask, request, jsonify
from pymongo import MongoClient
import datetime

app = Flask(__name__)

# MongoDB connection
client = MongoClient("localhost", 27017)
db = client["D1_Mini"]
collection_sgp30 = db["sgp30"]

print("MongoDB connected:", client, db, collection_sgp30)

# -------------------------------
# POST: Receive SGP30 data
# -------------------------------
@app.route("/api/sgp30", methods=["POST"])
def write_sgp30_data():
    try:
        data = request.get_json()
        print("Received data:", data)

        # Add timestamp
        data["timestamp"] = datetime.datetime.now().isoformat()

        result = collection_sgp30.insert_one(data)

        return jsonify({
            "message": "SGP30 data stored successfully",
            "id": str(result.inserted_id)
        }), 201

    except Exception as e:
        return jsonify({"error": str(e)}), 500


# -------------------------------
# GET: Fetch SGP30 data
# -------------------------------
@app.route("/api/sgp30", methods=["GET"])
def get_sgp30_data():
    try:
        data = list(collection_sgp30.find({}, {"_id": 0}))
        return jsonify(data), 200
    except Exception as e:
        return jsonify({"error": str(e)}), 500


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000, debug=True)
