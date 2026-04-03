from Gaudi.Configuration import ApplicationMgr, INFO
from Configurables import THistSvc
from Configurables import TestV0Producer, V0Finder

# ── Histogram service ─────────────────────────────────────────────────────────
histSvc = THistSvc()
histSvc.Output = ["output DATAFILE='v0_validation.root' OPT='RECREATE'"]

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
ApplicationMgr(
    TopAlg      = [producer, finder],
    EvtSel      = "NONE",
    EvtMax      = 1000,
    ExtSvc      = [histSvc],
    OutputLevel = INFO,
)
