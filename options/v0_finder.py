from Gaudi.Configuration import ApplicationMgr, INFO
from Configurables import THistSvc
from Configurables import TestV0Producer, V0Finder

# ── Histogram service ─────────────────────────────────────────────────────────
# "output" matches the /output/... registration paths in V0Finder::initialize()
histSvc = THistSvc()
histSvc.Output = ["output DATAFILE='v0_output.root' OPT='RECREATE'"]

# ── TestV0Producer ────────────────────────────────────────────────────────────
producer = TestV0Producer("TestV0Producer")
producer.OutputCollection = ["SiTracks"]
producer.NDecays = 100          # 100 K0s + 100 Lambda per event

# ── V0Finder ──────────────────────────────────────────────────────────────────
finder = V0Finder("V0Finder")
finder.InputCollection  = "SiTracks"
finder.OutputCollection = "V0Candidates"
finder.MaxDCA   = 1.0           # mm
finder.MassCut  = 10.0          # MeV

# ── Application manager ───────────────────────────────────────────────────────
# Order in TopAlg is sequential: producer runs first, then finder.
ApplicationMgr(
    TopAlg      = [producer, finder],
    EvtSel      = "NONE",
    EvtMax      = 100,
    ExtSvc      = [histSvc],
    OutputLevel = INFO,
)
