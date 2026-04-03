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
 * @class V0Finder
 * @brief Reconstructs V0 (K0s and Lambda) candidates from a charged-track collection.
 *
 * V0Finder reads an `edm4hep::TrackCollection`, iterates over all
 * opposite-sign track pairs, applies a distance-of-closest-approach (DCA)
 * cut in the transverse plane, and computes the invariant mass under both
 * the K0s hypothesis (pi+ pi-) and the Lambda hypothesis (p pi-).  Pairs
 * whose reconstructed mass falls within @c MassCut MeV of the PDG value
 * (K0s: 497.6 MeV; Lambda: 1115.7 MeV) are written as
 * `edm4hep::ReconstructedParticle` objects to the output collection.
 * Diagnostic invariant-mass histograms are filled for both hypotheses and
 * persisted via `ITHistSvc`.
 *
 * **Gaudi pattern:** `Gaudi::Algorithm` is used rather than a functional
 * pattern (`k4FWCore::Transformer` / `Consumer`) because `TH1F*` histogram
 * pointers must be booked once in `initialize()` and filled across many
 * `execute()` calls.  Functional patterns do not support persistent mutable
 * state of this kind.
 *
 * **Input:**  `edm4hep::TrackCollection`  (collection name controlled by
 *             the @c InputCollection property, default `"SiTracks"`)
 *
 * **Output:** `edm4hep::ReconstructedParticleCollection`  (collection name
 *             controlled by the @c OutputCollection property, default
 *             `"V0Candidates"`)
 */
class V0Finder : public Gaudi::Algorithm {
public:
  V0Finder(const std::string& name, ISvcLocator* svcLoc);

  /// Acquire ITHistSvc, book K0s and Lambda invariant-mass histograms.
  StatusCode initialize() override;

  /// Iterate over opposite-sign track pairs; fill histograms and output collection.
  StatusCode execute(const EventContext&) const override;

  /// Flush histograms and release the ITHistSvc reference.
  StatusCode finalize() override;

private:
  // ── Properties (declared BEFORE handles so they are initialised first) ─────

  /// Name of the input `edm4hep::TrackCollection` in the event store.
  Gaudi::Property<std::string> m_inputCollection{
      this, "InputCollection", "SiTracks",
      "Name of the input track collection in the event store"};

  /// Name of the output `edm4hep::ReconstructedParticleCollection` written to the event store.
  Gaudi::Property<std::string> m_outputCollection{
      this, "OutputCollection", "V0Candidates",
      "Name of the output ReconstructedParticle collection"};

  /// Maximum transverse DCA difference |d0_i - d0_j| [mm] for accepting a V0
  /// track pair.  Tighter values suppress combinatorial background.
  Gaudi::Property<float> m_maxDCA{
      this, "MaxDCA", 1.0f,
      "Maximum |d0_i - d0_j| [mm] for accepting a V0 pair"};

  /// Half-width of the invariant-mass acceptance window [MeV] around the K0s
  /// (497.6 MeV) and Lambda (1115.7 MeV) PDG masses.  Reducing this value
  /// narrows the signal window and reduces the candidate yield.
  Gaudi::Property<float> m_massCut{
      this, "MassCut", 10.0f,
      "Half-width of the invariant-mass window [MeV] around K0s or Lambda"};

  // ── Data handles (keys initialised from property values) ──────────────────
  // Declared mutable because execute() is const but DataHandle::get() and
  // createAndPut() are non-const methods.

  /// Reader handle for the input track collection; key set from @c m_inputCollection.
  mutable k4FWCore::DataHandle<edm4hep::TrackCollection> m_inputHandle{
      m_inputCollection.value(), Gaudi::DataHandle::Reader, this};

  /// Writer handle for the output V0 candidate collection; key set from @c m_outputCollection.
  mutable k4FWCore::DataHandle<edm4hep::ReconstructedParticleCollection> m_outputHandle{
      m_outputCollection.value(), Gaudi::DataHandle::Writer, this};

  // ── Services and histograms ────────────────────────────────────────────────
  // Declared mutable because execute() is const but fills histograms.

  /// Handle to the Gaudi histogram service used to register and persist ROOT histograms.
  mutable SmartIF<ITHistSvc> m_histSvc;

  /// K0s invariant-mass histogram: m(pi+pi-) in [400, 600] MeV, 100 bins.
  mutable TH1F* m_hKsMass    = nullptr;

  /// Lambda invariant-mass histogram: m(p pi-) in [1080, 1160] MeV, 100 bins.
  mutable TH1F* m_hLambdaMass = nullptr;
};

#endif // V0FINDER_H
