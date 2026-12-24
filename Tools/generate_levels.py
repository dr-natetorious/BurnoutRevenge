#!/usr/bin/env python3
"""
BurnoutRevenge Level Generator
Pulls OSM road + building data for 20 real-world locations and outputs
UE5-ready JSON files consumed by the C++ LevelGenerator actor.

Coordinates are converted to centimeters relative to the level origin
(matching UE5's default unit scale: 1 UU = 1 cm).
"""

import json
import math
import time
import os
import requests

# ── 20 locations ──────────────────────────────────────────────────────────────
LOCATIONS = [
    {"name": "nyc_chinatown",       "label": "NYC Chinatown",         "lat": 40.7158, "lon": -73.9970, "radius_m": 800},
    {"name": "hk_nathan_road",      "label": "Hong Kong Nathan Road", "lat": 22.3193, "lon": 114.1694, "radius_m": 900},
    {"name": "tokyo_shibuya",       "label": "Tokyo Shibuya",         "lat": 35.6595, "lon": 139.7004, "radius_m": 700},
    {"name": "london_city",         "label": "London City",           "lat": 51.5155, "lon": -0.0922,  "radius_m": 900},
    {"name": "paris_champs",        "label": "Paris Champs-Elysees",  "lat": 48.8698, "lon": 2.3078,   "radius_m": 900},
    {"name": "chicago_loop",        "label": "Chicago The Loop",      "lat": 41.8827, "lon": -87.6326, "radius_m": 800},
    {"name": "sf_downtown",         "label": "San Francisco Downtown","lat": 37.7875, "lon": -122.4010,"radius_m": 700},
    {"name": "lasvegas_strip",      "label": "Las Vegas Strip",       "lat": 36.1147, "lon": -115.1730,"radius_m": 1200},
    {"name": "miami_southbeach",    "label": "Miami South Beach",     "lat": 25.7825, "lon": -80.1300, "radius_m": 900},
    {"name": "singapore_marina",    "label": "Singapore Marina Bay",  "lat": 1.2834,  "lon": 103.8607, "radius_m": 900},
    {"name": "dubai_downtown",      "label": "Dubai Downtown",        "lat": 25.1972, "lon": 55.2744,  "radius_m": 1100},
    {"name": "sydney_cbd",          "label": "Sydney CBD",            "lat": -33.8688,"lon": 151.2093, "radius_m": 800},
    {"name": "barcelona_gothic",    "label": "Barcelona Gothic",      "lat": 41.3831, "lon": 2.1761,   "radius_m": 700},
    {"name": "rome_colosseum",      "label": "Rome Colosseum",        "lat": 41.8902, "lon": 12.4922,  "radius_m": 800},
    {"name": "seoul_gangnam",       "label": "Seoul Gangnam",         "lat": 37.4979, "lon": 127.0276, "radius_m": 900},
    {"name": "montreal_oldtown",    "label": "Montreal Old Town",     "lat": 45.5048, "lon": -73.5543, "radius_m": 700},
    {"name": "saopaulo_paulista",   "label": "Sao Paulo Paulista",    "lat": -23.5630,"lon": -46.6543, "radius_m": 900},
    {"name": "mumbai_marinedrive",  "label": "Mumbai Marine Drive",   "lat": 18.9322, "lon": 72.8236,  "radius_m": 1000},
    {"name": "bangkok_sukhumvit",   "label": "Bangkok Sukhumvit",     "lat": 13.7367, "lon": 100.5608, "radius_m": 900},
    {"name": "tokyo_odaiba",        "label": "Tokyo Odaiba",          "lat": 35.6267, "lon": 139.7756, "radius_m": 1000},
]

ROAD_TYPES = {"motorway", "trunk", "primary", "secondary", "tertiary",
              "residential", "living_street", "unclassified"}

OVERPASS_URL = "https://overpass-api.de/api/interpreter"
OUT_DIR = os.path.join(os.path.dirname(__file__), "levels")

# ── coordinate helpers ────────────────────────────────────────────────────────

def lat_lon_to_cm(lat, lon, origin_lat, origin_lon):
    """Convert lat/lon to UE5 centimeters relative to origin (X=North, Y=East)."""
    meters_per_deg_lat = 111320.0
    meters_per_deg_lon = 111320.0 * math.cos(math.radians(origin_lat))
    x = (lat - origin_lat) * meters_per_deg_lat * 100  # cm
    y = (lon - origin_lon) * meters_per_deg_lon * 100  # cm
    return round(x, 1), round(y, 1)

def bbox(lat, lon, radius_m):
    deg_lat = radius_m / 111320.0
    deg_lon = radius_m / (111320.0 * math.cos(math.radians(lat)))
    return lat - deg_lat, lon - deg_lon, lat + deg_lat, lon + deg_lon

