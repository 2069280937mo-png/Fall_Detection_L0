"""
Combines multiple fall and non-fall accelerometer recordings into one long CSV file
for validation or postprocessing evaluation.

- Works with .csv or .data files (columns: Time (seconds), X, Y, Z)
- Adjusts timestamps to form one continuous timeline
- Automatically merges all .label files (timestamps adjusted)
- Adds a 0.1-second gap between each recording
- Adds a 'source' column to identify the origin of each data segment

python create_validation_file.py --input G:\Wode\Evaluation\Evaluation_Files_26 --output G:\Wode\Evaluation\test_file_26\evaluation_file_26.csv
"""

import os
import glob
import pandas as pd
from pathlib import Path


def load_accel_file(path):
    df = pd.read_csv(path)
    required_cols = ["Time (seconds)", "X", "Y", "Z"]
    if not all(col in df.columns for col in required_cols):
        raise ValueError(f"Unexpected columns in {path}. Expected {required_cols}, got {df.columns.tolist()}")
    return df

def combine_accel_files(input_root, output_csv):
    all_files = sorted(
        glob.glob(os.path.join(input_root, "**", "*acc_26Hz.csv"), recursive=True)
        + glob.glob(os.path.join(input_root, "**", "*acc_26Hz.data"), recursive=True)
    )
    if len(all_files) == 0:
        print("⚠️ No input files found in", input_root)
        return

    combined_df = []
    combined_labels = []
    current_time_offset = 0.0
    input_root = Path(input_root)

    for f in all_files:
        df = load_accel_file(f)

        # Compute relative path to preserve source info
        rel_source = Path(f).relative_to(input_root).as_posix()

        # Normalize and offset time
        t = df["Time (seconds)"].values
        t -= t[0]
        df["Time (seconds)"] = t + current_time_offset
        combined_df.append(df)

        # Handle label file
        label_path = Path(f).parent / "label_26Hz.label"
        if os.path.exists(label_path):
            try:
                df_label = pd.read_csv(label_path)
            except Exception as e:
                print(f"⚠️ Failed to read label file {label_path}: {e}")
                continue

            # Adjust start time
            df_label["Time(Seconds)"] += current_time_offset
            
            combined_labels.append(df_label)

        # Increment offset (add small padding between files)
        last_time = df["Time (seconds)"].iloc[-1]
        current_time_offset = last_time + 0.1

    # Merge all accelerometer data
    combined_df = pd.concat(combined_df, ignore_index=True)
    combined_df.to_csv(output_csv, index=False)
    print(f"✅ Combined CSV saved to: {output_csv}")

    # Merge all labels
    if combined_labels:
        combined_labels_df = pd.concat(combined_labels, ignore_index=True)
        output_label = Path(output_csv).with_suffix(".label")
        combined_labels_df.to_csv(output_label, index=False)
        print(f"✅ Combined label file saved to: {output_label}")
    else:
        print("⚠️ No label files found to combine")

# ------------------------------------------------------
# Main
# ------------------------------------------------------

if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True, help="Root folder containing fall/non-fall recordings")
    parser.add_argument("--output", default="combined.csv", help="Output combined CSV path")
    args = parser.parse_args()

    combine_accel_files(args.input, args.output)
