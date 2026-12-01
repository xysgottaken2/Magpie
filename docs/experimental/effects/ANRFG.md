# Experimental ANR FG direct-provider prototype

ANR beta FG-V.B20 is pinned to the official addon release by size and SHA-256. ANR's own implementation is a precompiled provider DLL. The Magpie adapter compiles with the existing x64 DLSS FG SDK and native build option. NVIDIA DLSS remains the default; XeSS and FSR are unchanged. This prototype is not yet validated on a Windows GPU.

## CI and installation

- The normal CI matrix is unchanged. The additional build-anr-x64 job fetches the pinned official NVIDIA SDK, restores the existing DLSS FG dependencies, downloads and verifies ANR B20 in a temporary folder, and compiles with EnableDLSSFrameGeneration=true.
- The artifact Magpie-ANR-x64-MSVC includes Install-ANR.ps1 and this document. The ANR beta binary is not rehosted or included because its redistribution permission has not been established.
- Extract the artifact, close Magpie, and run `powershell -NoProfile -ExecutionPolicy Bypass -File .\Install-ANR.ps1` from the extracted directory. It downloads directly from Apex Compute, verifies archive identity, and installs the provider and its accompanying files in ANR/dlssg beside Magpie.exe. It does not run the upstream game injector or replace NVIDIA DLLs. Restart Magpie after installation.
- Add the existing DLSS FrameGeneration effect, select Apex Neural Rendering (ANR beta) in Frame Generation Provider, and start at x2. Use SDR, AMDOF if available or None for the initial smoke test. NVIDIA render presets do not apply to ANR.
- Local native build: prepare the existing DLSS FG runtime and NVAPI headers with Fetch-DlssgSm86.ps1 and Fetch-NvapiHeaders.ps1, then run scripts/publish.py --platform=x64 --enable-anr --dlss-sdk-dir PATH_TO_DLSS_SDK. For local installation use scripts/Fetch-Anr.ps1 -OutputDirectory PATH_TO_MAGPIE/ANR.

## Required before merge

- Verify Windows compilation and effect catalog checks, SDK ABI, provider archive layout, DLL resolution, lifecycle across start/stop, resize, failures and switches. Avoid mixing providers in one process during initial tests.
- Check app-level hardware filters on AMD/Intel. Use the D3D12 debug layer to verify resource states, outputs, reset behavior, and missing HUD-less/UI resources. Captured frames contain UI and synthetic zero depth, not game geometry.
- Benchmark real capture FPS, presented FPS, latency, artifacts and GPU time against XeSS on RTX 2060 and AMD/Intel GPUs. No cross-vendor runtime claim until tested.

API: https://github.com/apex-compute/ANR/blob/main/record/replay/README.md
Official release: https://github.com/apex-compute/ANR/releases/tag/FG-V.B20
