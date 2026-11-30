# Experimental ANR FG direct-provider prototype

This draft adds an opt-in Apex Neural Rendering provider to the existing DLSS FG effect. It is **not validated on a Windows GPU**. NVIDIA DLSS remains the default; XeSS and FSR are unchanged. ANR uses its documented provider DLL exports without calling NVIDIA NGX initialization. The build still needs the existing DLSS FG SDK headers and build option; no NVIDIA driver is intentionally needed for the ANR branch.

## Setup for developer testing

1. Build the fork with its existing EnableDLSSFrameGeneration configuration.
2. Obtain the official ANR FG package from https://github.com/apex-compute/ANR/releases (targeted beta FG-V.B20). Find the provider nvngx_dlssg.dll and keep its accompanying files beside it under ANR/ next to Magpie.exe. Do not run the game injection installer on Magpie and do not replace the bundled NVIDIA DLL. Restart after changing the provider files. No binaries are redistributed here.
3. Add the DLSS / ANR FG effect and select Apex Neural Rendering (ANR beta). This initial prototype only requests x2. Use SDR, AMDOF where supported or None for the initial smoke test. NVIDIA render presets do not apply to ANR.
4. Check logs for ANR FG direct provider created; check generated frame count, visual output and GPU errors. The captured frame contains UI and Magpie supplies estimated motion and synthetic zero depth, not real game geometry. Quality is unknown.

## Required before merge

- Build with the supported Windows toolchain, verify the SDK header ABI and runtime layout; check effect selection and any application-level hardware filters on AMD/Intel.
- Verify actual DLL resolution, exports and dependencies, lifecycle across repeated start/stop, resize, failure and provider switches. The provider remains mapped until process exit; avoid mixing providers in a single process during testing.
- Run D3D12 debug layer and check provider resource states, actual output and reset behavior. Verify that the provider handles missing HUD-less/UI resources and synthetic depth/motion. The ANR branch uses a separate real-output UAV and does not read NVIDIA's interpolation-disable flag.
- Benchmark real capture FPS, presented FPS, latency, artifacts, and GPU time against XeSS on RTX 2060 and at least one AMD and Intel adapter. Do not claim cross-vendor compatibility until tested.

API reference: https://github.com/apex-compute/ANR/blob/main/record/replay/README.md and https://github.com/apex-compute/ANR/blob/main/record/replay/ngx_generator.cpp . The adapter is written for this fork; no upstream provider binary or source is bundled.
