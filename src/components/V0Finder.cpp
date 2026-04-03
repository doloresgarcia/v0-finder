#include "V0Finder.h"

#include <cmath>
#include "edm4hep/TrackState.h"
#include "edm4hep/MutableReconstructedParticle.h"

DECLARE_COMPONENT(V0Finder)

// ── Physical constants ────────────────────────────────────────────────────────
namespace {
  constexpr float kBField    = 2.0f;      // T  (assumed solenoid field)
  constexpr float kC         = 0.3f;      // GeV / (T·mm)  →  pT = 0.3*B/|omega|
  constexpr float kMPi       = 0.139570f; // GeV  charged pion
  constexpr float kMProton   = 0.938272f; // GeV  proton
  constexpr float kMKs_MeV   = 497.611f;  // MeV  K0s PDG mass
  constexpr float kMLambda_MeV = 1115.683f; // MeV  Lambda PDG mass
} // namespace

// ─────────────────────────────────────────────────────────────────────────────

V0Finder::V0Finder(const std::string& name, ISvcLocator* svcLoc)
    : Gaudi::Algorithm(name, svcLoc) {}

// ─────────────────────────────────────────────────────────────────────────────

StatusCode V0Finder::initialize() {
  StatusCode sc = Gaudi::Algorithm::initialize();
  if (sc.isFailure()) return sc;

  // Acquire histogram service
  m_histSvc = service<ITHistSvc>("THistSvc");
  if (!m_histSvc) {
    error() << "Failed to acquire ITHistSvc" << endmsg;
    return StatusCode::FAILURE;
  }

  // Book K0s invariant-mass histogram (400–600 MeV, 100 bins)
  m_hKsMass = new TH1F("ks_mass",
                        "K0s invariant mass;m(#pi^{+}#pi^{-}) [MeV];Entries",
                        100, 400.0f, 600.0f);
  if (m_histSvc->regHist("/output/ks_mass", m_hKsMass).isFailure()) {
    error() << "Failed to register /output/ks_mass histogram" << endmsg;
    return StatusCode::FAILURE;
  }

  // Book Lambda invariant-mass histogram (1080–1160 MeV, 100 bins)
  m_hLambdaMass = new TH1F("lambda_mass",
                             "#Lambda invariant mass;m(p#pi^{-}) [MeV];Entries",
                             100, 1080.0f, 1160.0f);
  if (m_histSvc->regHist("/output/lambda_mass", m_hLambdaMass).isFailure()) {
    error() << "Failed to register /output/lambda_mass histogram" << endmsg;
    return StatusCode::FAILURE;
  }

  info() << "V0Finder initialised. MaxDCA=" << m_maxDCA
         << " mm, MassCut=" << m_massCut << " MeV" << endmsg;
  return StatusCode::SUCCESS;
}

// ─────────────────────────────────────────────────────────────────────────────

