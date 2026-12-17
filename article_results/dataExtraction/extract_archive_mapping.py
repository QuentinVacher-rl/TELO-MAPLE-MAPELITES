"""Create dataMapElitesMapping.csv from the files of feetContactArchive.

These files were obtained by running the individuals of the final Walker2D archives in render mode, for 20 episodes.
Each line gives the average score and feet contact values of the individual of one cell (1000 cells per archive).
"""
import pandas as pd

from common import ARTICLE_RESULTS, createParser, readOutputFolder

env = "walker2d"
nbSeeds = 10

# Name of the archive in the files -> (descriptor, doubleSpecific) in dataMapElitesMapping.csv.
# "double" is the experiment with two archives (ActionValues and NbInstr).
archives = {
    "nbInstr": ("nbInstr", None),
    "actionValues": ("actionValues", None),
    "double.actionValues": ("doubleArchive", "actionValues"),
    "double.nbInstr": ("doubleArchive", "nbInstr"),
}

if __name__ == "__main__":
    output = readOutputFolder(createParser("Create dataMapElitesMapping.csv from the files of feetContactArchive.").parse_args())

    results = []
    for seed in range(nbSeeds):
        for name, (descriptor, doubleSpecific) in archives.items():
            df = pd.read_csv(ARTICLE_RESULTS / "feetContactArchive" / f"feetContactArchive.{seed}.{name}.{env}.csv")
            df = df.rename(columns={"feet 0": "feet0", "feet 1": "feet1"})
            df["env"] = env
            df["descriptor"] = descriptor
            df["seed"] = seed
            df["doubleSpecific"] = doubleSpecific
            results.append(df)

    pd.concat(results).to_csv(output / "dataMapElitesMapping.csv")
