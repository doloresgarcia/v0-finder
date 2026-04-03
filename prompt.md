# Algorithm Prompt

Create a Gaudi algorithm that finds V0 candidates (K0s and Lambda) from a
collection of reconstructed tracks. The algorithm should:

- Read a collection of edm4hep::TrackCollection (input collection name
  configurable via property, default: "SiTracks")
- Loop over all pairs of oppositely-charged tracks
- For each pair, compute the distance of closest approach (DCA) and the
  invariant mass under the K0s hypothesis (pi+pi-, PDG mass 497.6 MeV)
  and the Lambda hypothesis (p+pi-, PDG mass 1115.7 MeV)
- Accept a pair as a V0 candidate if:
    - DCA < m_maxDCA (Gaudi::Property<float>, default 1.0 mm)
    - Invariant mass within m_massCut (Gaudi::Property<float>, default 10 MeV)
      of either the K0s or Lambda nominal mass
- Write accepted candidates to an edm4hep::ReconstructedParticleCollection
  (output collection name configurable, default: "V0Candidates")
- Use Gaudi::Algorithm pattern (not functional) since it needs ITHistSvc
- Book two TH1F histograms via ITHistSvc:
    - "ks_mass": K0s invariant mass spectrum, 100 bins, 400-600 MeV
    - "lambda_mass": Lambda invariant mass spectrum, 100 bins, 1080-1160 MeV

Also create a companion algorithm TestV0Producer that:
- Inherits from k4FWCore::Producer
- Generates synthetic K0s -> pi+pi- and Lambda -> p+pi- decays as
  edm4hep::MCParticleCollection (output: "MCParticles")
- Creates m_nDecays (Gaudi::Property<int>, default 100) K0s per event,
  each with a random momentum between 1-10 GeV, decayed isotropically
- Adds an equal number of Lambda -> p+pi- decays
- This producer exists solely to provide test input so the full pipeline
  can be built and validated without external data files

The steering file should run both algorithms together: TestV0Producer
feeds MCParticles, and V0Finder reads from them (or a bridging step if
the types don't match directly). Write output to "v0_output.root".