StatusCode V0Finder::execute(const EventContext& /*ctx*/) const {

  // ── Retrieve input collection ──────────────────────────────────────────────
  const auto* tracks = m_inputHandle.get();
  if (!tracks) {
    warning() << "Input track collection '" << m_inputCollection
              << "' not found" << endmsg;
    return StatusCode::SUCCESS;
  }

  // ── Create output collection ───────────────────────────────────────────────
  auto* v0cands = m_outputHandle.createAndPut();

  int nV0 = 0;

  // ── Helper lambda: reconstruct 3-momentum from a TrackState ───────────────
  // pT [GeV] = 0.3 * B [T] / |omega [mm⁻¹]|
  // charge   = (omega < 0) ? +1 : -1   (EDM4hep/LCIO convention)
  auto momentum3 = [](const edm4hep::TrackState& ts,
                       float& px, float& py, float& pz, int& charge) {
    float omega    = ts.omega;      // mm⁻¹
    float phi      = ts.phi;        // rad
    float tanLambda = ts.tanLambda;

    charge = (omega < 0) ? +1 : -1;
    float pT = kC * kBField / std::abs(omega); // GeV
    px = pT * std::cos(phi);
    py = pT * std::sin(phi);
    pz = pT * tanLambda;
  };

  // ── Pair loop ─────────────────────────────────────────────────────────────
  const std::size_t nTracks = tracks->size();
  for (std::size_t i = 0; i < nTracks; ++i) {
    const auto& ti = (*tracks)[i];
    if (ti.getTrackStates().size() == 0) continue;
    const edm4hep::TrackState& tsi = ti.getTrackStates()[0];

    float pxi, pyi, pzi;
    int   qi;
    momentum3(tsi, pxi, pyi, pzi, qi);

    for (std::size_t j = i + 1; j < nTracks; ++j) {
      const auto& tj = (*tracks)[j];
      if (tj.getTrackStates().size() == 0) continue;
      const edm4hep::TrackState& tsj = tj.getTrackStates()[0];

      float pxj, pyj, pzj;
      int   qj;
      momentum3(tsj, pxj, pyj, pzj, qj);

      // ── Opposite-sign cut ────────────────────────────────────────────────
      if (qi * qj > 0) continue; // same sign → skip

      // ── DCA cut (2D transverse approximation: |d0_i - d0_j|) ─────────────
      float dca = std::abs(tsi.d0 - tsj.d0);
      if (dca >= m_maxDCA) continue;

      // ── Squared magnitudes ────────────────────────────────────────────────
      float p2i = pxi*pxi + pyi*pyi + pzi*pzi; // GeV²
      float p2j = pxj*pxj + pyj*pyj + pzj*pzj;

      // Combined 3-momentum
      float pxSum = pxi + pxj;
      float pySum = pyi + pyj;
      float pzSum = pzi + pzj;

      // ── K0s invariant mass (both daughters = pion) ───────────────────────
      float mpi2 = kMPi * kMPi;
      float Ei_ks = std::sqrt(p2i + mpi2);
      float Ej_ks = std::sqrt(p2j + mpi2);
      float Esum_ks = Ei_ks + Ej_ks;
      float p2sum   = pxSum*pxSum + pySum*pySum + pzSum*pzSum;
      float m2_ks   = Esum_ks*Esum_ks - p2sum;
      float m_ks_MeV = (m2_ks > 0.f) ? std::sqrt(m2_ks) * 1000.f : 0.f;

      // ── Lambda invariant mass (positive = proton, negative = pion) ────────
      float mp2  = kMProton * kMProton;
      float Ep, Epi_la;
      if (qi > 0) {
        // track i is positive → proton; track j is negative → pion
        Ep     = std::sqrt(p2i + mp2);
        Epi_la = std::sqrt(p2j + mpi2);
      } else {
        // track j is positive → proton; track i is negative → pion
        Ep     = std::sqrt(p2j + mp2);
        Epi_la = std::sqrt(p2i + mpi2);
      }
      float Esum_la = Ep + Epi_la;
      float m2_la   = Esum_la*Esum_la - p2sum;
      float m_la_MeV = (m2_la > 0.f) ? std::sqrt(m2_la) * 1000.f : 0.f;

      // ── Mass window tests ──────────────────────────────────────────────────
      bool isKs     = std::abs(m_ks_MeV - kMKs_MeV)     < m_massCut;
      bool isLambda = std::abs(m_la_MeV - kMLambda_MeV)  < m_massCut;

      if (!isKs && !isLambda) continue;

      if (isKs)     m_hKsMass->Fill(m_ks_MeV);
      if (isLambda) m_hLambdaMass->Fill(m_la_MeV);

      // ── Create output candidate ────────────────────────────────────────────
      auto cand = v0cands->create();
      cand.setMomentum({pxSum, pySum, pzSum});
      cand.setCharge(0);
      // K0s takes priority if both hypotheses are satisfied
      if (isKs) {
        cand.setMass(m_ks_MeV / 1000.f); // store in GeV (EDM4hep convention)
      } else {
        cand.setMass(m_la_MeV / 1000.f);
      }

      ++nV0;
    }
  }

  debug() << "Found " << nV0 << " V0 candidate(s) in this event" << endmsg;
  return StatusCode::SUCCESS;
}

// ─────────────────────────────────────────────────────────────────────────────

StatusCode V0Finder::finalize() {
  info() << "V0Finder finalising" << endmsg;
  return Gaudi::Algorithm::finalize();
}
