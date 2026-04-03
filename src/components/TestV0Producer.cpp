#include "TestV0Producer.h"

#include <cmath>
#include <random>
#include "edm4hep/MutableTrack.h"
#include "edm4hep/TrackState.h"

DECLARE_COMPONENT(TestV0Producer)

// ── Physical constants ────────────────────────────────────────────────────────
namespace {
  constexpr double kBField   = 2.0;      // T
  constexpr double kC        = 0.3;      // GeV / (T·mm)
  constexpr double kMKs      = 0.497611; // GeV  K0s
  constexpr double kMLambda  = 1.115683; // GeV  Lambda
  constexpr double kMPi      = 0.139570; // GeV  charged pion
  constexpr double kMProton  = 0.938272; // GeV  proton
} // namespace

// ─────────────────────────────────────────────────────────────────────────────

TestV0Producer::TestV0Producer(const std::string& name, ISvcLocator* svcLoc)
    : k4FWCore::Producer<edm4hep::TrackCollection()>(
          name, svcLoc,
          KeyValues("OutputCollection", {"SiTracks"})),
      m_rng(std::random_device{}()) {}

// ─────────────────────────────────────────────────────────────────────────────

/**
 * Perform a two-body decay of a parent with mass M and lab 3-momentum
 * (pxP, pyP, pzP) into daughters with masses m1 and m2.
 *
 * Fills (px1,py1,pz1) for daughter-1 (the one with positive charge in the
 * pair, i.e., the proton for Lambda) and (px2,py2,pz2) for daughter-2.
 * Decay angles in the rest frame are drawn uniformly.
 */
static void twoBodyDecay(double M, double m1, double m2,
                         double pxP, double pyP, double pzP,
                         double& px1, double& py1, double& pz1,
                         double& px2, double& py2, double& pz2,
                         std::mt19937& rng) {

  std::uniform_real_distribution<double> uniCos(-1.0, 1.0);
  std::uniform_real_distribution<double> uniPhi(0.0, 2.0 * M_PI);

  // Magnitude of daughter momentum in rest frame
  double pStar2 = (M*M - (m1+m2)*(m1+m2)) * (M*M - (m1-m2)*(m1-m2))
                  / (4.0 * M * M);
  if (pStar2 < 0.0) pStar2 = 0.0;
  double pStar = std::sqrt(pStar2);

  // Isotropic decay in rest frame
  double cosThStar = uniCos(rng);
  double sinThStar = std::sqrt(1.0 - cosThStar * cosThStar);
  double phiStar   = uniPhi(rng);

  double pxStar1 = pStar * sinThStar * std::cos(phiStar);
  double pyStar1 = pStar * sinThStar * std::sin(phiStar);
  double pzStar1 = pStar * cosThStar;

  // Energies in rest frame
  double E1Star = std::sqrt(pStar*pStar + m1*m1);
  double E2Star = std::sqrt(pStar*pStar + m2*m2);

  // Parent kinematics for Lorentz boost
  double pMag  = std::sqrt(pxP*pxP + pyP*pyP + pzP*pzP);
  double EP    = std::sqrt(pMag*pMag + M*M);
  double gamma = EP / M;
  double beta  = pMag / EP;

  // Unit vector of parent momentum (boost direction)
  double nx = (pMag > 0) ? pxP / pMag : 0.0;
  double ny = (pMag > 0) ? pyP / pMag : 0.0;
  double nz = (pMag > 0) ? pzP / pMag : 0.0;

  // Lorentz boost for daughter 1
  // p_lab = p_star + n * [ (gamma-1)(n·p_star) + gamma*beta*E_star ]
  double ndotp1 = nx*pxStar1 + ny*pyStar1 + nz*pzStar1;
  double coeff1 = (gamma - 1.0) * ndotp1 + gamma * beta * E1Star;
  px1 = pxStar1 + nx * coeff1;
  py1 = pyStar1 + ny * coeff1;
  pz1 = pzStar1 + nz * coeff1;

  // Daughter 2 is back-to-back in rest frame
  double ndotp2 = -ndotp1;
  double coeff2 = (gamma - 1.0) * ndotp2 + gamma * beta * E2Star;
  px2 = -pxStar1 + nx * coeff2;
  py2 = -pyStar1 + ny * coeff2;
  pz2 = -pzStar1 + nz * coeff2;
}

