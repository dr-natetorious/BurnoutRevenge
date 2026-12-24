#!/usr/bin/env python3
"""
Generate compact city profile JSONs from hand-crafted parameters.
OSM data informed the block sizes, heights, and density.
Road widths are gameplay minimums, not real measurements.
"""
import json, os

OUT_DIR = os.path.join(os.path.dirname(__file__), "profiles")
os.makedirs(OUT_DIR, exist_ok=True)

# layout:
#   "grid"    - regular rectangular blocks (NYC, Chicago, Dubai)
#   "organic" - grid with noise/jitter (Tokyo, Barcelona, Rome)
#   "radial"  - rays from center + rings (Paris)
#
# road_widths_m: gameplay minimums — real street widths are often 3-4m which
#   is unpassable. These are what the generator uses regardless of real value.
#
# block_w_m: spacing between parallel roads in the "wide" direction
# block_h_m: spacing between parallel roads in the "narrow" direction
# major_every_n: every Nth road in each direction becomes a primary road
# jitter_pct: 0.0-1.0, how much organic noise is applied (0 = perfect grid)

PROFILES = [
    {
        "name": "nyc_chinatown",
        "label": "NYC Chinatown",
        "layout": "grid",
        "grid_angle_deg": 29.0,      # Manhattan's real ~29° offset from north
        "block_w_m": 270,            # avenue spacing (E-W)
        "block_h_m": 80,             # cross-street spacing (N-S)
        "major_every_n_wide": 1,     # every avenue is primary
        "major_every_n_narrow": 5,   # every 5th cross-street is primary
        "jitter_pct": 0.0,
        "height_p25_m": 9,
        "height_p75_m": 24,
        "height_max_m": 120,
        "height_max_chance": 0.03,
        "building_width_min_m": 8,
        "building_width_max_m": 22,
        "building_depth_m": 14,
        "city_radius_m": 800,
        "road_widths_m": {"primary": 20, "secondary": 16, "residential": 12},
        "palette": "nyc_chinatown",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [300, 200],  "radius_m": 100, "height_m": 200},
            {"type": "open_plaza",    "offset_m": [-200, -300], "radius_m": 60}
        ]
    },
    {
        "name": "hk_nathan_road",
        "label": "Hong Kong Nathan Road",
        "layout": "grid",
        "grid_angle_deg": 10.0,
        "block_w_m": 60,
        "block_h_m": 120,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 3,
        "jitter_pct": 0.05,
        "height_p25_m": 30,
        "height_p75_m": 120,
        "height_max_m": 400,
        "height_max_chance": 0.08,
        "building_width_min_m": 10,
        "building_width_max_m": 30,
        "building_depth_m": 16,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 24, "secondary": 18, "residential": 12},
        "palette": "hk_nathan_road",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],     "radius_m": 150, "height_m": 400},
            {"type": "tower_cluster", "offset_m": [400, 200], "radius_m": 80,  "height_m": 300}
        ]
    },
    {
        "name": "tokyo_shibuya",
        "label": "Tokyo Shibuya",
        "layout": "organic",
        "grid_angle_deg": 5.0,
        "block_w_m": 55,
        "block_h_m": 55,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 3,
        "jitter_pct": 0.25,
        "height_p25_m": 12,
        "height_p75_m": 45,
        "height_max_m": 230,
        "height_max_chance": 0.05,
        "building_width_min_m": 6,
        "building_width_max_m": 20,
        "building_depth_m": 12,
        "city_radius_m": 700,
        "road_widths_m": {"primary": 18, "secondary": 14, "residential": 12},
        "palette": "tokyo_shibuya",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [150, 100],   "radius_m": 120, "height_m": 230},
            {"type": "open_plaza",    "offset_m": [-50, -100],  "radius_m": 80}
        ]
    },
    {
        "name": "london_city",
        "label": "London City",
        "layout": "organic",
        "grid_angle_deg": 0.0,
        "block_w_m": 80,
        "block_h_m": 100,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 4,
        "jitter_pct": 0.20,
        "height_p25_m": 15,
        "height_p75_m": 60,
        "height_max_m": 310,
        "height_max_chance": 0.04,
        "building_width_min_m": 10,
        "building_width_max_m": 35,
        "building_depth_m": 18,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 20, "secondary": 16, "residential": 12},
        "palette": "london_city",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [200, 100],  "radius_m": 120, "height_m": 310},
            {"type": "open_plaza",    "offset_m": [-400, 200], "radius_m": 100}
        ]
    },
    {
        "name": "paris_champs",
        "label": "Paris Champs-Elysees",
        "layout": "radial",
        "grid_angle_deg": 0.0,
        "block_w_m": 90,
        "block_h_m": 90,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 2,
        "jitter_pct": 0.08,
        "height_p25_m": 18,
        "height_p75_m": 25,
        "height_max_m": 50,
        "height_max_chance": 0.01,
        "building_width_min_m": 12,
        "building_width_max_m": 30,
        "building_depth_m": 20,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 30, "secondary": 20, "residential": 14},
        "radial_count": 8,
        "ring_spacing_m": 150,
        "palette": "paris_champs",
        "landmarks": [
            {"type": "open_plaza",    "offset_m": [0, 0],      "radius_m": 100},
            {"type": "tower_cluster", "offset_m": [400, -200], "radius_m": 60,  "height_m": 300}
        ]
    },
    {
        "name": "chicago_loop",
        "label": "Chicago The Loop",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 100,
        "block_h_m": 100,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 2,
        "jitter_pct": 0.0,
        "height_p25_m": 25,
        "height_p75_m": 120,
        "height_max_m": 440,
        "height_max_chance": 0.06,
        "building_width_min_m": 15,
        "building_width_max_m": 40,
        "building_depth_m": 20,
        "city_radius_m": 800,
        "road_widths_m": {"primary": 24, "secondary": 18, "residential": 12},
        "palette": "chicago_loop",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],     "radius_m": 200, "height_m": 440},
            {"type": "open_plaza",    "offset_m": [-300, 400], "radius_m": 120}
        ]
    },
    {
        "name": "sf_downtown",
        "label": "San Francisco Downtown",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 90,
        "block_h_m": 90,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 3,
        "jitter_pct": 0.05,
        "height_p25_m": 18,
        "height_p75_m": 55,
        "height_max_m": 260,
        "height_max_chance": 0.04,
        "building_width_min_m": 10,
        "building_width_max_m": 28,
        "building_depth_m": 16,
        "city_radius_m": 700,
        "road_widths_m": {"primary": 20, "secondary": 16, "residential": 12},
        "palette": "sf_downtown",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [100, 200], "radius_m": 100, "height_m": 260}
        ]
    },
    {
        "name": "lasvegas_strip",
        "label": "Las Vegas Strip",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 200,
        "block_h_m": 400,
        "major_every_n_wide": 1,
        "major_every_n_narrow": 1,
        "jitter_pct": 0.0,
        "height_p25_m": 30,
        "height_p75_m": 80,
        "height_max_m": 200,
        "height_max_chance": 0.15,
        "building_width_min_m": 40,
        "building_width_max_m": 120,
        "building_depth_m": 60,
        "city_radius_m": 1200,
        "road_widths_m": {"primary": 40, "secondary": 28, "residential": 16},
        "palette": "lasvegas_strip",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],      "radius_m": 200, "height_m": 180},
            {"type": "tower_cluster", "offset_m": [600, 0],    "radius_m": 150, "height_m": 150},
            {"type": "tower_cluster", "offset_m": [-600, 0],   "radius_m": 150, "height_m": 160}
        ]
    },
    {
        "name": "miami_southbeach",
        "label": "Miami South Beach",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 80,
        "block_h_m": 100,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 4,
        "jitter_pct": 0.05,
        "height_p25_m": 12,
        "height_p75_m": 40,
        "height_max_m": 150,
        "height_max_chance": 0.05,
        "building_width_min_m": 10,
        "building_width_max_m": 30,
        "building_depth_m": 14,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 22, "secondary": 16, "residential": 12},
        "palette": "miami_southbeach",
        "landmarks": [
            {"type": "open_plaza",    "offset_m": [0, -400],  "radius_m": 150},
            {"type": "tower_cluster", "offset_m": [300, 200], "radius_m": 80,  "height_m": 150}
        ]
    },
    {
        "name": "singapore_marina",
        "label": "Singapore Marina Bay",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 150,
        "block_h_m": 150,
        "major_every_n_wide": 1,
        "major_every_n_narrow": 1,
        "jitter_pct": 0.0,
        "height_p25_m": 30,
        "height_p75_m": 150,
        "height_max_m": 290,
        "height_max_chance": 0.10,
        "building_width_min_m": 20,
        "building_width_max_m": 60,
        "building_depth_m": 30,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 30, "secondary": 22, "residential": 14},
        "palette": "singapore_marina",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],     "radius_m": 200, "height_m": 290},
            {"type": "open_plaza",    "offset_m": [400, -200], "radius_m": 120}
        ]
    },
    {
        "name": "dubai_downtown",
        "label": "Dubai Downtown",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 200,
        "block_h_m": 200,
        "major_every_n_wide": 1,
        "major_every_n_narrow": 1,
        "jitter_pct": 0.0,
        "height_p25_m": 40,
        "height_p75_m": 200,
        "height_max_m": 830,
        "height_max_chance": 0.12,
        "building_width_min_m": 30,
        "building_width_max_m": 80,
        "building_depth_m": 40,
        "city_radius_m": 1100,
        "road_widths_m": {"primary": 40, "secondary": 30, "residential": 18},
        "palette": "dubai_downtown",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],      "radius_m": 80,  "height_m": 830},
            {"type": "tower_cluster", "offset_m": [400, -300], "radius_m": 150, "height_m": 350},
            {"type": "open_plaza",    "offset_m": [-300, 400], "radius_m": 200}
        ]
    },
    {
        "name": "sydney_cbd",
        "label": "Sydney CBD",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 100,
        "block_h_m": 100,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 2,
        "jitter_pct": 0.08,
        "height_p25_m": 20,
        "height_p75_m": 80,
        "height_max_m": 310,
        "height_max_chance": 0.05,
        "building_width_min_m": 12,
        "building_width_max_m": 35,
        "building_depth_m": 18,
        "city_radius_m": 800,
        "road_widths_m": {"primary": 22, "secondary": 16, "residential": 12},
        "palette": "sydney_cbd",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [100, 0],   "radius_m": 120, "height_m": 310},
            {"type": "open_plaza",    "offset_m": [0, -400],  "radius_m": 150}
        ]
    },
    {
        "name": "barcelona_gothic",
        "label": "Barcelona Gothic",
        "layout": "organic",
        "grid_angle_deg": 0.0,
        "block_w_m": 40,
        "block_h_m": 40,
        "major_every_n_wide": 4,
        "major_every_n_narrow": 4,
        "jitter_pct": 0.30,
        "height_p25_m": 18,
        "height_p75_m": 28,
        "height_max_m": 80,
        "height_max_chance": 0.02,
        "building_width_min_m": 6,
        "building_width_max_m": 16,
        "building_depth_m": 12,
        "city_radius_m": 700,
        "road_widths_m": {"primary": 20, "secondary": 14, "residential": 12},
        "palette": "barcelona_gothic",
        "landmarks": [
            {"type": "open_plaza",    "offset_m": [0, 0],     "radius_m": 80},
            {"type": "tower_cluster", "offset_m": [300, 400], "radius_m": 60, "height_m": 170}
        ]
    },
    {
        "name": "rome_colosseum",
        "label": "Rome Colosseum",
        "layout": "organic",
        "grid_angle_deg": 0.0,
        "block_w_m": 60,
        "block_h_m": 70,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 3,
        "jitter_pct": 0.25,
        "height_p25_m": 15,
        "height_p75_m": 24,
        "height_max_m": 60,
        "height_max_chance": 0.01,
        "building_width_min_m": 8,
        "building_width_max_m": 25,
        "building_depth_m": 14,
        "city_radius_m": 800,
        "road_widths_m": {"primary": 20, "secondary": 14, "residential": 12},
        "palette": "rome_colosseum",
        "landmarks": [
            {"type": "open_plaza",    "offset_m": [0, 0],      "radius_m": 120},
            {"type": "open_plaza",    "offset_m": [-300, 200], "radius_m": 80}
        ]
    },
    {
        "name": "seoul_gangnam",
        "label": "Seoul Gangnam",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 100,
        "block_h_m": 200,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 2,
        "jitter_pct": 0.05,
        "height_p25_m": 25,
        "height_p75_m": 80,
        "height_max_m": 300,
        "height_max_chance": 0.06,
        "building_width_min_m": 15,
        "building_width_max_m": 40,
        "building_depth_m": 20,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 28, "secondary": 20, "residential": 12},
        "palette": "seoul_gangnam",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [200, 0],   "radius_m": 150, "height_m": 300}
        ]
    },
    {
        "name": "montreal_oldtown",
        "label": "Montreal Old Town",
        "layout": "organic",
        "grid_angle_deg": 45.0,
        "block_w_m": 65,
        "block_h_m": 80,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 4,
        "jitter_pct": 0.15,
        "height_p25_m": 12,
        "height_p75_m": 35,
        "height_max_m": 150,
        "height_max_chance": 0.03,
        "building_width_min_m": 8,
        "building_width_max_m": 25,
        "building_depth_m": 14,
        "city_radius_m": 700,
        "road_widths_m": {"primary": 18, "secondary": 14, "residential": 12},
        "palette": "montreal_oldtown",
        "landmarks": [
            {"type": "open_plaza",    "offset_m": [0, 0],     "radius_m": 100}
        ]
    },
    {
        "name": "saopaulo_paulista",
        "label": "Sao Paulo Paulista",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 80,
        "block_h_m": 120,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 3,
        "jitter_pct": 0.08,
        "height_p25_m": 20,
        "height_p75_m": 80,
        "height_max_m": 180,
        "height_max_chance": 0.07,
        "building_width_min_m": 12,
        "building_width_max_m": 35,
        "building_depth_m": 18,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 24, "secondary": 18, "residential": 12},
        "palette": "saopaulo_paulista",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],     "radius_m": 150, "height_m": 180}
        ]
    },
    {
        "name": "mumbai_marinedrive",
        "label": "Mumbai Marine Drive",
        "layout": "organic",
        "grid_angle_deg": 0.0,
        "block_w_m": 70,
        "block_h_m": 90,
        "major_every_n_wide": 3,
        "major_every_n_narrow": 3,
        "jitter_pct": 0.18,
        "height_p25_m": 18,
        "height_p75_m": 55,
        "height_max_m": 200,
        "height_max_chance": 0.05,
        "building_width_min_m": 10,
        "building_width_max_m": 28,
        "building_depth_m": 16,
        "city_radius_m": 1000,
        "road_widths_m": {"primary": 22, "secondary": 16, "residential": 12},
        "palette": "mumbai_marinedrive",
        "landmarks": [
            {"type": "open_plaza",    "offset_m": [0, -400],  "radius_m": 100},
            {"type": "tower_cluster", "offset_m": [200, 200], "radius_m": 100, "height_m": 200}
        ]
    },
    {
        "name": "bangkok_sukhumvit",
        "label": "Bangkok Sukhumvit",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 100,
        "block_h_m": 150,
        "major_every_n_wide": 2,
        "major_every_n_narrow": 2,
        "jitter_pct": 0.10,
        "height_p25_m": 18,
        "height_p75_m": 60,
        "height_max_m": 300,
        "height_max_chance": 0.06,
        "building_width_min_m": 12,
        "building_width_max_m": 35,
        "building_depth_m": 18,
        "city_radius_m": 900,
        "road_widths_m": {"primary": 26, "secondary": 20, "residential": 12},
        "palette": "bangkok_sukhumvit",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],     "radius_m": 120, "height_m": 300}
        ]
    },
    {
        "name": "tokyo_odaiba",
        "label": "Tokyo Odaiba",
        "layout": "grid",
        "grid_angle_deg": 0.0,
        "block_w_m": 150,
        "block_h_m": 200,
        "major_every_n_wide": 1,
        "major_every_n_narrow": 1,
        "jitter_pct": 0.05,
        "height_p25_m": 25,
        "height_p75_m": 80,
        "height_max_m": 200,
        "height_max_chance": 0.08,
        "building_width_min_m": 20,
        "building_width_max_m": 60,
        "building_depth_m": 30,
        "city_radius_m": 1000,
        "road_widths_m": {"primary": 30, "secondary": 22, "residential": 14},
        "palette": "tokyo_odaiba",
        "landmarks": [
            {"type": "tower_cluster", "offset_m": [0, 0],     "radius_m": 150, "height_m": 200},
            {"type": "open_plaza",    "offset_m": [-300, -300], "radius_m": 150}
        ]
    },
]

for p in PROFILES:
    path = os.path.join(OUT_DIR, f"{p['name']}.json")
    with open(path, "w") as f:
        json.dump(p, f, indent=2)
    print(f"  {p['label']}: {p['layout']}, {p['block_w_m']}x{p['block_h_m']}m blocks")

print(f"\nDone. {len(PROFILES)} profiles written to {OUT_DIR}/")
