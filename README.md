# SutureLabVR

An Unreal Engine 5.8 C++ module for building suturing practice simulations. It tracks a practice session, evaluates simulated stitches against a 100-point training rubric, and saves session history locally.

This source release includes a minimal Unreal project and automation tests. To build a playable VR experience, supply your own scene, input bindings, instruments, wound meshes, and user interface. No patient data, example sessions, or art assets are included.

## Build and test on Windows

1. Install Unreal Engine 5.8 and a compatible Visual Studio C++ toolchain.
2. Clone this repository. Generate Visual Studio project files for `SutureLabVR.uproject`.
3. Build the `SutureLabVREditor` target in **Development Editor / Win64**.
4. Open the project and run `Automation RunTests SutureLab` in the Unreal Editor console. Review the results in the Output Log.

## Explore the module

| Start here | What it handles |
| --- | --- |
| [Training component](Source/SutureLabVR/Public/Suturing/SutureTrainingComponent.h) | Session state and stitch progression |
| [Scoring rubric](Source/SutureLabVR/Private/Suturing/SutureRubricDataAsset.cpp) | Thresholds, category scores, and feedback |
| [Wound morphology](Source/SutureLabVR/Public/Suturing/SutureWoundMorphTypes.h) | Mapping difficulty levels to wound sections |
| [Automation tests](Source/SutureLabVR/Private/Tests) | Boundary cases, state transitions, and saved results |

Use synthetic identifiers for practice profiles. The rubric is an experimental simulation metric and has not been clinically validated.

## License

The code in this repository is available under the [MIT License](LICENSE). Unreal Engine is a separate dependency and is not distributed here.
