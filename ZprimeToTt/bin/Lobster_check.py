import glob
import os
import subprocess
import sys

base = "/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt"

os.environ["LD_LIBRARY_PATH"] = f".:{base}/lib:{base}/RestFrames/lib:" + os.environ.get("LD_LIBRARY_PATH", "")
os.environ["ROOT_INCLUDE_PATH"] = f"{base}/RestFrames/include:" + os.environ.get("ROOT_INCLUDE_PATH", "")
os.environ.update({
    "ROOTIGNOREMIMES": "1",
    "ROOT_DISABLE_IMT": "1",
    "OMP_NUM_THREADS": "1",
    "MKL_NUM_THREADS": "1",
    "OPENBLAS_NUM_THREADS": "1",
})

subprocess.check_call(["./RunAll"] + sys.argv[1:])

chunks = sorted(f for f in glob.glob("ANoutput*.root") if f != "ANoutput.root")
if chunks:
    subprocess.check_call(["hadd", "-f", "ANoutput.root"] + chunks)
elif not os.path.exists("ANoutput.root"):
    sys.exit("No ANoutput*.root files found.")
