#!/usr/bin/env python3
"""
materialInfo.py
Print material properties without running Geant4 simulation
"""

def print_material_info():
    print("=== Material Information (from code analysis) ===\n")
    
    # Water properties
    print("Material: G4_WATER")
    print("  Density: 1.000 g/cm³")
    print("  Composition: H₂O")
    print("    - Hydrogen: 11.19% by mass")
    print("    - Oxygen: 88.81% by mass")
    print()
    
    # Gold properties  
    print("Material: G4_Au")
    print("  Density: 19.32 g/cm³")
    print("  Composition: Pure gold")
    print("    - Gold: 100% by mass")
    print()
    
    # Water-gold mixture (from your code)
    f_w = 0.99
    f_Au = 0.01
    rho_water = 1.0
    rho_gold = 19.32
    
    rho_mix = f_w * rho_water + f_Au * rho_gold
    
    print("Material: WaterGoldMixture")
    print(f"  Density: {rho_mix:.3f} g/cm³")
    print("  Composition:")
    print(f"    - Water: {f_w*100:.1f}% by mass")
    print(f"    - Gold: {f_Au*100:.1f}% by mass")
    print()
    
    # Air (world material)
    print("Material: G4_AIR")
    print("  Density: 0.001205 g/cm³")
    print("  Composition:")
    print("    - Nitrogen: ~78% by volume")
    print("    - Oxygen: ~21% by volume")
    print("    - Other: ~1% by volume")
    print()
    
    print("=== Geometry Summary ===")
    print("World (4×4×4 m): G4_AIR")
    print("Detector (30×30×30 cm): G4_WATER")
    print("Central sphere (R=5 cm): WaterGoldMixture")

if __name__ == "__main__":
    print_material_info()