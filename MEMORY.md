<!-- Runtime contract and test scope for Veteran Depositor Range. -->
# Veteran Depositor Range

- Windows Steam build `27284476`, UE 4.27.2. Build with PowerShell 7.4+ and `scripts/Build-Pak.ps1`. The only runtime payload is `VeteranDepositorRange_P.pak` with two Blueprints and a filtered registry. Never include editor fixtures or replace game assets.
- MINT loads `/Game/VeteranDepositorRange/InitCave`. Every 0.25 s it reconciles local `BP_DepositorRange` actors keyed by `BP_Donkey`. The unreplicated, collision-free mesh attaches to the original root for continuous motion. `PawnStatsComponent.GetStatValue(PST_ExpertDepositorDistance)` is in metres. A nonpositive result removes the display. The 50 cm engine sphere uses uniform scale 2 × metres and resolves the stock `M_TurretEMP_RangeIndicator` material instance.
- The archived Goldberg Sandbox Utilities guest-only test measured 14 m at rank V. The wall, floor and ceiling showed intersection arcs. Damage fell from 8 to 5.2 across the boundary. Fixed banks are outside scope. See the [acceptance record](../agent/report/VeteranDepositorRange/report-VeteranDepositorRange-1.0.0.md).
- An ordinary Egg Hunt with no host-side MINT or mod Pak and test observers on both peers confirmed 10 m at rank I and matched guest-side sphere and MULE positions through deployment. A separate unequipped run rendered no sphere. No Steam WAN test.
