import re
import csv

def convert_waypoints_log_to_csv(
    input_path="from_fpga/waypoints_info.log",
    output_path="from_fpga/waypoints_info.csv"
):
    """
    Reads waypoint log file and converts it to CSV format.

    Input format example:
    WP: (98.0625, 265.8750) | Dim:0, Row:0, Loc:0, CountInDim:64

    Output CSV header:
    x_0,y_0,dimension_id,local_id,row_id,num_points_in_dim
    """

    # Regular expression to extract values
    pattern = re.compile(
        r"WP:\s*\(([^,]+),\s*([^)]+)\)\s*\|\s*Dim:(\d+),\s*Row:(\d+),\s*Loc:(\d+),\s*CountInDim:(\d+)"
    )

    with open(input_path, "r") as infile, \
         open(output_path, "w", newline="") as outfile:

        writer = csv.writer(outfile)

        # Write CSV header
        writer.writerow([
            "x_0",
            "y_0",
            "dimension_id",
            "local_id",
            "row_id",
            "num_points_in_dim"
        ])

        for line in infile:
            match = pattern.search(line)
            if match:
                x = float(match.group(1))
                y = float(match.group(2))
                dim = int(match.group(3))
                row = int(match.group(4))
                loc = int(match.group(5))
                count = int(match.group(6))

                writer.writerow([x, y, dim, loc, row, count])

    print(f"Conversion complete. CSV saved to: {output_path}")

def main():
    input_path = "from_fpga/waypoints_info.log"
    output_path = "from_fpga/waypoints_info.csv"
    convert_waypoints_log_to_csv(input_path, output_path)

if __name__ == "__main__":
    main()