# Artifacts for TELO submission: Interpretable Continuous Reinforcement Learning with Hierarchical Genetic Programming and Quality-Diversity

## Repository content

This repository contains both the data used in the article and the source code to reproduce the results or test the saved data.

The article tests six main configurations of MAPLE on five MuJoCo environments.

The six configurations are:

* MAPLE using Tournament selection without crossover;
* MAPLE using Tournament selection with crossover;
* MAPLE using MAP-Elites with FeetContact descriptors with crossover;
* MAPLE using MAP-Elites with ActionValues descriptors with crossover;
* MAPLE using MAP-Elites with NbInstructions descriptors with crossover;
* MAPLE using MAP-Elites with ActionValues and NbInstructions descriptors with crossover.

The five MuJoCo environments are:

* Hopper;
* Walker2D;
* Half Cheetah;
* Ant;
* Humanoid.

Two additional experiments are performed:

* An ablation study on the archive size of MAPLE using MAP-Elites with ActionValues descriptors on the Humanoid, with three additional archive sizes;
* MAPLE using Novelty Search with Local Competition (NSLC) with each of the three descriptors, on both the Walker2D and Humanoid environments.

## Data from the article

The data used in the article is stored in the `article_results` folder and contains the following folders/files:

* `articleLogs`: raw training logs from the training of the five MuJoCo environments. The largest files, such as the raw archive logs, are not in this repository due to storage constraints, but are in `FullData.zip` (see [Full data](#full-data));
* `exported_results`: results and figures used in the article;
* `videoLabCompressed`: videos showing the behaviors achieved by MAPLE on the MuJoCo environments;
* `results.ipynb`: notebook creating the figures and tables of the article from the CSV files;
* `dataExtraction`: Python scripts creating the CSV files from the logs;
* `data.csv`: main data extracted from the raw training logs;
* `dataArchive.csv`: archive-specific data extracted from the raw training logs;
* `dataQDScores.csv`: QD-Score and Coverage of the archives during training;
* `feetContactArchive`: feet contact values of the individuals of the Walker2D archives, used to create `dataMapElitesMapping.csv`;
* `dataMapElitesMapping.csv`: data used to map one archive into another (Fig. 8 and 19 to 23);
* `sumup_rl_results.csv`: data from PPO and SAC training, the DRL methods trained with Stable-Baselines3.

In `articleLogs`, each environment has one folder per experiment:

| Folder | Method in the article |
|---|---|
| `TOURNAMENT_CLASSIC_HALF` | Initial version of MAPLE, with programs added and removed (appendix) |
| `TOURNAMENT_CROSSOVER` | Tourn |
| `MAP_ELITES_FEET_CONTACT` | ME with FC |
| `MAP_ELITES_ACTION_VALUES` | ME with AV |
| `MAP_ELITES_NB_INSTR` | ME with NI |
| `MAP_ELITES_ACTION_VALUES__NB_INSTR` | ME with AV+NI |
| `MAP_ELITES_ACTION_VALUES_s1000`, `_s2000`, `_s10000` | ME with AV, other archive sizes (Humanoid, appendix) |
| `NOVELTY_FeetContact`, `_ActionValues`, `_NbInstr` | NSLC (Walker2D and Humanoid, appendix) |

### Full data

The CSV files are enough to create all the figures. The complete logs are only needed to rebuild `data.csv`, `dataArchive.csv` and `dataQDScores.csv` (see [Rebuilding the CSV files](#rebuilding-the-csv-files)). They are provided in `FullData.zip` (12 GB, 40 GB once extracted), which must be extracted at the root of the repository. It will be published on Zenodo with the final version of this artifact, and the link will be added here.

## Other files and folders

The other files/folders concern the reproduction of the results:

* `bin`: folder where the executables are generated;
* `lib`: folder where the Gegelati and MuJoCo libraries are stored;
* `logs`: folder where the training logs are output by default;
* `mujoco_models`: folder where the XML files for the MuJoCo agent models are stored;
* `scripts`: folder containing scripts to install Gegelati, MuJoCo, and the MuJoCo renderer;
* `src`: source code;
* `.gitignore`;
* `CMakeLists.txt`;
* `params_0.json`: parameter file used by Gegelati, already configured with the parameters necessary to reproduce the results (see also [Exact parameters](#exact-parameters));
* `requirements.txt`: Python packages used by the notebooks;
* `LICENSE`: license of the code;
* `README.md`: this file.

The results have only been obtained on Linux, so we have not tested the code on macOS or Windows. Gegelati is cross-platform, but compatibility issues may arise with MuJoCo.

### Build tools

The build process of GEGELATI relies on [cmake](https://cmake.org) to configure a project for a wide variety of development environments and operating systems. Install [cmake](https://cmake.org/download/) on your system before building the library.

The project also needs a C++17 compiler, `git`, `wget`, GLFW, GLEW, OpenGL and X11. `ffmpeg` is only needed to export videos. On Ubuntu 22.04, everything can be installed with:

```shell
sudo apt install build-essential cmake git wget libglfw3-dev libglew-dev libgl1-mesa-dev libx11-dev libxrandr-dev libxxf86vm-dev libxinerama-dev libxcursor-dev ffmpeg
```

Then, clone the repository and install Gegelati and MuJoCo:

```shell
git clone https://github.com/QuentinVacher-rl/TELO-MAPLE-MAPELITES.git
cd TELO-MAPLE-MAPELITES
./scripts/install_gegelati.sh
./scripts/install_mujoco.sh
```

Then, you can compile the project using CMake:

```shell
cd bin
cmake -DCMAKE_BUILD_TYPE=Release ..  
cmake --build .
cd ..
```

Two executables should be generated in `bin/Release`:

* `mujoco`: for training MAPLE on MuJoCo;
* `renderMujoco`: for testing and rendering trained individuals.

### With Docker

The `Dockerfile` does all the steps above. It can be used for training and for obtaining the scores of the saved policies, without visualization:

```shell
docker build -t telo-maple .
docker run --rm -v "$(pwd)/logs:/telo/logs" telo-maple ./bin/Release/mujoco -u hopper -d ActionValues
docker run --rm -v "$(pwd)/article_results:/telo/article_results" telo-maple ./bin/Release/renderMujoco -v 2 -u ant -d article_results/articleLogs/ant/MAP_ELITES_NB_INSTR/archiveDots_NbInstr/out_best_896.5.p4.ant.dot
```

## Reproducing the results

The `mujoco` executable can be run with the following options:

```shell
./bin/Release/mujoco -h
Usage: ./bin/Release/mujoco [options]

Options:
  -s <seed>                 Random seed (default: 0)
  -p <jsonFile>             Parameter file (default: params_0.json)
  -l <folder>               Logs folder (default: logs)
  -u <useCase>              MuJoCo use case (default: 'hopper')
  -x <xmlFile>              MuJoCo XML file (default: 'mujoco_models/<usecase>.xml')
  -t <nbThreads>            Number of threads (default: value of the parameter file)
  -g <saveAllGenDotFiles>   Save all generation DOT files, can be expensive for memory on long trainings (1 or 0, default: 1)
  -d <descriptorTypeStr>    Descriptor types: 'ActionValues', 'NbInstr', 'FeetContact' (default: 'None', is tournament selection). Multiple can be used if separated by commas like 'ActionValues,NbInstr'
  -r <reproduceResults>     Reproduce TELO results: overrides nbActionEdgeInit, nbGenerations and stepValidation of the parameter file (1 or 0, default: 1)
  --cvt <useCVT>            Use CVT Map-Elites (1 or 0, default: 1)
  --scvt <sizeCVT>          CVT archive size (default: 1000, or 3000 for ant and 5000 for humanoid when reproducing TELO results)
  --neighbors <nbNeighbors> Number of neighbors allowed when using NoveltySearch with/without Local Competition (default: 10)
  -a <archiveValues>        Archive values if not using CVT
  -h, --help                Display this help message
```

The configuration is already set to make it easy to reproduce the results from the article.

* The **use case** defines the MuJoCo environment;
* The **descriptor type** indicates the descriptor to use. If none is set, tournament selection is used.
* The **archive size** is set automatically to the values of the article: 3000 for Ant, 5000 for Humanoid and 1000 for the others. Use `--scvt` to change it.
* The options `-r`, `-g` and `--cvt` expect `1` (yes) or `0` (no).
* By default, the number of generations, the validation interval and the number of action programs (`nbActionEdgeInit`) are set to the values of the article, and a warning is printed when they replace a value of the parameter file. Use `-r 0` to keep the values of the parameter file. In that case, `nbActionEdgeInit` must be the number of actions of the environment (3 for Hopper, 6 for Walker2D and Half Cheetah, 8 for Ant, 17 for Humanoid).
* Use `-t` to set the number of threads. By default, the value of `nbThreads` in the parameter file is used (16 in `params_0.json`).

### Compute time

The article was trained with 16 to 64 threads. The median time of one run on 64 threads is about 2 hours for Hopper, 5 for Walker2D, 4 for Half Cheetah, 23 for Ant and 8 for Humanoid. Each experiment has 10 runs.

By default, the whole population is saved at every generation, which can take several GB per run (about 18 GB for Humanoid). Use `-g 0` to save only the best individuals.

### Reproducibility

The logged results may differ slightly from those reported in the article, as the results do not appear to be fully portable across different operating systems.
The results are deterministic when executed on the same operating system, but may vary across different operating systems. Gegelati is tested for full portable determinism. However, the MuJoCo documentation states that “Exact reproducibility is only guaranteed within a single version, on the same architecture” (see [mujoco](https://github.com/google-deepmind/mujoco/blob/main/doc/computation/index.rst)).


## Testing the article results

The `renderMujoco` executable can be used to test and visualize the results from the article with the following options.

```shell
./bin/Release/renderMujoco -h
Usage: ./bin/Release/renderMujoco [options]

Options:
  -d <dotFile>              Dot file of the individual tested
  -s <seed>                 Random seed (default: 0)
  -p <jsonFile>             Parameter file (default: params_0.json)
  -u <useCase>              MuJoCo use case (default: 'hopper')
  -x <xmlFile>              MuJoCo XML file (default: 'mujoco_models/<usecase>.xml')
  -v <speedRender>          Type of render: 0-default speed, 1-fast speed, 2-no visual (default: 0)
  -z <cameraFixed>          Camera is fixed on the agent by default (1 or 0, default: 1)
  -f <pathVideo>            Save the render video if a folder path is given (default: '')
  -c <genCode>              Generate C code of the individual, used notably for interpretability (1 or 0, default: 0)
  -e <printData>            Generate a csv file of the action/states values of the episode (1 or 0, default: 0)
  -h                        Display this help message
```

Visualization requires a display:

* **Linux with a desktop**: nothing to do.
* **Windows with WSL**: if no window opens, install [VcXsrv](https://sourceforge.net/projects/vcxsrv/), then run:

  ```shell
  ./scripts/scriptServerMujoco.sh
  export DISPLAY=:0
  ```

* **No display (server, Docker)**: use `-v 2` to obtain the score without visualization.

This should achieve a score of 5393.11 on the Humanoid:

```shell
./bin/Release/renderMujoco -u humanoid -d article_results/articleLogs/humanoid/MAP_ELITES_ACTION_VALUES/archiveDots_ActionValues/out_best_2730.5.p4.humanoid.dot
```

This should achieve a score of 3593.81 on the Ant:

```shell
./bin/Release/renderMujoco -u ant -d article_results/articleLogs/ant/MAP_ELITES_NB_INSTR/archiveDots_NbInstr/out_best_896.5.p4.ant.dot
```

## Running the analysis

The notebook and the scripts of `article_results` were tested with Python 3.12:

```shell
pip install -r requirements.txt
cd article_results
jupyter notebook results.ipynb
```

`results.ipynb` reads the CSV files and writes the figures in `exported_results`. It has one section per figure and table, named as in the article:

| Article | File in `exported_results` |
|---|---|
| Fig. 5 | `mapleTrainingResults.pdf` |
| Fig. 6 | `mapElitesBoxPlot.pdf` |
| Fig. 7 | `QD-Score.pdf`, `Coverage.pdf` |
| Fig. 8 | `archive/archive_seed5_*.pdf` |
| Fig. 9 | `mainBoxPlot.pdf` |
| Fig. 11, 12 | `nbActionPrograms.pdf`, `WithOrWithoutCrossover.pdf` |
| Fig. 13, 14 | `pvalues.pdf`, `effectiveSize.pdf` |
| Fig. 15 | `featureSelection.pdf` |
| Fig. 16, 17 | `archiveSizesAS.pdf`, `noveltySearch.pdf` |
| Fig. 18 | `distanceCorrelationHumanoid.pdf` |
| Fig. 19 to 23 | `archive/archive_allSeeds_*.pdf` |
| Tables 2 and 3 | printed in the notebook |

The fonts may differ from the article, depending on those installed.

### Rebuilding the CSV files

The CSV files are already provided. They can be rebuilt with the scripts of `article_results/dataExtraction`:

| Script | Files created | Data needed |
|---|---|---|
| `extract_data.py` | `data.csv`, `dataArchive.csv` | `FullData.zip` |
| `extract_qd_scores.py` | `dataQDScores.csv` | `FullData.zip` |
| `extract_archive_mapping.py` | `dataMapElitesMapping.csv` | `feetContactArchive` (in this repository) |

```shell
python article_results/dataExtraction/extract_data.py
```

By default, the files of `article_results` are replaced. Use `-o <folder>` to write them in another folder. If some logs are missing, nothing is written. With `--cells`, `extract_qd_scores.py` also creates `dataArchiveCells.csv`, which contains the score of each archive cell every 50 generations (about 520 MB). It is not used by the notebook.

## Notes on the experiments of the article

### Exact parameters

Each folder of `article_results/articleLogs` contains the exact parameter file used for the experiment (`exported_params.*.json`). It can be given with `-p`, along with the descriptor:

```shell
./bin/Release/mujoco -u hopper -d ActionValues -s 0 -p article_results/articleLogs/hopper/MAP_ELITES_ACTION_VALUES/exported_params.hopper.p4.json
```

For the experiments with Novelty Search with Local Competition (NSLC), the article uses 20 neighbors, while the default value is 10. `--neighbors 20` must be given:

```shell
./bin/Release/mujoco -u walker2d -d FeetContact --neighbors 20 -s 0 -p article_results/articleLogs/walker2d/NOVELTY_FeetContact/exported_params.walker2d.p0.json
```

These files also contain the number of threads used (`nbThreads`), which can be adapted to your machine with `-t`.

### Known differences with the article

The article is still under review. These points can be corrected in its final version.

* **Initial program size**: programs are initialized with 1 to 20 instructions. The article says 10, which is the average.
* **Tournament selection**: the population contains 1000 individuals. At each generation, the best 500 are kept (`ratioSavedRoots = 0.5`) and 500 new ones are created, whereas MAP-Elites creates 1000. This will be changed but, considering the convergence of the runs, we do not expect the results to change.
* **Evaluations per individual**: surviving individuals are re-evaluated until they reach at least 20 episodes (`maxNbEvaluationPerPolicy = 20`). In the article, two experiments (ActionValues descriptors on Hopper and Walker2D) used a limit of 3 instead, so their individuals were evaluated on 3 episodes only and never re-evaluated. These two experiments were rerun with the limit of 20, with 10 seeds each. The logs, `data.csv`, `dataArchive.csv`, `dataQDScores.csv` and the figures created from these files now use the new runs, so the results of these two experiments differ from the article.
* **Humanoid with tournament selection**: 30 runs were made instead of 10. The 20 additional runs were launched to check whether the tournament could sometimes reach the high scores obtained with MAP-Elites. None did: the best run reaches 1088. The article reports 860.6 (67), computed from 29 of these runs, because a corrupted line in the log of seed 15 prevented it from being loaded. This is fixed: `data.csv` and the figures of `exported_results` now use the 30 runs, with a score of 863.7 (68). It is 845.9 (59) with seeds 0 to 9 only. The figures containing the Humanoid tournament therefore differ slightly from the article, and the p-values change by 0.001 at most, without changing which comparisons are significant.
* **NSLC and archive size experiments** (Fig. 16 and 17): for the NSLC runs and the archive sizes 1000, 2000 and 10000, the scores are training scores, while the other methods use validation scores. During these runs, due to a bug, the validation repeated a single episode instead of 20 different ones, so its scores were not reliable. This is now fixed in the code, and the training was not affected. In `data.csv`, the validation score of these runs is replaced by the training score. In the other experiments, the training score of the best individual is higher than its validation score (by about 1 to 7% on Walker2D and 8 to 18% on Humanoid), so this comparison favors the NSLC runs and these archive sizes. Even so, NSLC is never significantly better than MAP-Elites with the same descriptor, and no other archive size is significantly better than the size of 5000 used in the article (Mann-Whitney U test), so the claims stay valid. Depending on the available resources, we will rerun these experiments.
* **Archive size 10000** (Fig. 16): 6 of the 10 runs stopped before generation 10000 due to a time limit on the HPC cluster (seeds 2, 3, 4, 5, 8 and 9, between generations 8400 and 9735). Their last available generation is used. The figure of the article uses 9 runs, because seed 8 was not loaded correctly. This is fixed: `data.csv` and `archiveSizesAS.pdf` now use the 10 runs, and the mean score goes from 1910.5 to 1838.9.
* **Humanoid observations**: the observation space has 376 dimensions, not 348. This is only a typo in the article.

### How some of the data was obtained

* **QD-Score and Coverage** (`dataQDScores.csv`): computed every 50 generations from the raw archive logs. The QD-Score is the sum of the positive scores in the archive, and the Coverage is the proportion of filled cells. The raw archive logs (`archive_*.csv`) are only in `FullData.zip`.
* **Number of instructions** (`data.csv` and `dataArchive.csv`): extracted from the statistics files written during training (`bestPolicyStats.*.md` and `archiveStats_*`), which are also only in `FullData.zip`. The individuals of `dataArchive.csv` are all available as `.dot` files in the `archiveDots_*` folders.
* **Archive mapping** (`dataMapElitesMapping.csv`): the individuals of the Walker2D archives, saved as `.dot` files, were run in render mode for 20 episodes. Each file of `feetContactArchive` gives, for each cell of an archive, the average score and feet contact values.
* **Input features used on Ant** (`featureSelection.pdf`): counted by hand from the policies. For each run with the NbInstructions descriptor, the policy is the one with the fewest instructions among those within 5% of the best score of the archive, which is why the scores differ from the training logs. The policies are, in the order of the figure, `out_best_<id.seed>.p4.ant.dot` with `<id>`: 28.3, 2634.2, 397.5, 217.4, 1783.0, 749.9, 597.7, 873.1, 1773.8 and 2398.6. The individuals were decoded by hand, starting from the code generated by Gegelati.
* **Distances between Humanoid behaviors** (`distanceCorrelationHumanoid.pdf`): the six points written in the notebook are the ActionValues descriptors (one value per action) of the six archive cells containing the viable individuals, from the run with the ActionValues descriptor and seed 5 (cells 779, 1149, 2730, 3008, 3776 and 3857).
* **Comparison with Gymnasium**: the C++ environments use the MuJoCo library and the XML models of Gymnasium (only the camera and the colors differ, for Hopper and Ant). To validate them, policies trained in C++ were manually translated into Python and evaluated in the original Gymnasium environments, with equivalent results.

## License

* **Code**: CeCILL-C license, see `LICENSE`.
* **Data, figures and videos** (`article_results`): [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/).
* **XML models** (`mujoco_models`): from Gymnasium, under the MIT License, see `mujoco_models/LICENSE`.
* **Dependencies**: MuJoCo (Apache 2.0) and Gegelati are not included in this repository. They are downloaded by the installation scripts and keep their own licenses.
