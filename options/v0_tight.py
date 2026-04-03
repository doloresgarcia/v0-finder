from Gaudi.Configuration import ApplicationMgr, INFO
from Configurables import THistSvc
from Configurables import TestV0Producer, V0Finder

# Tight MassCut validation: MassCut=5 MeV (half the default 10 MeV)
histSvc = THistSvc()
histSvc.Output = ["output DATAFILE='v0_tight.root' OPT='RECREATE'"]

producer = TestV0Producer("TestV0Producer")
producer.OutputCollection = ["SiTracks"]
producer.NDecays = 100

finder = V0Finder("V0Finder")
finder.InputCollection  = "SiTracks"
finder.OutputCollection = "V0Candidates"
finder.MaxDCA   = 1.0           # mm
finder.MassCut  = 5.0           # MeV  (tighter than default 10 MeV)

ApplicationMgr(
    TopAlg      = [producer, finder],
    EvtSel      = "NONE",
    EvtMax      = 1000,
    ExtSvc      = [histSvc],
    OutputLevel = INFO,
)
