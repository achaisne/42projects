# 42leaffliction

A Python project for classifying plant leaf images. It analyzes class distributions, prepares image datasets, and trains a model for prediction.

## Installation

You need Python 3 with `venv` and Make. The default target creates a virtual environment and installs the listed dependencies.

```bash
cd src
make
```

Place your dataset in `data/images/` under [`src/`](src/), with one subdirectory per class. Supply your own dataset. The first training run downloads pretrained ResNet-18 weights if they are absent from the local cache.

## Usage

From `src/`, inspect the dataset, transform the images, and train the model:

```bash
make distribution
make transformation
make train EPOCHS=1 BATCH_SIZE=16
```

Run prediction with an image stem from your transformed dataset. Replace the example path with your own and omit the file extension.

```bash
make predict IMG_STEM="data/images_transformed/Apple_Black_rot/image (1)"
```
