# PPG/BVP MLP Edge AI on GD32H759

This repository contains a GD32 Embedded AI deployment demo for a feature-based MLP classifier using PPG/BVP-derived features.

The current project focuses on the quad-class WESAD-derived PPG feature task and verifies inference on a GD32H759 target through IAR Embedded Workbench.

## What Is Included

- `GD_Embedded_AI_quad/`: GD32 Embedded AI generated project for GD32H759.
- `GD_Embedded_AI_quad/Core/Source/main.c`: MCU-side batch inference and accuracy calculation.
- `GD_Embedded_AI_quad/Core/Include/ppg_quad_mlp_preprocess.h`: Quad-task preprocessing parameters and C preprocessing function.
- `GD_Embedded_AI_quad/Core/Include/ppg_test_data.h`: Generated C test samples.
- `GD_Embedded_AI_quad/tools/generate_ppg_test_data.py`: Converts a feature CSV into a C header for MCU testing.
- `stress_classification_with_PPG/27_features_ppg_test/quad/ens/3/data_merged_bp_time_ens.csv`: Quad-class feature CSV used to generate the test header.

## Data Flow

```text
CSV feature rows
-> generate_ppg_test_data.py
-> ppg_test_data.h
-> ppg_quad_preprocess()
-> nn_model_invoke()
-> argmax over 4 outputs
-> cumulative accuracy
```

## Generate Test Data Header

From the repository root:

```powershell
cd GD_Embedded_AI_quad
python .\tools\generate_ppg_test_data.py --task quad --max-samples 128
```

To use a custom CSV:

```powershell
python .\tools\generate_ppg_test_data.py --task quad --csv "path\to\your_quad_features.csv" --max-samples 128
```

To include all rows:

```powershell
python .\tools\generate_ppg_test_data.py --task quad --max-samples 0
```

The CSV must contain these 26 feature columns plus `subject` and `label`:

```text
HR_mean, HR_std, meanNN, SDNN, medianNN, meanSD, SDSD, RMSSD,
pNN20, pNN50, TINN, LF, HF, ULF, VLF, LFHF, total_power,
lfp, hfp, SD1, SD2, pA, pQ, ApEn, shanEn, D2, subject, label
```

## IAR Debug Variables

After rebuilding and downloading the project, add these variables to the IAR Watch window:

```c
debug_total_samples
debug_sample_index
debug_correct_count
debug_accuracy
debug_expected_label
debug_predicted_class
debug_output0
debug_output1
debug_output2
debug_output3
debug_ret_error
```

`debug_accuracy` is the cumulative accuracy over the embedded test samples.

## Notes

- `BENCHMARK` is disabled in `nn_model_configure.h`, so the project does not wait for the official Embedded AI serial benchmark protocol.
- The generated C test data is clipped during header generation to avoid out-of-range C float literals.
- MCU-side preprocessing is still kept in `ppg_quad_mlp_preprocess.h` to reproduce the training-time preprocessing path before inference.
- This is an engineering deployment demo, not a medical diagnostic system.
