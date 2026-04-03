#ifndef V0FINDER_H
#define V0FINDER_H

#include "Gaudi/Algorithm.h"
#include "GaudiKernel/ITHistSvc.h"
#include "GaudiKernel/SmartIF.h"
#include "k4FWCore/DataHandle.h"
#include "edm4hep/TrackCollection.h"
#include "edm4hep/ReconstructedParticleCollection.h"
#include "TH1F.h"

/**
 * V0Finder: identifies K0s and Lambda candidates from a track collection.
 *
 * Reads an edm4hep::TrackCollection, iterates over all opposite-sign track
 * pairs, applies a DCA cut and invariant-mass windows for K0s and Lambda,
 * fills diagnostic ROOT histograms via ITHistSvc, and writes accepted
 * candidates as an edm4hep::ReconstructedParticleCollection.
 *
 * Pattern: Gaudi::Algorithm — required because persistent TH1F* histogram
 * pointers must be booked in initialize() and filled across many execute()
 * calls.
 */
class V0Finder : public Gaudi::Algorithm {
public:
  V0Finder(const std::string& name, ISvcLocator* svcLoc);

  StatusCode initialize() override;
  StatusCode execute(const EventContext&) const override;
  StatusCode finalize() override;

private:
  // ── Properties (declared BEFORE handles so they are initialised first) ─────
  Gaudi::Property<std::string> m_inputCollection{
      this, "InputCollection", "SiTracks",
      "Name of the input track collection in the event store"};
  Gaudi::Property<std::string> m_outputCollection{
      this, "OutputCollection", "V0Candidates",
      "Name of the output ReconstructedParticle collection"};
  Gaudi::Property<float> m_maxDCA{
      this, "MaxDCA", 1.0f,
      "Maximum |d0_i - d0_j| [mm] for accepting a V0 pair"};
  Gaudi::Property<float> m_massCut{
      this, "MassCut", 10.0f,
      "Half-width of the invariant-mass window [MeV] around K0s or Lambda"};

  // ── Data handles (keys initialised from property values) ──────────────────
  // Declared mutable because execute() is const but DataHandle::get() and
  // createAndPut() are non-const methods.
  mutable k4FWCore::DataHandle<edm4hep::TrackCollection> m_inputHandle{
      m_inputCollection.value(), Gaudi::DataHandle::Reader, this};
  mutable k4FWCore::DataHandle<edm4hep::ReconstructedParticleCollection> m_outputHandle{
      m_outputCollection.value(), Gaudi::DataHandle::Writer, this};

  // ── Services and histograms ────────────────────────────────────────────────
  // Declared mutable because execute() is const but fills histograms.
  mutable SmartIF<ITHistSvc> m_histSvc;
  mutable TH1F* m_hKsMass    = nullptr;
  mutable TH1F* m_hLambdaMass = nullptr;
};

#endif // V0FINDER_H
