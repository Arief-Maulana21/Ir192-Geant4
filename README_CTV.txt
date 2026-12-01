CTV PATCH / STANDALONE PROJECT (Geant4 11.3.2)
Reconstructed from archived baseline, dose scoring, multi-organ and TG253 patches,
plus the previously discussed ellipsoid anatomy. Not a checkout of the live project.
Source and Pb dimensions unchanged from TG253 patch. 17 gamma lines restored to
match the 1M analysis yield 2.084663. Verify against your local data before use.
CTV: diameter 30 mm, height 20 mm, center (0,0,50) mm, axis Z, soft tissue.
Tongue ID 0 now excludes CTV ID 6. Both are sibling volumes with identical
catheter/Pb exclusions. Other five organs retain the discussed ellipsoid anatomy.
Legacy EventDose and HistoryEventDose remain whole tongue (sum per event).
OrganEventDose has 7 rows/event, 17 categories. WholeTongueDose.csv includes
uncertainty from paired event sums (not independent quadrature).
OAR_CTV_Ratio.csv gives ratios of mean doses, no uncertainty on ratios.
No DVH or voxel scoring. No new physical model or clinical validation.
Build and ROOT execution not tested here (Geant4 and ROOT unavailable).

Extract ZIP to a NEW directory; do not overwrite existing project.
From extracted project directory:
mkdir -p build && cd build
cmake .. && make -j4
set -o pipefail
./Ir192_Pb geometry_check.mac 2>&1 | tee geometry_check.log
Inspect geometry log; stop if any overlap warning or exception.
./Ir192_Pb run_1000000.mac 2>&1 | tee run_ctv_1M.log
python3 ../analysis/extract_masses.py run_ctv_1M.log ../analysis/organ_masses_ctv.csv
cp SecondaryRadiation.root SecondaryRadiation_CTV_1M.root
cd ../analysis
root -l -b -q 'analysis.C("../build/SecondaryRadiation_CTV_1M.root","../Result_CTV_1M","organ_masses_ctv.csv",370.0,2.084663,100.0)'
Expected 1M Primary rows, 7M OrganEventDose rows, 119 OrganDose.csv data rows.
Masses must come from same run; no old mass CSV. Check Validation.txt.
