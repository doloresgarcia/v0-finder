# V0Finder

A Gaudi/k4FWCore algorithm package that reconstructs V0 decay candidates
(K0s and Lambda) from a charged-track collection and writes them to an
`edm4hep::ReconstructedParticleCollection`.  A companion test producer
(`TestV0Producer`) generates synthetic decay tracks so the package can be
exercised without external event data.

---

## What it does

`V0Finder` loops over all opposite-sign track pairs in an
`edm4hep::TrackCollection`.  For each pair it:

1. Applies a transverse distance-of-closest-approach (DCA) cut
   `|d0_i - d0_j| < MaxDCA` to suppress random combinatorics.
2. Reconstructs the invariant mass under the K0s hypothesis
   (both daughters assigned the pion mass, 139.6 MeV) and the Lambda
   hypothesis (positive daughter assigned the proton mass, 938.3 MeV;
   negative daughter assigned the pion mass).
3. Accepts the pair as a K0s candidate if the K0s mass is within `MassCut`
   MeV of 497.6 MeV, and/or as a Lambda candidate if the Lambda mass is
   within `MassCut` MeV of 1115.7 MeV.
4. Writes accepted candidates as `edm4hep::ReconstructedParticle` objects
   with the reconstructed 4-momentum and zero net charge.
5. Fills ROOT histograms of both invariant-mass spectra via `ITHistSvc`.

---

## Algorithm type and Gaudi pattern

| Algorithm | Base class | Reason |
|-----------|------------|--------|
| `V0Finder` | `Gaudi::Algorithm` | Must book `TH1F*` histogram pointers in `initialize()` and fill them across many `execute()` calls.  Functional patterns (`Transformer`, `Consumer`) do not support persistent mutable state of this kind. |
| `TestV0Producer` | `k4FWCore::Producer<edm4hep::TrackCollection()>` | Creates a track collection from scratch with no event-level input; the Producer pattern is the correct choice for algorithms with no input dependencies. |

---

## Input/output collections

| Collection | EDM4hep type | Direction | Algorithm |
|------------|-------------|-----------|-----------|
| `SiTracks` | `edm4hep::TrackCollection` | Input | V0Finder |
| `V0Candidates` | `edm4hep::ReconstructedParticleCollection` | Output | V0Finder |
| `SiTracks` | `edm4hep::TrackCollection` | Output | TestV0Producer |

The default collection names match between TestV0Producer (output) and
V0Finder (input), so no steering-file renaming is required for the standard
test pipeline.

> **Note:** `SiTracks` is not a framework-reserved name.  It is simply the
> default value of the `InputCollection` property of `V0Finder` and the
> `OutputCollection` property of `TestV0Producer`.  Both can be changed
> independently in the steering file to any valid event-store key.

---

## Properties

### V0Finder

| Name | Type | Default | Description |
|------|------|---------|-------------|
| `InputCollection` | `std::string` | `"SiTracks"` | Name of the input track collection in the event store |
| `OutputCollection` | `std::string` | `"V0Candidates"` | Name of the output ReconstructedParticle collection |
| `MaxDCA` | `float` | `1.0` | Maximum transverse DCA difference \|d0_i - d0_j\| [mm]; tighter values suppress combinatorial background |
| `MassCut` | `float` | `10.0` | Half-width of the invariant-mass acceptance window [MeV] around the K0s (497.6 MeV) and Lambda (1115.7 MeV) PDG masses |

### TestV0Producer

| Name | Type | Default | Description |
|------|------|---------|-------------|
| `OutputCollection` | `std::string` | `"SiTracks"` | Name of the output track collection written to the event store |
| `NDecays` | `int` | `100` | Number of K0s decays generated per event; an equal number of Lambda decays is also generated (total tracks per event = 4 * NDecays) |

---

## Build

Prerequisites: a Key4hep environment sourced from CVMFS.

```bash
source /cvmfs/sw.hsf.org/key4hep/setup.sh
```

> **Note:** The Key4hep nightly version is pinned at setup time.  Use the
> same nightly both when building and when running the package to avoid
> ABI mismatches.

```bash
# Configure and build (run from the package source root)
mkdir -p build && cd build
cmake -G Ninja -DCMAKE_INSTALL_PREFIX=../install ..
ninja install
cd ..
```

