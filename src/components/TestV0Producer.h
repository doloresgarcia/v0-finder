#ifndef TESTV0PRODUCER_H
#define TESTV0PRODUCER_H

#include "k4FWCore/Producer.h"
#include "edm4hep/TrackCollection.h"
#include <random>

/**
 * TestV0Producer: synthetic generator of V0 decay tracks for unit testing.
 *
 * Per event it produces NDecays K0s → π⁺π⁻ decays followed by NDecays
 * Λ → pπ⁻ decays.  For each decay the parent momentum is chosen randomly
 * and uniformly in [1, 10] GeV; the decay is isotropic in the rest frame.
 * Daughter tracks are created as edm4hep::Track objects whose TrackState at
 * the IP (index 0) encodes phi, tanLambda, omega and D0.
 *
 * Pattern: k4FWCore::Producer — creates a collection from scratch with no
 * event-level input.
 */
struct TestV0Producer final
    : k4FWCore::Producer<edm4hep::TrackCollection()> {

  TestV0Producer(const std::string& name, ISvcLocator* svcLoc);

  edm4hep::TrackCollection operator()() const override;

  // ── Properties ──────────────────────────────────────────────────────────────
  // Note: OutputCollection is already registered by k4FWCore::Producer as a
  // DataObjIDVector property via KeyValues("OutputCollection", {"SiTracks"})
  // in the constructor. Do not re-declare it here.
  Gaudi::Property<int> m_nDecays{
      this, "NDecays", 100,
      "Number of K0s decays per event (equal number of Lambda decays added)"};

  // ── Random number engine (mutable: operator() is const) ─────────────────────
  mutable std::mt19937 m_rng;
};

#endif // TESTV0PRODUCER_H
