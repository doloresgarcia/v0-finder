# Phase 4 Validation Report — V0Finder

**Date:** 2026-04-03
**Algorithm:** V0Finder + TestV0Producer
**Events:** 1000 (NDecays=100 per event → 100 K0s + 100 Lambda decays/event)
**MassCut (default):** 10 MeV
**MaxDCA:** 1.0 mm
**ROOT output:** `v0_validation.root`

---

## Output Summary

| Output | Type | Fill count / Size | Status |
|--------|------|-------------------|--------|
| ks_mass | TH1F | 221,458 entries | PASS |
| lambda_mass | TH1F | 227,331 entries | PASS |

---

## Cross-checks

| Check | Expected | Observed | Pass? |
|-------|----------|----------|-------|
| K0s mass peak | ~497.6 MeV | 497.40 MeV | PASS |
| Lambda mass peak | ~1115.7 MeV | 1115.85 MeV | PASS |
| ks_mass fill count > 0 | > 0 | 221,458 | PASS |
| lambda_mass fill count > 0 | > 0 | 227,331 | PASS |
| MassCut=5 MeV reduces candidates | < 448,789 (default) | 324,463 | PASS |

### Cross-check details

- **K0s mass peak:** Observed mean = 497.40 MeV vs PDG 497.611 MeV. Deviation = 0.21 MeV, well within the ±20 MeV tolerance. Peak width (std) = 4.30 MeV.
- **Lambda mass peak:** Observed mean = 1115.85 MeV vs PDG 1115.683 MeV. Deviation = 0.17 MeV, well within the ±20 MeV tolerance. Peak width (std) = 4.32 MeV.
- **MassCut property variation:** Tightening MassCut from 10 MeV to 5 MeV reduces total histogram fills from 448,789 to 324,463 (reduction factor 1.38x, i.e. −27.7%). This is the expected behaviour: a narrower mass window rejects more combinatorial pairs.

---

## Figures

- `outputs/figures/ks_mass.png` — K0s invariant mass spectrum, 1000 events, with PDG reference line at 497.6 MeV
- `outputs/figures/lambda_mass.png` — Lambda invariant mass spectrum, 1000 events, with PDG reference line at 1115.7 MeV
- `outputs/figures/v0_candidates_per_event.png` — V0 candidates per event summary (K0s, Lambda, and combined total)

---

## Run environment

- Key4hep stack: `/cvmfs/sw.hsf.org/key4hep/setup.sh`
- Built install: `/afs/cern.ch/work/m/mgarciam/private/GaudiFactory/algorithms/v0_finder/install/`
- Steering files: `options/v0_validation.py` (default), `options/v0_tight.py` (MassCut=5 MeV)
- ROOT output files: `v0_validation.root`, `v0_tight.root`
