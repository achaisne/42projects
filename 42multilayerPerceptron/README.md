# 42multilayerPerceptron

A C++ implementation of a multilayer perceptron with tools for preparing datasets, training a model with backpropagation, and running inference.

## Installation

You need a C++17 compiler and Make. Training also uses a Python plotting script that requires pandas and Matplotlib.

```bash
cd src
make
python3 -m venv .venv
source .venv/bin/activate
python -m pip install pandas matplotlib
```

## Usage

From [`src/`](src/), create a dataset object, train a model, then run inference. Replace the example CSV paths with your dataset and inference input. Both files must be headerless and contain an ID, a diagnosis (`M` or `B`), and the same numeric feature columns in the same order.

```bash
./data.out training.csv dataset.obj
./train.out dataset.obj model.obj
./infer.out dataset.obj model.obj inference.csv
```
