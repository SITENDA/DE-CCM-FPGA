# def parse_uav_logs(input_file, output_file):
#     import re
#     import csv
#
#     category_pattern = re.compile(r"\[(PARENT|MUTANT|TRIAL)\]")
#     individual_pattern = re.compile(r"Individual\s+(\d+)")
#     path_step_pattern = re.compile(r"\(D:(\d+),\s*L:(\d+)\)")
#
#     parsed_data = []
#
#     with open(input_file, 'r') as f:
#         current_ind = None
#
#         for line in f:
#             line = line.strip()
#
#             # ----------------------------
#             # Start
#             # ----------------------------
#             if "--- IND_START ---" in line:
#                 current_ind = {
#                     "id": None,
#                     "category": "UNKNOWN",
#                     "fitness": 0.0,
#                     "path": []
#                 }
#
#             # ----------------------------
#             # Category + ID
#             # ----------------------------
#             if "[" in line and "Individual" in line:
#                 cat_match = category_pattern.search(line)
#                 id_match = individual_pattern.search(line)
#
#                 if current_ind:
#                     if cat_match:
#                         current_ind["category"] = cat_match.group(1)
#                     if id_match:
#                         current_ind["id"] = int(id_match.group(1))
#
#             # ----------------------------
#             # Path extraction
#             # ----------------------------
#             if "(D:" in line:
#                 steps = path_step_pattern.findall(line)
#
#                 if current_ind:
#                     for dim, loc in steps:
#                         current_ind["path"].append((int(dim), int(loc)))
#
#             # ----------------------------
#             # END detection (IMPORTANT FIX)
#             # ----------------------------
#             if "--- IND_END ---" in line:
#                 if current_ind:
#                     parsed_data.append(current_ind)
#                     current_ind = None
#
#     # ----------------------------
#     # Write CSV
#     # ----------------------------
#     with open(output_file, 'w', newline='') as csvfile:
#         fieldnames = [
#             'individual_id',
#             'category',
#             'fitness',
#             'hop_index',
#             'dimension',
#             'location'
#         ]
#
#         writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
#         writer.writeheader()
#
#         for ind in parsed_data:
#             for i, (dim, loc) in enumerate(ind["path"]):
#                 writer.writerow({
#                     'individual_id': ind["id"],
#                     'category': ind["category"],
#                     'fitness': ind["fitness"],
#                     'hop_index': i,
#                     'dimension': dim,
#                     'location': loc
#                 })
#
#     print(f"✅ Parsed {len(parsed_data)} individuals to {output_file}")
#



def parse_uav_logs(input_file, output_file):
    import re
    import csv

    category_pattern = re.compile(r"\[(PARENT|MUTANT|TRIAL)\]")
    individual_pattern = re.compile(r"Individual\s+(\d+)")
    path_step_pattern = re.compile(r"\(D:(\d+),\s*L:(\d+)\)")

    parsed_data = []

    with open(input_file, 'r') as f:
        current_ind = None

        for line in f:
            line = line.strip()

            # ----------------------------
            # Start
            # ----------------------------
            if "--- IND_START ---" in line:
                current_ind = {
                    "id": None,
                    "category": "UNKNOWN",
                    "fitness": 0.0,
                    "path": []
                }

            # ----------------------------
            # Category + ID
            # ----------------------------
            if "[" in line and "Individual" in line:
                cat_match = category_pattern.search(line)
                id_match = individual_pattern.search(line)

                if current_ind:
                    if cat_match:
                        current_ind["category"] = cat_match.group(1)
                    if id_match:
                        current_ind["id"] = int(id_match.group(1))

            # ----------------------------
            # Path extraction
            # ----------------------------
            if "(D:" in line:
                steps = path_step_pattern.findall(line)

                if current_ind:
                    for dim, loc in steps:
                        current_ind["path"].append((int(dim), int(loc)))

            # ----------------------------
            # END detection (IMPORTANT FIX)
            # ----------------------------
            if "--- IND_END ---" in line:
                if current_ind:
                    parsed_data.append(current_ind)
                    current_ind = None

    # ----------------------------
    # Write CSV
    # ----------------------------
    with open(output_file, 'w', newline='') as csvfile:
        fieldnames = [
            'individual_id',
            'category',
            'fitness',
            'hop_index',
            'dimension',
            'location'
        ]

        writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
        writer.writeheader()

        for ind in parsed_data:
            for i, (dim, loc) in enumerate(ind["path"]):
                writer.writerow({
                    'individual_id': ind["id"],
                    'category': ind["category"],
                    'fitness': ind["fitness"],
                    'hop_index': i,
                    'dimension': dim,
                    'location': loc
                })

    print(f"✅ Parsed {len(parsed_data)} individuals to {output_file}")


if __name__ == "__main__":
    parse_uav_logs("from_fpga/d_18-vitis/individuals_logs.log", "from_fpga/visualization_data.csv")
