#include "NucTechDetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Element.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4UserLimits.hh"
#include "G4VisAttributes.hh"

NucTechDetectorConstruction::NucTechDetectorConstruction()
    : fStepLimit(nullptr) {}

NucTechDetectorConstruction::~NucTechDetectorConstruction() {
  delete fStepLimit;
}

G4VPhysicalVolume *NucTechDetectorConstruction::Construct() {
  G4bool checkOverlaps = true;

  // Materials
  G4NistManager *nist = G4NistManager::Instance();
  G4Material *world_mat = nist->FindOrBuildMaterial("G4_AIR");
  G4Material *water = nist->FindOrBuildMaterial("G4_WATER");
  G4Material *gold = nist->FindOrBuildMaterial("G4_Au");

  // Compute the mixture density as the mass-weighted sum:
  //   ρ_mix = f_w·ρ_w + f_Au·ρ_Au
  const G4double f_w = 0.99;  // water mass fraction
  const G4double f_Au = 0.01; // gold mass fraction
  G4double density = f_w * water->GetDensity() + f_Au * gold->GetDensity();
  // → density ≃ 0.9*1.0 + 0.1*19.3 ≃ 2.832 g/cm3

  // Create the new material as a two-component mixture
  G4Material *waterGoldMix = new G4Material("WaterGoldMixture", // name
                                            density, // density [g/cm3]
                                            2);      // number of components

  // Add components by mass fraction
  waterGoldMix->AddMaterial(water, f_w);
  waterGoldMix->AddMaterial(gold, f_Au);

  // Definition of the volumes - experimental hall and phantom

  /***** Experimental hall *****/

  G4double worldHalfLength = 2. * m;//half lenght of 2m means 4m wide

  G4VSolid *world =
      new G4Box("World", worldHalfLength, worldHalfLength, worldHalfLength);

  G4LogicalVolume *world_logical =
      new G4LogicalVolume(world, world_mat, "World");

  G4VPhysicalVolume *world_physical =
      new G4PVPlacement(G4Transform3D(), world_logical, "World", 0, false, 0);

  /***** Detector *****/

  G4double det_halfX = 15. * cm;
  G4double det_halfY = 15. * cm;
  G4double det_halfDepth = 15. * cm;// box detector 30 x 30 x30 cm

  G4VSolid *det_solid =
      new G4Box("Detector1", det_halfX, det_halfY, det_halfDepth);

  G4LogicalVolume *det_logical =
      new G4LogicalVolume(det_solid, water, "Detector1");//made of water

  G4double &det_PosZ = det_halfDepth;

  new G4PVPlacement(nullptr,                         // No rotation
                    G4ThreeVector(0., 0., det_PosZ), // Translation
                    det_logical,                     // Logical volume
                    "Detector1",                     // Name
                    world_logical,                   // Mother volume
                    false,          // Not a parameterized volume
                    0,              // Copy number
                    checkOverlaps); // Overlap checking

  // --- Mid‐detector waterGoldMix layer ---
  G4double dzMid = 1.0 * mm; // full thickness of the mix layer

  // Solid for the slice: same XY extents as the detector, but only dzMid thick
  G4VSolid *midLayerSolid =
      new G4Box("Detector2", det_halfX, det_halfY, dzMid / 2);

  // Logical volume using the water‐gold mixture material
  G4LogicalVolume *midLayer_log =
      new G4LogicalVolume(midLayerSolid, gold, "Detector2");

  // Place it at z = 0 in detector‐coordinates (i.e. dead‐center)
  new G4PVPlacement(nullptr,                   // no rotation
                    G4ThreeVector(0., 0., 0.), // at detector center
                    midLayer_log,              // its logical volume
                    "Detector2",               // name
                    det_logical,               // mother is your detector volume
                    false,                     // not parameterized
                    0,                         // copy number
                    checkOverlaps              // overlap checking
  );

  /***** Step limit *****/

  G4double maxStep = .05 * mm;
  fStepLimit = new G4UserLimits(maxStep);
  det_logical->SetUserLimits(fStepLimit);
  midLayer_log->SetUserLimits(fStepLimit);

  /***** Visualisation *****/

  world_logical->SetVisAttributes(G4VisAttributes::GetInvisible());

  G4VisAttributes *det_vis =
      new G4VisAttributes(G4Colour(173. / 255., 216. / 255., 230. / 255., .8));
  det_vis->SetDaughtersInvisible(false);
  det_vis->SetForceSolid(true);
  det_logical->SetVisAttributes(det_vis);

  G4VisAttributes *mixVis = new G4VisAttributes(G4Colour(1.0, 0.84, 0.0, 0.8));
  mixVis->SetForceSolid(true);
  midLayer_log->SetVisAttributes(mixVis);

  return world_physical;
}
