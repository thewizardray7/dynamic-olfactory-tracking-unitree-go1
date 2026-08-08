# Dynamic Olfactory Tracking with Unitree Go1

**A simulation-first navigation framework with a hardware odor-classification prototype**

[![Python](https://img.shields.io/badge/Python-3.10+-3776AB?logo=python&logoColor=white)](https://www.python.org/)
[![MuJoCo](https://img.shields.io/badge/MuJoCo-Quadruped_Simulation-0F766E)](https://mujoco.org/)
[![Stable-Baselines3](https://img.shields.io/badge/Stable--Baselines3-PPO-2563EB)](https://stable-baselines3.readthedocs.io/)
[![ESP32](https://img.shields.io/badge/ESP32-Edge_AI-E7352C?logo=espressif&logoColor=white)](https://www.espressif.com/)
[![Course Project](https://img.shields.io/badge/MUST-CS461_Robotics-111827)](#project-context)

![System overview](assets/system-overview.png)

This repository contains Group 10's complete robotics course project on autonomous odor-source tracking with a Unitree Go1 quadruped. The project combines physically grounded MuJoCo simulation, wind-aware robotic olfaction, heuristic and reinforcement-learning controllers, and an embedded electronic-nose prototype.

The central engineering problem is coupled: a robot must infer source direction from sparse, noisy odor observations while simultaneously maintaining stable legged locomotion. The system therefore uses a simulation-first workflow for control development and a hardware-oriented sensing pipeline for future deployment.

## Project Highlights

- Built a MuJoCo environment around the 12-actuator Unitree Go1 model from MuJoCo Menagerie.
- Modeled a three-dimensional, wind-aware Gaussian odor plume with lateral and vertical dispersion and sensor noise.
- Designed a biomimetic virtual nostril array that converts spatial concentration differences into directional cues.
- Implemented an interpretable trot-gait heuristic with odor-guided steering as a baseline.
- Trained PPO policies using gait priors, residual control, reward shaping, reset settling, action clipping, posture penalties, and stochastic evaluation.
- Logged videos, trajectories, distance-to-source curves, odor values, steering signals, and stability diagnostics.
- Collected 642 real four-channel gas-sensor samples across air and banana classes.
- Exported a quantized Edge Impulse classifier for Arduino/ESP32 deployment.
- Preserved trained Stable-Baselines3 model artifacts and approximately 72 million-step training-curve exports.

## Full Project Artifacts

| Artifact | Access |
| --- | --- |
| Final report | [Robotics Final Report](reports/Robotics%20Final%20Report%20for%20Group%2010.pdf) |
| Project proposal | [Robotics Project Proposal](reports/Robotics%20Project%20Proposal%20Report%20for%20Group%2010.pdf) |
| Presentation | [Download from the v1.0.0 release](https://github.com/thewizardray7/dynamic-olfactory-tracking-unitree-go1/releases/download/v1.0.0/Robotics-Presentation-Group-10.pptx) |
| Demo video | [Download the 1080p demo](https://github.com/thewizardray7/dynamic-olfactory-tracking-unitree-go1/releases/download/v1.0.0/Robotics-Optional-Demo-Video-Group-10.mp4) |
| Release page | [v1.0.0 complete submission](https://github.com/thewizardray7/dynamic-olfactory-tracking-unitree-go1/releases/tag/v1.0.0) |

The 2 minute 23 second demo includes the electronic-nose classification workflow, physical prototype movement, and a successful reinforcement-learning simulation episode.

![Demo preview](assets/demo-preview.jpg)

## System Architecture

```mermaid
flowchart LR
    A["Unitree Go1 state<br/>pose, velocity, joints"] --> D["Controller"]
    B["Wind-aware 3D<br/>Gaussian plume"] --> C["Virtual nostril array"]
    C --> D
    D --> E["12 joint commands"]
    E --> F["MuJoCo dynamics"]
    F --> A
    F --> G["Videos, trajectories,<br/>metrics and diagnostics"]

    H["Four-channel gas sensors<br/>ETOH, Odor, CH4, VOC"] --> I["ESP32 ADC sampling"]
    I --> J["Quantized Edge Impulse model"]
    J --> K["Air / Banana probability"]
    K -. "future hardware-in-the-loop input" .-> D
```

The current project validates simulation-side tracking and hardware-side odor recognition as two connected development tracks. Full closed-loop deployment of live gas readings onto the physical Go1 remains future work.

## Simulation

### MuJoCo Go1 Environment

The simulation loads the open-source Unitree Go1 MJCF asset and preserves its four-leg structure:

- Front left, front right, rear left, and rear right legs.
- Hip, thigh, and calf actuation on each leg.
- 12 joint actuators in total.
- Base pose, quaternion, linear/angular velocity, joint positions, and joint velocities.
- RGB rendering, trajectory logging, CSV export, and video generation.

The portable Colab notebooks automatically clone [MuJoCo Menagerie](https://github.com/google-deepmind/mujoco_menagerie) and load `unitree_go1/scene.xml`.

### Wind-Aware Odor Model

For a query point `p`, source `s`, and unit wind direction `w`, the plume decomposes the relative position into downwind and crosswind components. Concentration combines:

- Exponential downwind decay.
- Gaussian lateral dispersion.
- Gaussian vertical dispersion.
- A weak upwind signal for search behavior.
- Small random perturbations to avoid an unrealistically smooth field.

Representative parameters in the gait-prior notebook include `wind_dir=[1.0, 0.15, 0.0]`, `sigma_cross=0.45`, `sigma_vertical=0.14`, `length_scale=2.0`, and `noise_std=0.002`.

### Virtual Nostril Array

The simulation places odor probes around the front of the robot. The final gait-prior environment uses four body-fixed offsets:

| Sensor | Offset in robot frame |
| --- | --- |
| Left | `[0.18, 0.05, 0.00]` |
| Right | `[0.18, -0.05, 0.00]` |
| Up | `[0.18, 0.00, 0.05]` |
| Down | `[0.18, 0.00, -0.05]` |

After transforming these points into world coordinates, `C_left - C_right` provides a steering cue and `C_up - C_down` provides an additional spatial-alignment cue. The heuristic notebook also includes a fifth center sensor.

## Control Methods

### Heuristic Baseline

The baseline controller combines a diagonal trot pattern with odor-guided steering:

- Front-left and rear-right legs share one phase.
- Front-right and rear-left legs use the opposite phase.
- The cycle is divided into stance and swing phases.
- Left-right odor differences bias the turn command.
- Heading error provides a smaller source-facing correction.
- Speed, stance width, joint targets, and steering are bounded for stability.

This controller verifies the plume, sensing geometry, gait logic, renderer, and logging pipeline before reinforcement learning is introduced.

### PPO with Gait Prior and Residual Control

The main report describes a `Go1OdorGaitPriorEnv` with:

| Component | Configuration |
| --- | --- |
| Algorithm | Proximal Policy Optimization |
| Library | Stable-Baselines3 |
| Policy | MLP |
| Observation | 44 dimensions |
| Action | 17 dimensions |
| Network | `[256, 256]` hidden units |
| Initial learning rate | `3e-4` |
| Discount / GAE | `gamma=0.99`, `gae_lambda=0.95` |
| Action range | `[-1, 1]` |
| Frame skip | 2 |
| Maximum episode | 700 steps |

The first five action dimensions modulate speed, turning, step height, stance width, and body pitch. The remaining 12 dimensions provide small residual joint corrections on top of a conservative trot gait.

The saved 24-hour PPO artifacts represent a later experimental branch:

- 45 features per frame, stacked over four frames.
- 12 bounded residual joint actions.
- Randomized source positions and wind directions.
- 100-step reset settling.
- 15-second episode horizon and 0.3 m terminal distance.
- Stable-Baselines3 2.8.0, Python 3.10.20, PyTorch 2.11.0, and Gymnasium 1.2.3.

Both variants are retained because they document the evolution from a structured gait-modulation policy to a longer-running residual-control experiment.

### Reward and Stabilization

The reward combines:

- Distance reduction toward the source.
- Increase in mean odor concentration.
- Forward-motion and survival rewards.
- Success bonus near the source.
- Action-magnitude and action-rate penalties.
- Roll/pitch posture penalty.
- Stuck and tipping penalties.

Stability mechanisms include safe nominal resets, a startup standing phase, a conservative base gait, small residual scaling, actuator-range clipping, action clipping, fall detection, softened goal regions, and optional stochastic inference to break symmetric deadlocks.

![Success and failure analysis](assets/success-failure-analysis.png)

## Hardware Odor Classification

The hardware prototype uses four analog channels sampled by an Arduino/ESP32-compatible board:

```
ETOH, Odor, CH4, VOC
```

The raw ADC vector is passed directly to a quantized Edge Impulse classifier with two output classes: `air` and `banana`.

### Dataset

| Class | Samples | Mean ETOH | Mean Odor | Mean CH4 | Mean VOC |
| --- | ---: | ---: | ---: | ---: | ---: |
| Air | 317 | 365.56 | 1864.56 | 1330.38 | 3107.58 |
| Banana | 325 | 1216.43 | 2069.75 | 1373.79 | 3221.19 |

Banana samples produced a substantially higher ETOH response and moderately higher Odor and VOC readings in the controlled collection setup.

### Embedded Model

| Setting | Value |
| --- | --- |
| Training cycles | 120 |
| Learning rate | 0.0005 |
| Validation split | 20% |
| Batch size | 32 |
| Model | Quantized int8 |
| Export | Arduino library |
| Inference engine | Edge Impulse EON Compiler |
| Estimated inference time | 1 ms |
| Estimated peak RAM | 1.4 KB |
| Estimated flash | 14.4 KB |

The final controlled validation reported 100% accuracy for the two collected classes. This is a proof of concept, not a real-world hazardous-gas benchmark: the dataset is small, single-session conditions are limited, and real sensors introduce delay, drift, humidity sensitivity, and cross-sensitivity.

![Hardware classification results](assets/hardware-classification-results.png)

## Results

### Simulation

- PPO training curves cover approximately 72 million configured environment steps.
- The preserved `best-model` metadata records a 48 million-step checkpoint.
- Preliminary target acquisition was reported above 95% under the tested setup.
- Typical successful episodes were reported at approximately 8-15 seconds.
- Reset settling removed the early initialization-explosion failure.
- The dominant remaining failure modes were falling, excessive roll/pitch, weak local odor gradients, crosswind drift, and failure to reacquire the plume.

These figures are preliminary. The final report explicitly notes that a rigorous benchmark should record exact episode counts, seeds, randomized initial conditions, source locations, wind directions, and plume noise.

### Hardware

- 642 total air/banana samples across four ADC channels.
- 100% validation accuracy and 1.00 weighted precision, recall, F1, and AUC in the controlled two-class experiment.
- Estimated 1 ms embedded inference using a quantized int8 model.
- Preliminary mango experiments reached only about 70-80%, demonstrating limited class and condition generalization.
- A front-mounted sensor payload shifted the prototype's center of mass and degraded stable forward motion, motivating mechanical redesign and controller retuning.

## Repository Structure

```text
.
├── assets/                         README figures and demo preview
├── data/                           Air and banana four-channel ADC samples
├── docs/                           Reproduction and artifact notes
├── hardware/
│   ├── arduino/
│   │   ├── collect/                Raw sensor data collection sketch
│   │   └── inference/              Real-time Edge Impulse inference sketch
│   └── edge-impulse/
│       └── new_inferencing/        Exported model and inference SDK
├── models/
│   ├── best-model/                 PPO checkpoint and optimizer state
│   └── ppo-go1-odor-v6-24h-final-v2/
├── notebooks/
│   ├── go1_mujoco_odor_tracking_colab.ipynb
│   ├── go1_mujoco_rl_gait_prior_antiroll_colab.ipynb
│   ├── train.ipynb
│   └── test.ipynb
├── reports/                        Proposal and final IEEE-style report
├── results/training-curves/        TensorBoard scalar exports
├── CITATION.cff
├── NOTICE.md
└── requirements.txt
```

## Quick Start

### Recommended: Google Colab

Open either portable notebook and run all cells:

- [Heuristic odor tracking in Colab](https://colab.research.google.com/github/thewizardray7/dynamic-olfactory-tracking-unitree-go1/blob/main/notebooks/go1_mujoco_odor_tracking_colab.ipynb)
- [PPO gait-prior odor tracking in Colab](https://colab.research.google.com/github/thewizardray7/dynamic-olfactory-tracking-unitree-go1/blob/main/notebooks/go1_mujoco_rl_gait_prior_antiroll_colab.ipynb)

Generated videos, GIFs, CSV trajectories, and diagnostic plots are written to `/content/outputs`.

### Local Python Environment

```bash
python3.10 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
git clone --depth=1 https://github.com/google-deepmind/mujoco_menagerie.git external/mujoco_menagerie
```

Update the Menagerie path in the selected notebook for your machine. The original `train.ipynb` and `test.ipynb` preserve the Linux workstation paths used during the project and therefore require local path changes before execution.

### Arduino/ESP32 Inference

1. Install the exported `hardware/edge-impulse/new_inferencing` folder as an Arduino library.
2. Open `hardware/arduino/inference/inference.ino`.
3. Select the ESP32-compatible board and verify the analog pin mapping.
4. Preserve the exact model feature order: `ETOH, Odor, CH4, VOC`.
5. Upload the sketch and monitor predictions at 115200 baud.

The original collection sketch labels its channels `CH4, CO, Odor, CH2O`, whereas the final CSV/model order is `ETOH, Odor, CH4, VOC`. Confirm the physical pin-to-sensor mapping before collecting new data.

See [Reproduction Notes](docs/REPRODUCTION.md) for environment compatibility, model loading, and known limitations.

## Project Context

This was a four-person Group 10 project for **CS461 EX1 Robotics** in the Major of Artificial Intelligence, Faculty of Innovation Engineering, Macau University of Science and Technology.

**Authors:** Liu Chang, Wang Jianyu, Jian Shengtian, and Zhou Tiancheng.

The repository is published as a complete academic and portfolio record of the team's work. It does not imply sole authorship by the repository owner.

## Limitations and Next Steps

- The tracking controller is validated primarily in simulation.
- The Gaussian plume simplifies real turbulence, obstacles, ventilation, and time-varying airflow.
- The current task uses one source and relatively flat terrain.
- The hardware classifier covers only two controlled odor classes.
- Sensor latency, calibration, humidity, drift, and cross-sensitivity require further study.
- Full hardware-in-the-loop control and closed-loop Go1 deployment remain future work.

Planned extensions include randomized benchmarks, dynamic wind, multiple sources, uneven terrain, larger multi-day sensor datasets, safety-aware sim-to-real transfer, payload redesign, and live sensor-to-controller integration.

## Attribution and Use

The project uses or references MuJoCo, MuJoCo Menagerie, Unitree Go1 assets, Stable-Baselines3, Gymnasium, Edge Impulse-generated software, and the PADog educational ecosystem. Their respective licenses and terms remain applicable. See [NOTICE.md](NOTICE.md) and the licenses included inside the generated Edge Impulse SDK.

Unless a file states otherwise, the team-authored course materials are provided publicly for academic review and portfolio demonstration; no additional license for reuse is granted.

