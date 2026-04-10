import osmnx as ox

# Set your proxy environment if needed (for users behind a proxy)
import os
os.environ["HTTP_PROXY"] = "http://127.0.0.1:7890"
os.environ["HTTPS_PROXY"] = "http://127.0.0.1:7890"

# Query for the specific administrative region in Qingdao
query = "辛安街道, 青岛西海岸新区, 黄岛区, 青岛市, 山东省, 266500, 中国"  # Exact name of the administrative region

# Try to get the possible candidates for the search query
candidates = ox.geocode_to_gdf(query, which_result=0)

# Check the details of the candidates
print(candidates[["display_name", "type", "class", "osm_type", "osm_id"]])

# Optionally: Print all candidate details for inspection
print(candidates)