# ── OSM query ─────────────────────────────────────────────────────────────────

def fetch_osm(lat, lon, radius_m):
    s, w, n, e = bbox(lat, lon, radius_m)
    query = f"""
[out:json][timeout:30];
(
  way["highway"]({s},{w},{n},{e});
  way["building"]({s},{w},{n},{e});
);
out body;
>;
out skel qt;
"""
    headers = {"User-Agent": "BurnoutRevenge/1.0 (hobby game project; contact see-repo-owner)"}
    for attempt in range(3):
        try:
            r = requests.post(OVERPASS_URL, data={"data": query}, headers=headers, timeout=60)
            r.raise_for_status()
            return r.json()
        except Exception as e:
            print(f"  Attempt {attempt+1} failed: {e}")
            time.sleep(10)
    return None

# ── processing ────────────────────────────────────────────────────────────────

def process(loc, osm):
    origin_lat, origin_lon = loc["lat"], loc["lon"]

    nodes = {}
    for el in osm["elements"]:
        if el["type"] == "node":
            x, y = lat_lon_to_cm(el["lat"], el["lon"], origin_lat, origin_lon)
            nodes[el["id"]] = {"x": x, "y": y}

    roads = []
    buildings = []

    for el in osm["elements"]:
        if el["type"] != "way":
            continue
        tags = el.get("tags", {})
        node_ids = el.get("nodes", [])
        pts = [nodes[n] for n in node_ids if n in nodes]
        if len(pts) < 2:
            continue

        hw = tags.get("highway", "")
        if hw in ROAD_TYPES:
            try:
                lanes = max(1, int(float(tags.get("lanes", 2))))
            except (ValueError, TypeError):
                lanes = 2
            width_cm = max(lanes * 350, 500)  # ~3.5m per lane in cm
            roads.append({
                "name": tags.get("name", ""),
                "type": hw,
                "lanes": lanes,
                "width_cm": width_cm,
                "oneway": tags.get("oneway", "no") == "yes",
                "points": pts,
            })

        elif "building" in tags:
            if len(pts) >= 3:
                xs = [p["x"] for p in pts]
                ys = [p["y"] for p in pts]
                cx = sum(xs) / len(xs)
                cy = sum(ys) / len(ys)
                w = max(xs) - min(xs)
                h = max(ys) - min(ys)
                try:
                    levels = max(1, int(float(tags.get("building:levels", 3))))
                except (ValueError, TypeError):
                    levels = 3
                buildings.append({
                    "cx": round(cx, 1), "cy": round(cy, 1),
                    "width_cm": round(w, 1), "depth_cm": round(h, 1),
                    "height_cm": levels * 300,  # 300cm = 3m per floor
                })

    # Derive traffic routes: pick longest primary/secondary roads
    traffic_routes = []
    for road in sorted(roads, key=lambda r: len(r["points"]), reverse=True)[:5]:
        if road["type"] in {"primary", "secondary", "trunk", "motorway"}:
            traffic_routes.append({"points": road["points"]})

    # Derive AI waypoints: evenly sample from longest road
    waypoints = []
    if roads:
        longest = max(roads, key=lambda r: len(r["points"]))
        pts = longest["points"]
        step = max(1, len(pts) // 12)
        waypoints = pts[::step]

    return {
        "meta": {
            "name": loc["name"],
            "label": loc["label"],
            "origin_lat": origin_lat,
            "origin_lon": origin_lon,
            "radius_m": loc["radius_m"],
        },
        "roads": roads,
        "buildings": buildings,
        "traffic_routes": traffic_routes,
        "ai_waypoints": waypoints,
    }

# ── main ──────────────────────────────────────────────────────────────────────

def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    manifest = []

    for loc in LOCATIONS:
        out_path = os.path.join(OUT_DIR, f"{loc['name']}.json")

        if os.path.exists(out_path):
            print(f"  [skip] {loc['label']} (already exists)")
            manifest.append({"name": loc["name"], "label": loc["label"], "file": f"{loc['name']}.json"})
            continue

        print(f"Fetching {loc['label']}...")
        osm = fetch_osm(loc["lat"], loc["lon"], loc["radius_m"])
        if not osm:
            print(f"  FAILED: {loc['label']}")
            continue

        data = process(loc, osm)
        with open(out_path, "w") as f:
            json.dump(data, f, separators=(",", ":"))

        road_count = len(data["roads"])
        building_count = len(data["buildings"])
        print(f"  OK: {road_count} roads, {building_count} buildings -> {out_path}")

        manifest.append({"name": loc["name"], "label": loc["label"], "file": f"{loc['name']}.json"})
        time.sleep(1)  # be polite to Overpass

    with open(os.path.join(OUT_DIR, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=2)
    print(f"\nDone. {len(manifest)} levels written to {OUT_DIR}/")

if __name__ == "__main__":
    main()
