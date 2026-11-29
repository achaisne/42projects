# 42dslr

A Python toolkit for exploring Hogwarts student data and predicting house assignments with logistic regression. The training and test CSV files are included.

## Installation

You need Python 3 with `venv` and Make. From this project directory, run:

```bash
cd src
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirement.txt
```

## Usage

From [`src/`](src/), run any of the following targets. Train the model before generating predictions.

```bash
make describe
make plot
make train
make predict
```

The first two targets show feature statistics and plots. The last target writes the predicted houses to `houses.csv`.
