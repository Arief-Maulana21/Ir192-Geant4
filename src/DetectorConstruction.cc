#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Ellipsoid.hh"
#include "G4EllipticalTube.hh"
#include "G4Material.hh"
#include "G4VSolid.hh"
#include "G4Tubs.hh"
#include "G4SubtractionSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4ios.hh"

namespace B1 {

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    auto* nist = G4NistManager::Instance();
    auto* air = nist->FindOrBuildMaterial("G4_AIR");
    auto* water = nist->FindOrBuildMaterial("G4_WATER");
    auto* soft = nist->FindOrBuildMaterial("G4_TISSUE_SOFT_ICRP");
    auto* bone = nist->FindOrBuildMaterial("G4_BONE_COMPACT_ICRU");
    auto* catheterMaterial = nist->FindOrBuildMaterial("G4_NYLON-6-6");
    auto* steel = nist->FindOrBuildMaterial("G4_STAINLESS-STEEL");
    auto* iridium = nist->FindOrBuildMaterial("G4_Ir");
    auto* lead = nist->FindOrBuildMaterial("G4_Pb");

    auto* worldSolid = new G4Box("World", 25*cm, 25*cm, 25*cm);
    auto* worldLV = new G4LogicalVolume(worldSolid, air, "World");
    auto* worldPV = new G4PVPlacement(nullptr, {}, worldLV, "World", nullptr,
                                      false, 0, true);
    worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());

    auto* phantomSolid = new G4Box("HeadNeckPhantom", 10*cm, 10*cm, 12*cm);
    auto* phantomLV = new G4LogicalVolume(phantomSolid, water, "HeadNeckPhantom");
    new G4PVPlacement(nullptr, {}, phantomLV, "HeadNeckPhantom", worldLV,
                      false, 0, true);
    auto* phantomVis = new G4VisAttributes(G4Colour(0.4, 0.7, 0.9, 0.1));
    phantomVis->SetForceWireframe(true);
    phantomLV->SetVisAttributes(phantomVis);

    // Simplified surrogate geometry; all positions are in the phantom/world frame.
    // Tongue ellipsoid: semi-axes 25,42,16 mm; centered at applicator.
    // Catheter axis: x=y=0, z[25,75] mm.
    const G4double catheterInner = 0.75*mm;
    const G4double catheterOuter = 1.00*mm;
    const G4double catheterHalfLength = 25.0*mm;
    const G4double capsuleRadius = 0.45*mm;
    const G4double capsuleHalfLength = 2.25*mm;
    const G4double coreOffsetZ = capsuleHalfLength - 0.20*mm - fSourceHalfLength;
    const G4ThreeVector capsulePosition = fSourcePosition - G4ThreeVector(0,0,coreOffsetZ);
    const G4double cableRadius = 0.35*mm;
    const G4double cableHalfLength = 2.50*mm;
    const G4ThreeVector cablePosition = capsulePosition - G4ThreeVector(0,0,capsuleHalfLength+cableHalfLength);

    // Fixed Pb plate on +X side of catheter, independent of dwell position.
    const G4double pbThickness = 1.0*mm;
    const G4double pbHalfWidth = 5.0*mm;
    const G4double pbHalfLength = 5.0*mm;
    const G4double pbGap = 0.10*mm;
    const G4double pbX = catheterOuter + pbGap + pbThickness/2.;
    const G4ThreeVector pbPosition = fApplicatorPosition + G4ThreeVector(pbX, 0, 0);

    // Subtract catheter clearance and Pb plate from the tongue tissue.
    // This avoids overlapping sibling physical volumes while keeping tissue
    // around the interstitial source. Clearance is a geometry tolerance only.
    const G4double clearance = 0.01*mm;
    auto* tongueBox = new G4Ellipsoid("TongueBase", 25*mm, 42*mm, 16*mm);
    auto* catheterCut = new G4Tubs("TongueCatheterCut", 0,
                                    catheterOuter + clearance,
                                    catheterHalfLength + clearance,
                                    0*deg, 360*deg);
    auto* tongueWithoutCatheter = new G4SubtractionSolid(
        "TongueWithoutCatheter", tongueBox, catheterCut, nullptr,
        G4ThreeVector(0,0,0));
    auto* shieldCut = new G4Box("TongueShieldCut",
                                pbThickness/2. + clearance,
                                pbHalfWidth + clearance,
                                pbHalfLength + clearance);
    auto* wholeTongue = new G4SubtractionSolid(
        "WholeTongue", tongueWithoutCatheter, shieldCut, nullptr,
        G4ThreeVector(pbX,0,0));
    // Partition tissue into two disjoint siblings. Both use identical cuts.
    // Do not add clearance between CTV and remaining tongue: same tissue.
    auto* ctvBase = new G4Tubs("CTVBase",0,15*mm,10*mm,0,360*deg);
    auto* ctvNoCatheter = new G4SubtractionSolid("CTVNoCatheter",ctvBase,catheterCut);
    auto* ctvSolid = new G4SubtractionSolid("CTV",ctvNoCatheter,shieldCut,nullptr,G4ThreeVector(pbX,0,0));
    auto* tongueSolid = new G4SubtractionSolid("Tongue",wholeTongue,ctvBase);
    auto addOrgan = [&](G4int id,const G4String& name,G4VSolid* solid,
                        const G4ThreeVector& center,G4Material* material,const G4Colour& colour) {
        auto* lv = new G4LogicalVolume(solid,material,name);
        new G4PVPlacement(nullptr,center,lv,name,phantomLV,false,0,true);
        auto* vis = new G4VisAttributes(colour);
        vis->SetForceSolid(true); lv->SetVisAttributes(vis);
        fOrganVolumes[id]=lv; return lv;
    };
    const auto tonguePosition=fApplicatorPosition;
    const auto oralPosition=tonguePosition+G4ThreeVector(0,-10*mm,0);
    const auto left=tonguePosition+G4ThreeVector(-38*mm,18*mm,-25*mm);
    const auto right=tonguePosition+G4ThreeVector(38*mm,18*mm,-25*mm);
    fScoringVolume=addOrgan(0,"Tongue",tongueSolid,tonguePosition,soft,G4Colour(.95,.35,.45,.25));
    addOrgan(6,"CTV",ctvSolid,tonguePosition,soft,G4Colour(1,.75,.1));
    auto* oralOuter=new G4Ellipsoid("OralOuter",32*mm,34*mm,22*mm);
    auto* oralInner=new G4Ellipsoid("OralInner",30*mm,32*mm,20*mm);
    G4VSolid* oral=new G4SubtractionSolid("OralShell",oralOuter,oralInner);
    auto* tongueClear=new G4Ellipsoid("TongueClear",25.01*mm,42.01*mm,16.01*mm);
    oral=new G4SubtractionSolid("OralNoTongue",oral,tongueClear,nullptr,tonguePosition-oralPosition);
    oral=new G4SubtractionSolid("OralNoCatheter",oral,catheterCut,nullptr,fApplicatorPosition-oralPosition);
    oral=new G4SubtractionSolid("OralNoPb",oral,shieldCut,nullptr,pbPosition-oralPosition);
    auto* glandClear=new G4Ellipsoid("GlandClear",10.01*mm,20.01*mm,15.01*mm);
    oral=new G4SubtractionSolid("OralNoLeft",oral,glandClear,nullptr,left-oralPosition);
    oral=new G4SubtractionSolid("OralCavity",oral,glandClear,nullptr,right-oralPosition);
    addOrgan(1,"OralCavity",oral,oralPosition,soft,G4Colour(.95,.75,.35));
    addOrgan(2,"Mandible",new G4Tubs("MandibleBody",45*mm,55*mm,12.5*mm,180*deg,180*deg),tonguePosition+G4ThreeVector(0,0,-10*mm),bone,G4Colour(.95,.95,.85));
    addOrgan(3,"SpinalCord",new G4EllipticalTube("SpinalCordSolid",6*mm,4*mm,50*mm),tonguePosition+G4ThreeVector(0,55*mm,-25*mm),soft,G4Colour(.55,.55,.95));
    auto* gland=new G4Ellipsoid("SalivarySolid",10*mm,20*mm,15*mm);
    addOrgan(4,"SalivaryLeft",gland,left,soft,G4Colour(.35,.8,.45));
    addOrgan(5,"SalivaryRight",gland,right,soft,G4Colour(.35,.8,.45));

    // Nylon 6-6 surrogate catheter WALL only. Its lumen remains phantom water.
    auto* catheterSolid = new G4Tubs("Applicator", catheterInner,
                                     catheterOuter, catheterHalfLength,
                                     0*deg,360*deg);
    auto* catheterLV = new G4LogicalVolume(catheterSolid, catheterMaterial, "Applicator");
    new G4PVPlacement(nullptr, fApplicatorPosition, catheterLV, "Applicator",
                      phantomLV, false, 0, true);
    catheterLV->SetVisAttributes(new G4VisAttributes(G4Colour(0,1,1)));

    // Capsule is in catheter lumen and contains the active iridium core.
    auto* capsuleSolid = new G4Tubs("SourceCapsule", 0, capsuleRadius,
                                    capsuleHalfLength, 0*deg,360*deg);
    auto* capsuleLV = new G4LogicalVolume(capsuleSolid, steel, "SourceCapsule");
    new G4PVPlacement(nullptr, capsulePosition, capsuleLV, "SourceCapsule",
                      phantomLV, false, 0, true);
    capsuleLV->SetVisAttributes(new G4VisAttributes(G4Colour(1,0.5,0)));

    auto* coreSolid = new G4Tubs("Ir192Source", 0, fSourceRadius,
                                 fSourceHalfLength, 0*deg,360*deg);
    auto* coreLV = new G4LogicalVolume(coreSolid, iridium, "Ir192Source");
    new G4PVPlacement(nullptr, G4ThreeVector(0,0,coreOffsetZ), coreLV, "Ir192Source",
                      capsuleLV, false, 0, true);
    coreLV->SetVisAttributes(new G4VisAttributes(G4Colour(1,0,0)));

    // Simplified solid steel cable segment; woven structure not resolved.
    auto* cableSolid = new G4Tubs("SourceCable", 0, cableRadius,
                                  cableHalfLength, 0*deg, 360*deg);
    auto* cableLV = new G4LogicalVolume(cableSolid, steel, "SourceCable");
    new G4PVPlacement(nullptr, cablePosition, cableLV, "SourceCable",
                      phantomLV, false, 0, true);
    cableLV->SetVisAttributes(new G4VisAttributes(G4Colour(0.6,0.6,0.6)));

    auto* pbSolid = new G4Box("PbShield", pbThickness/2.,
                              pbHalfWidth, pbHalfLength);
    auto* pbLV = new G4LogicalVolume(pbSolid, lead, "PbShield");
    new G4PVPlacement(nullptr, pbPosition, pbLV, "PbShield",
                      phantomLV, false, 0, true);
    pbLV->SetVisAttributes(new G4VisAttributes(G4Colour(0.45,0.45,0.45)));

    G4cout << "\n=== IR-192 INTERSTITIAL TONGUE PHANTOM (SURROGATE) ===\n"
           << "Capsule position: " << capsulePosition/mm << " mm\n"
           << "Cable position: " << cablePosition/mm << " mm\n"
           << "Ir density (g/cm3): " << iridium->GetDensity()/(g/cm3) << "\n"
           << "Active core position: " << fSourcePosition/mm << " mm\n"
           << "Pb shield position: " << pbPosition/mm << " mm\n"
           << "Scoring organs: " << kNumOrgans << "\n"
           << "Fixed Pb plate: " << pbThickness/mm << " mm thick\n"
           << "=====================================================\n";
    return worldPV;
}

} // namespace B1