// ─────────────────────────────────────────────────────────────────────────────

/**
 * Create an edm4hep::MutableTrack for a daughter with 3-momentum (px,py,pz)
 * and charge sign chargeSign (+1 or -1).  A small D0 smear is applied.
 */
static void makeTrack(edm4hep::TrackCollection& col,
                      double px, double py, double pz,
                      int chargeSign,
                      std::mt19937& rng) {
  std::uniform_real_distribution<double> uniD0(-0.5, 0.5);

  double pT = std::sqrt(px*px + py*py);
  if (pT < 1e-9) pT = 1e-9; // guard against zero pT

  edm4hep::TrackState ts;
  ts.location   = 0;                        // AtIP
  ts.phi        = static_cast<float>(std::atan2(py, px));
  ts.tanLambda  = static_cast<float>(pz / pT);
  // omega = -chargeSign * 0.3*B / pT  (negative omega = positive charge)
  ts.omega      = static_cast<float>(-chargeSign * kC * kBField / pT);
  ts.d0         = static_cast<float>(uniD0(rng));
  ts.z0         = 0.0f;
  ts.time       = 0.0f;
  // covMatrix left at zero (default)

  auto track = col.create();
  track.setType(0);
  track.addToTrackStates(ts);
}

// ─────────────────────────────────────────────────────────────────────────────

edm4hep::TrackCollection TestV0Producer::operator()() const {
  edm4hep::TrackCollection output;

  std::uniform_real_distribution<double> uniPMag(1.0, 10.0); // GeV
  std::uniform_real_distribution<double> uniCos(-1.0, 1.0);
  std::uniform_real_distribution<double> uniPhi(0.0, 2.0 * M_PI);

  int nDecays = m_nDecays;

  // ── K0s → π⁺ π⁻ ─────────────────────────────────────────────────────────
  for (int k = 0; k < nDecays; ++k) {
    double pMag   = uniPMag(m_rng);
    double cosThP = uniCos(m_rng);
    double sinThP = std::sqrt(1.0 - cosThP * cosThP);
    double phiP   = uniPhi(m_rng);

    double pxP = pMag * sinThP * std::cos(phiP);
    double pyP = pMag * sinThP * std::sin(phiP);
    double pzP = pMag * cosThP;

    double px1, py1, pz1, px2, py2, pz2;
    twoBodyDecay(kMKs, kMPi, kMPi,
                 pxP, pyP, pzP,
                 px1, py1, pz1,
                 px2, py2, pz2,
                 m_rng);

    // daughter1 = π⁺ (charge +1), daughter2 = π⁻ (charge -1)
    makeTrack(output, px1, py1, pz1, +1, m_rng);
    makeTrack(output, px2, py2, pz2, -1, m_rng);
  }

  // ── Λ → p π⁻ ─────────────────────────────────────────────────────────────
  for (int k = 0; k < nDecays; ++k) {
    double pMag   = uniPMag(m_rng);
    double cosThP = uniCos(m_rng);
    double sinThP = std::sqrt(1.0 - cosThP * cosThP);
    double phiP   = uniPhi(m_rng);

    double pxP = pMag * sinThP * std::cos(phiP);
    double pyP = pMag * sinThP * std::sin(phiP);
    double pzP = pMag * cosThP;

    double px1, py1, pz1, px2, py2, pz2;
    // twoBodyDecay: daughter-1 = proton (+), daughter-2 = pion (-)
    twoBodyDecay(kMLambda, kMProton, kMPi,
                 pxP, pyP, pzP,
                 px1, py1, pz1,
                 px2, py2, pz2,
                 m_rng);

    // proton has positive charge, pion has negative charge
    makeTrack(output, px1, py1, pz1, +1, m_rng);
    makeTrack(output, px2, py2, pz2, -1, m_rng);
  }

  debug() << "TestV0Producer: created " << output.size()
          << " tracks (" << nDecays << " K0s + " << nDecays
          << " Lambda decays)" << endmsg;

  return output;
}
