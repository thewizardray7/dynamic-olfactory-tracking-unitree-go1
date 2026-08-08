# Reproduction Notes

## Recommended environment

The portable simulation notebooks are designed for Google Colab with EGL rendering. The saved PPO artifacts were produced with:

- Linux 6.8 / Ubuntu 22.04 class environment
- Python 3.10.20
- Stable-Baselines3 2.8.0
- PyTorch 2.11.0 with CUDA 13.0
- NumPy 2.2.6
- Gymnasium 1.2.3
- Cloudpickle 3.1.2

Matching these versions is recommended when loading the serialized optimizer and policy artifacts.

## Notebook map

### `go1_mujoco_odor_tracking_colab.ipynb`

Portable heuristic baseline that:

- Installs MuJoCo and visualization dependencies.
- Clones MuJoCo Menagerie.
- Loads the Unitree Go1 scene.
- Builds a wind-aware three-dimensional plume.
- Samples a five-point virtual nostril array.
- Runs a trot-style odor-guided controller.
- Exports MP4, GIF, CSV, trajectory, and diagnostic plots.

### `go1_mujoco_rl_gait_prior_antiroll_colab.ipynb`

Portable PPO prototype that:

- Defines a 44-dimensional observation.
- Defines a 17-dimensional gait-modulation and residual action.
- Uses a conservative trot prior with small learned residuals.
- Applies distance, odor, motion, survival, posture, energy, stuck, tipping, and success rewards.
- Trains an MLP PPO policy and exports evaluation trajectories and video.

### `train.ipynb` and `test.ipynb`

Original workstation experiments for the longer 24-hour PPO branch. They preserve the development machine's absolute Linux paths and must be adapted locally. This branch uses:

- A 45-feature observation per frame.
- Four-frame observation stacking.
- 12 residual joint actions.
- Randomized source positions and wind directions.
- Action smoothing and a 100-step settling reset.

## Model directories

`models/best-model` stores a checkpoint whose metadata reports 48,000,000 completed timesteps within a 72,000,000-step configured run.

`models/ppo-go1-odor-v6-24h-final-v2` stores the final preserved policy artifact from the same experimental family.

Stable-Baselines3 normally stores these as ZIP archives. The submitted project archive contained their extracted contents, so the repository preserves that structure. To load them directly with `PPO.load`, repackage each model directory as a ZIP while keeping `data`, `policy.pth`, `policy.optimizer.pth`, `pytorch_variables.pth`, `system_info.txt`, and `_stable_baselines3_version` at the archive root.

## Reported metric caveats

The final report describes preliminary target acquisition above 95%, typical successful episodes of 8-15 seconds, and a 0.6 m softened evaluation radius. Individual notebook branches also contain 0.25 m and 0.3 m termination thresholds. These values belong to different experiment versions and should not be treated as one identical benchmark.

The hardware model's 100% validation accuracy is limited to the controlled air-versus-banana dataset. It should not be interpreted as general hazardous-gas detection accuracy.

## Hardware data consistency

The original collection sketch prints `CH4,CO,Odor,CH2O`, while the final CSV files and Edge Impulse model use `ETOH,Odor,CH4,VOC`. Before collecting new data:

1. Verify which physical sensor is connected to each ADC channel.
2. Standardize the Arduino pin mapping.
3. Use the same CSV column order during training.
4. Preserve that order in the inference feature buffer.

## Files intentionally stored as release assets

The original PowerPoint presentation and 1080p demo video are attached to the GitHub `v1.0.0` release rather than committed as ordinary Git blobs. This preserves all submission artifacts while keeping the repository clone practical and avoiding GitHub's per-file limit.

