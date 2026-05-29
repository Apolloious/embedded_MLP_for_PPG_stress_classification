#!/usr/bin/env python3
"""Generate a C header with labeled PPG feature samples for MCU testing."""

from __future__ import annotations

import argparse
import csv
import math
from pathlib import Path


BINARY_FEATURE_COLUMNS = [
    "HR_mean", "HR_std", "meanNN", "SDNN", "medianNN", "meanSD", "SDSD",
    "RMSSD", "pNN20", "pNN50", "TINN", "LF", "HF", "ULF", "VLF", "LFHF",
    "total_power", "lfp", "hfp", "SD1", "SD2", "pA", "pQ", "ApEn",
    "shanEn", "sampEn", "D2",
]

QUAD_FEATURE_COLUMNS = [
    "HR_mean", "HR_std", "meanNN", "SDNN", "medianNN", "meanSD", "SDSD",
    "RMSSD", "pNN20", "pNN50", "TINN", "LF", "HF", "ULF", "VLF", "LFHF",
    "total_power", "lfp", "hfp", "SD1", "SD2", "pA", "pQ", "ApEn",
    "shanEn", "D2",
]

DEFAULT_CSV = {
    "binary": Path(r"C:\Users\Apollo\embedded\embedded_sa\stress_classification_with_PPG\27_features_ppg_test\bi\ens\3\data_merged_ens.csv"),
    "quad": Path(r"C:\Users\Apollo\embedded\embedded_sa\stress_classification_with_PPG\27_features_ppg_test\quad\ens\3\data_merged_bp_time_ens.csv"),
}

FEATURE_COLUMNS = {
    "binary": BINARY_FEATURE_COLUMNS,
    "quad": QUAD_FEATURE_COLUMNS,
}

CLIP_LOW = {
    "quad": [
        51.6765671, 3.69661403, 427.645172, 35.4699707, 421.875,
        19.1811829, 19.0223808, 28.266222, 0.00504687522,
        0.00094010419, 190.9375, 109.927017, 115.506569, 0.0,
        36.509243, 0.0386711843, 368.976074, 0.0370606929,
        0.0615999028, 20.0441532, 1205.33521, 24161.1738,
        0.0017439716, 0.00428385194, 2.8845098, 0.320438832,
    ],
}

CLIP_HIGH = {
    "quad": [
        136.374069, 26.4431324, 1177.92456, 194.990295, 1215.3125,
        222.863541, 166.708252, 269.403595, 0.0210937504,
        0.0186197925, 593.75, 2.53276269e18, 1.03406573e19, 1.0,
        5.0527727e17, 12.9762774, 1.3378697e19, 0.869727552,
        0.959388673, 191.324982, 109920.461, 21069762.0,
        0.0166303813, 1.08418846, 5.09886026, 1.91229475,
    ],
}

FEATURE_COUNT_MACRO = {
    "binary": "PPG_BINARY_FEATURE_COUNT",
    "quad": "PPG_QUAD_FEATURE_COUNT",
}

PREPROCESS_HEADER = {
    "binary": "ppg_binary_mlp_preprocess.h",
    "quad": "ppg_quad_mlp_preprocess.h",
}


def c_float(value: float) -> str:
    if math.isinf(value):
        return "3.402823466e+38f" if value > 0.0 else "-3.402823466e+38f"
    if math.isnan(value):
        return "0.0f"
    if value == 0.0:
        return "0.0f"
    text = f"{value:.9g}"
    if "." not in text and "e" not in text and "E" not in text:
        text += ".0"
    return f"{text}f"


def load_rows(csv_path: Path, feature_columns: list[str], max_samples: int | None) -> list[dict[str, str]]:
    with csv_path.open("r", newline="", encoding="utf-8-sig") as f:
        reader = csv.DictReader(f)
        missing = [col for col in feature_columns + ["subject", "label"] if col not in reader.fieldnames]
        if missing:
            raise ValueError(f"CSV is missing columns: {', '.join(missing)}")

        rows: list[dict[str, str]] = []
        for row in reader:
            rows.append(row)
            if max_samples is not None and len(rows) >= max_samples:
                break

    if not rows:
        raise ValueError("CSV does not contain any data rows")
    return rows


def write_header(task: str, rows: list[dict[str, str]], output_path: Path, source_path: Path) -> None:
    output_path.parent.mkdir(parents=True, exist_ok=True)
    feature_columns = FEATURE_COLUMNS[task]
    feature_count_macro = FEATURE_COUNT_MACRO[task]
    preprocess_header = PREPROCESS_HEADER[task]

    with output_path.open("w", encoding="ascii", newline="\n") as f:
        f.write("#ifndef PPG_TEST_DATA_H\n")
        f.write("#define PPG_TEST_DATA_H\n\n")
        f.write(f"#include \"{preprocess_header}\"\n\n")
        f.write(f"#define PPG_TEST_SAMPLE_COUNT {len(rows)}\n")
        f.write(f"#define PPG_TEST_FEATURE_COUNT {feature_count_macro}\n\n")

        f.write("static const char ppg_test_data_source[] = \"")
        f.write(str(source_path).replace("\\", "\\\\").replace('"', '\\"'))
        f.write("\";\n\n")

        f.write("static const float ppg_test_features[PPG_TEST_SAMPLE_COUNT][PPG_TEST_FEATURE_COUNT] = {\n")
        for row in rows:
            values = [float(row[col]) for col in feature_columns]
            if task in CLIP_LOW and task in CLIP_HIGH:
                values = [
                    min(max(value, CLIP_LOW[task][index]), CLIP_HIGH[task][index])
                    for index, value in enumerate(values)
                ]
            f.write("    { ")
            f.write(", ".join(c_float(value) for value in values))
            f.write(" },\n")
        f.write("};\n\n")

        f.write("static const int ppg_test_labels[PPG_TEST_SAMPLE_COUNT] = {\n    ")
        f.write(", ".join(str(int(float(row["label"]))) for row in rows))
        f.write("\n};\n\n")

        f.write("static const int ppg_test_subjects[PPG_TEST_SAMPLE_COUNT] = {\n    ")
        f.write(", ".join(str(int(float(row["subject"]))) for row in rows))
        f.write("\n};\n\n")

        f.write("static const int ppg_test_rows[PPG_TEST_SAMPLE_COUNT] = {\n    ")
        f.write(", ".join(str(index) for index in range(len(rows))))
        f.write("\n};\n\n")

        f.write("#endif\n")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--task", choices=sorted(FEATURE_COLUMNS), default="quad")
    parser.add_argument("--csv", type=Path, default=None, help="Input CSV path.")
    parser.add_argument(
        "--out",
        type=Path,
        default=Path(r"C:\Users\Apollo\embedded\embedded_sa\GD_Embedded_AI_quad\Core\Include\ppg_test_data.h"),
        help="Output C header path.",
    )
    parser.add_argument("--max-samples", type=int, default=64, help="Use 0 to include all rows.")
    args = parser.parse_args()

    csv_path = args.csv if args.csv is not None else DEFAULT_CSV[args.task]
    max_samples = None if args.max_samples == 0 else args.max_samples
    rows = load_rows(csv_path, FEATURE_COLUMNS[args.task], max_samples)
    write_header(args.task, rows, args.out, csv_path.resolve())

    print(f"Wrote {len(rows)} {args.task} samples to {args.out}")
    print(f"Source CSV: {csv_path}")


if __name__ == "__main__":
    main()