After installation, make the plugin library visible to Gaudi:

```bash
export LD_LIBRARY_PATH=$PWD/install/lib:$LD_LIBRARY_PATH
export PYTHONPATH=$PWD/install/python:$PYTHONPATH
```

---

## Run

```bash
k4run options/v0_finder.py
```

This runs 100 events, generating 100 K0s and 100 Lambda decays per event
via `TestV0Producer` and reconstructing V0 candidates with `V0Finder`.
Histogram output is written to `v0_output.root`.

> **Note:** The output ROOT file is opened with `OPT='RECREATE'`.  If
> `v0_output.root` already exists it will be silently overwritten on each run.

To change the number of events or properties, edit `options/v0_finder.py`
or override on the command line:

```bash
k4run options/v0_finder.py --num-events 1000
```

Two additional steering files are provided:

| File | Description |
|------|-------------|
| `options/v0_validation.py` | 1000-event validation run; writes histograms to `v0_validation.root` with default settings (`MaxDCA=1.0 mm`, `MassCut=10 MeV`) |
| `options/v0_tight.py` | Same 1000-event run but with `MassCut=5 MeV` for a tighter invariant-mass selection |

---

## Example output

![K0s invariant mass spectrum](phase4_validation/outputs/figures/ks_mass.png)

**Figure 1:** K0s invariant-mass spectrum m(pi+pi-) reconstructed from 1000
events (100 K0s decays per event, NDecays=100).  The peak is centred at
497.40 MeV, consistent with the PDG value of 497.611 MeV (deviation
0.21 MeV).  The vertical reference line marks the PDG mass.  The peak
width (standard deviation) is approximately 4.3 MeV, reflecting the
finite momentum resolution of the synthetic tracks.

![Lambda invariant mass spectrum](phase4_validation/outputs/figures/lambda_mass.png)

**Figure 2:** Lambda invariant-mass spectrum m(p pi-) reconstructed from the
same 1000-event run.  The peak is centred at 1115.85 MeV, consistent with
the PDG value of 1115.683 MeV (deviation 0.17 MeV).

![V0 candidates per event](phase4_validation/outputs/figures/v0_candidates_per_event.png)

**Figure 3:** Distribution of the total number of V0 candidates (K0s + Lambda)
reconstructed per event over 1000 events with default settings
(`MaxDCA=1.0 mm`, `MassCut=10 MeV`).

A validation run of 1000 events with default settings (`MaxDCA=1.0 mm`,
`MassCut=10 MeV`) produced:

| Histogram | Fill count | Peak position | PDG value | Deviation |
|-----------|------------|---------------|-----------|-----------|
| K0s mass | 221,458 entries | 497.40 MeV | 497.611 MeV | 0.21 MeV |
| Lambda mass | 227,331 entries | 1115.85 MeV | 1115.683 MeV | 0.17 MeV |

Tightening `MassCut` from 10 MeV to 5 MeV reduces total candidates by
27.7% (448,789 → 324,463), confirming that the property behaves as expected.

---

## Test producer (TestV0Producer)

`TestV0Producer` is a self-contained synthetic event generator designed to
exercise `V0Finder` without requiring real collision data.

Per event it generates:

- `NDecays` K0s -> pi+ pi- decays
- `NDecays` Lambda -> p pi- decays

For each decay the parent 4-momentum is drawn with a uniformly random
magnitude in [1, 10] GeV and an isotropic direction.  Exact two-body
kinematics are used in the parent rest frame; daughter momenta are then
Lorentz-boosted to the lab frame.  Each daughter track is created as an
`edm4hep::Track` with a `TrackState` at the IP encoding the charge,
azimuthal angle `phi`, `tanLambda`, signed curvature `omega`, and a small
random `D0` offset in [-0.1, 0.1] mm to simulate vertex resolution.

The magnetic field is assumed to be 2 T (solenoidal, FCC-ee / ILD-like),
giving `pT [GeV] = 0.3 * 2.0 / |omega [mm^-1]|`.

`TestV0Producer` is intended as a test fixture only; physical fidelity of
the track representation beyond charge and momentum direction is not
guaranteed.
