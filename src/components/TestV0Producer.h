#ifndef TESTV0PRODUCER_H
#define TESTV0PRODUCER_H

#include "k4FWCore/Producer.h"
#include "edm4hep/TrackCollection.h"
#include <random>

/**
 * @class TestV0Producer
 * @brief Synthetic generator of V0 decay tracks for testing the V0Finder algorithm.
 *
 * Per event, TestV0Producer generates @c NDecays K0s -> pi+ pi- decays
 * followed by @c NDecays Lambda -> p pi- decays, producing a total of
 * 4 * NDecays daughter tracks written as a single
 * `edm4hep::TrackCollection`.
 *
 * For each decay the parent 4-momentum is drawn with a uniformly random
 * magnitude in [1, 10] GeV and a uniformly random direction.  Daughters are
 * generated via exact two-body kinematics in the parent rest frame (isotropic
 * angular distribution) and then Lorentz-boosted back to the lab frame.
 * Each daughter becomes an `edm4hep::Track` whose `TrackState` at the IP
 * (index 0) encodes:
 * - `phi`       — azimuthal angle of the momentum vector
 * - `tanLambda` — longitudinal-to-transverse momentum ratio pz/pT
 * - `omega`     — signed helix curvature [mm^-1], proportional to 1/pT;
 *                 sign convention: omega < 0 for positive charge (EDM4hep/LCIO)
 * - `D0`        — small random transverse impact parameter [-0.1, 0.1] mm
 *                 simulating finite vertex resolution
 *
 * **Gaudi pattern:** `k4FWCore::Producer<edm4hep::TrackCollection()>` is
 * used because this algorithm creates its output collection from scratch with
 * no event-level input dependencies.
 *
 * The default output collection name `"SiTracks"` matches the default
 * @c InputCollection of V0Finder, so no steering-file renaming is needed for
 * the standard test pipeline.
 */
struct TestV0Producer final
    : k4FWCore::Producer<edm4hep::TrackCollection()> {

  TestV0Producer(const std::string& name, ISvcLocator* svcLoc);

  /// Generate and return one `edm4hep::TrackCollection` containing 4*NDecays tracks.
  edm4hep::TrackCollection operator()() const override;

  // ── Properties ──────────────────────────────────────────────────────────────
  // Note: OutputCollection is already registered by k4FWCore::Producer as a
  // DataObjIDVector property via KeyValues("OutputCollection", {"SiTracks"})
  // in the constructor. Do not re-declare it here.

  /// Number of K0s decays generated per event [count, dimensionless].
  /// An equal number of Lambda decays is also generated, so the total number
  /// of tracks per event is 4 * NDecays (2 daughters per K0s + 2 per Lambda).
  Gaudi::Property<int> m_nDecays{
      this, "NDecays", 100,
      "Number of K0s decays per event (equal number of Lambda decays added)"};

  // ── Random number engine ────────────────────────────────────────────────────

  /// Mersenne-Twister random number engine.  Declared @c mutable because
  /// `operator()` is @c const (required by k4FWCore::Producer) but must
  /// advance the RNG state on every call.  This class is not thread-safe;
  /// use only in single-threaded Gaudi jobs.
  mutable std::mt19937 m_rng;
};

#endif // TESTV0PRODUCER_H
