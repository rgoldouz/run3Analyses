import gzip
import json

path = "Run3SF/JME/Run3-24CDEReprocessingFGHIPrompt-Summer24-NanoAODv15/latest/fatJet_jerc.json.gz"

with gzip.open(path, "rt") as f:
    data = json.load(f)

for corr in data["corrections"]:
    print(f"{corr['name']}")
    print("  Inputs:")
    for inp in corr["inputs"]:
        print(f"    - {inp['name']}: {inp['type']} -- {inp['description']}")
    print(f"  Output: {corr['output']['name']} ({corr['output']['type']})")
